#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lagi {
// The native dragon character area starts at 25C12000, in 8-byte units.
// DRAGON1..5 base CGBs fit the existing 0x4000-byte dragon window.
constexpr std::size_t bossGrowthCanonicalTextureOffset=0x12000;
constexpr std::size_t bossGrowthCanonicalTextureCapacity=0x4000;
struct BossGrowthReplacementKeys {
    unsigned body{},shadow{},pose{},firstAnimation{},animationCount{};
};
struct BossGrowthReplacementInfo {
    unsigned bones{},quads{},animations{};
    std::size_t textureBytes{},highestTextureEnd{};
};
namespace growth_replacement_detail {
struct Reader {
    const std::vector<std::uint8_t>& b;
    bool span(std::size_t offset,std::size_t count)const {
        return offset<=b.size() && count<=b.size()-offset;
    }
    unsigned u16(std::size_t o)const{return unsigned(b[o])*256+b[o+1];}
    std::uint32_t u32(std::size_t o)const{return (std::uint32_t(u16(o))<<16)|u16(o+2);}
    bool key(unsigned k,std::size_t& offset)const{
        if((k&3)||!span(k,4))return false;
        offset=u32(k);return offset!=0 && span(offset,1);
    }
};
inline bool textureSpan(std::size_t size,std::size_t offset,std::size_t bytes,BossGrowthReplacementInfo& info){
    if(offset>size || bytes>size-offset)return false;
    if(offset+bytes>info.highestTextureEnd)info.highestTextureEnd=offset+bytes;
    return true;
}
// Match the reads made by sProcessed3dModel, including the zero-index
// terminator and the original four lighting payload formats. Scoped to the
// known base-dragon distorted-sprite / 4bpp LUT geometry, not all MCBs.
inline bool mesh(const Reader& r,std::size_t offset,std::size_t cgbSize,BossGrowthReplacementInfo& info){
    if(!r.span(offset,12))return false;
    const auto vertices=r.u32(offset+4),vertexOffset=r.u32(offset+8);
    if(vertices>65536 || !r.span(vertexOffset,std::size_t(vertices)*6))return false;
    for(std::size_t q=offset+12;r.span(q,8);){
        unsigned indices[4]={r.u16(q),r.u16(q+2),r.u16(q+4),r.u16(q+6)};
        if(!(indices[0]|indices[1]|indices[2]|indices[3]))return true;
        if(!r.span(q,20))return false;
        for(unsigned i:indices)if(i>=vertices)return false;
        const unsigned mode=(r.u16(q+8)>>8)&3,ctrl=r.u16(q+10),pmod=r.u16(q+12);
        const unsigned size=r.u16(q+18),width=(size&0x3f00)>>5,height=size&255;
        if((ctrl&15)!=2 || ((pmod>>3)&7)!=1 || !width || !height)return false;
        if(!textureSpan(cgbSize,std::size_t(r.u16(q+16))*8,std::size_t(width)*height/2,info) ||
           !textureSpan(cgbSize,std::size_t(r.u16(q+14))*8,32,info))return false;
        constexpr unsigned extra[4]={0,8,48,24};
        if(!r.span(q,20+extra[mode]))return false;
        q+=20+extra[mode];++info.quads;
    }
    return false;
}
inline bool hierarchy(const Reader& r,std::size_t root,std::size_t cgbSize,unsigned bones,BossGrowthReplacementInfo& info){
    // The factory walks the tree recursively. Reject loops/shared child
    // records and oversized hierarchies before passing bytes to that parser.
    std::vector<std::size_t> pending{root},seen;
    while(!pending.empty()){
        const auto o=pending.back();pending.pop_back();
        if(!r.span(o,12) || seen.size()>=bones)return false;
        for(auto s:seen)if(s==o)return false;
        seen.push_back(o);
        const auto m=r.u32(o),child=r.u32(o+4),next=r.u32(o+8);
        if(m && !mesh(r,m,cgbSize,info))return false;
        if(next)pending.push_back(next);
        if(child)pending.push_back(child);
    }
    return seen.size()==bones;
}
inline bool animation(const Reader& r,std::size_t o,unsigned& bones){
    if(!r.span(o,12) || !r.u16(o) || !r.u16(o+4))return false;
    const unsigned count=r.u16(o+2);
    if(!count || count>64 || (bones && count!=bones))return false;
    bones=count;
    const auto relative=r.u32(o+8);
    if(relative>r.b.size()-o)return false;
    const auto h=o+relative;
    if(!r.span(h,std::size_t(count)*0x38))return false;
    for(unsigned i=0;i<count;++i){
        const auto p=h+std::size_t(i)*0x38;
        for(unsigned t=0;t<9;++t){
            const auto length=r.u16(p+2*t),offset=r.u32(p+20+4*t);
            if(length&0x8000)return false;
            // The upstream decoder forms the track pointer even for length zero.
            if(offset>r.b.size()-o || !r.span(o+offset,std::size_t(length)*2))return false;
        }
    }
    return true;
}
}
inline bool preflightBossGrowthReplacement(const std::vector<std::uint8_t>& mcb,
    const std::vector<std::uint8_t>& cgb,const BossGrowthReplacementKeys& keys,BossGrowthReplacementInfo& out){
    using namespace growth_replacement_detail;
    if(cgb.empty() || cgb.size()>bossGrowthCanonicalTextureCapacity || keys.body==keys.shadow ||
       !keys.animationCount || keys.animationCount>18)return false;
    const Reader r{mcb};BossGrowthReplacementInfo info{};info.textureBytes=cgb.size();
    std::size_t body=0,shadow=0,pose=0;
    if(!r.key(keys.body,body)||!r.key(keys.shadow,shadow)||body==shadow||!r.key(keys.pose,pose))return false;
    if(keys.firstAnimation>0xffffu-4u*(keys.animationCount-1))return false;
    for(unsigned i=0;i<keys.animationCount;++i){
        std::size_t o=0;
        if(!r.key(keys.firstAnimation+4*i,o)||!animation(r,o,info.bones))return false;
        ++info.animations;
    }
    if(!r.span(pose,std::size_t(info.bones)*36) ||
       !hierarchy(r,body,cgb.size(),info.bones,info) || !hierarchy(r,shadow,cgb.size(),info.bones,info) || !info.quads)return false;
    out=info;return true;
}
}
