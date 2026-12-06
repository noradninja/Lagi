#pragma once
#include "lagi/e021_scene_preflight.h"
#include <limits>
namespace lagi {
// 06059258 descriptors, resident 0601507A interpolation and 060590EE clock.
struct E021MorphDescriptor {
    unsigned npc{},entity{},soundRecord{},hotpoint{},slot{},fromMesh{},toMesh{},fromPose{},toPose{},soundBone{};
    std::int32_t threshold{},duration{},soundMin{},soundMax{};
};
inline std::int32_t e021MorphSigned(std::uint32_t v){return v<=0x7fffffffu?std::int32_t(v):std::int32_t(std::int64_t(v)-0x100000000ll);}
inline std::int32_t e021MorphWord(unsigned v){return v<0x8000?int(v):int(v)-65536;}
inline bool decodeE021MorphDescriptor(const E021Bytes& prg,std::uint32_t at,E021MorphDescriptor& out){
    if(at<0x06060d40||at>0x06060d88||(at-0x06060d40)%24||!prg.span(at,24))return false;
    E021MorphDescriptor p;
    p.npc=prg.byte(at);p.entity=prg.byte(at+1);p.soundRecord=prg.byte(at+2);p.hotpoint=prg.byte(at+3);
    p.slot=prg.word(at+4);p.fromMesh=prg.word(at+6);p.toMesh=prg.word(at+8);p.fromPose=prg.word(at+10);p.toPose=prg.word(at+12);
    p.threshold=e021MorphSigned(prg.longword(at+16));p.duration=e021MorphSigned(prg.longword(at+20));
    const unsigned i=(at-0x06060d40)/24;
    constexpr unsigned keys[]={4,8,12,4,4},poses[]={0x52c,0x530,0x534,0x52c,0x52c};
    constexpr int thresholds[]={2110,1370,770,-1},durations[]={50,40,40,0};
    if(p.npc!=8||p.entity!=i%2||p.soundRecord!=1||p.hotpoint||p.slot!=4||prg.word(at+14)||
       p.fromMesh!=keys[i]||p.toMesh!=keys[i+1]||p.fromPose!=poses[i]||p.toPose!=poses[i+1]||
       p.threshold!=thresholds[i]||p.duration!=durations[i]*65536)return false;
    const auto s=0x06064234u+p.soundRecord*12;
    if(!prg.span(s,12))return false;
    p.soundBone=prg.word(s);p.soundMin=e021MorphSigned(prg.longword(s+4));p.soundMax=e021MorphSigned(prg.longword(s+8));
    if(p.soundBone!=8||p.soundMin<0||p.soundMax<p.soundMin)return false;
    out=p;return true;
}
struct E021MorphMesh {
    unsigned radius{},vertexOffset{},vertexCount{};bool child{},next{};
    std::vector<unsigned> quads; // mode3 records: 20 byte header + 24 bytes of signed normals
};
struct E021MorphLayout {std::vector<E021MorphMesh> meshes;unsigned pose{};};
inline bool decodeE021MorphLayout(const E021Bytes& b,unsigned meshKey,unsigned poseKey,std::size_t cgbSize,E021MorphLayout& out){
    if(b.base||!b.span(meshKey,4)||!b.span(poseKey,4))return false;
    E021MorphLayout p;p.pose=b.longword(poseKey);if(!p.pose||!b.span(p.pose,32*36))return false;
    std::vector<unsigned> pending{b.longword(meshKey)},seen,meshOffsets;
    unsigned vertices=0,quads=0;
    while(!pending.empty()){
        const auto n=pending.back();pending.pop_back();
        if(!n||!b.span(n,12)||seen.size()>=32||std::find(seen.begin(),seen.end(),n)!=seen.end())return false;
        seen.push_back(n);const auto m=b.longword(n),c=b.longword(n+4),s=b.longword(n+8);
        if(!m||!b.span(m,12)||std::find(meshOffsets.begin(),meshOffsets.end(),m)!=meshOffsets.end())return false;
        meshOffsets.push_back(m);E021MorphMesh node;node.radius=m;node.child=c!=0;node.next=s!=0;node.vertexCount=b.longword(m+4);node.vertexOffset=b.longword(m+8);
        if(!node.vertexCount||node.vertexCount>358-vertices||!b.span(node.vertexOffset,node.vertexCount*6))return false;
        vertices+=node.vertexCount;unsigned q=m+12;
        while(true){
            if(!b.span(q,8))return false;
            if(!(b.word(q)|b.word(q+2)|b.word(q+4)|b.word(q+6)))break;
            if(quads>=260||!b.span(q,44)||(b.word(q+8)&0x300)!=0x300)return false;
            for(unsigned j=0;j<4;++j)if(b.word(q+j*2)>=node.vertexCount)return false;
            if(cgbSize){
                const auto ctrl=b.word(q+10),pmod=b.word(q+12),size=b.word(q+18);
                const unsigned src=b.word(q+16)*8u,lut=b.word(q+14)*8u,w=(size&0x3f00)>>5,h=size&255;
                if((ctrl&15)!=2||((pmod>>3)&7)!=1||!w||!h||src>cgbSize||w*h/2>cgbSize-src||lut>cgbSize||32>cgbSize-lut)return false;
            }
            node.quads.push_back(q);++quads;q+=44;
        }
        p.meshes.push_back(std::move(node));if(s)pending.push_back(s);if(c)pending.push_back(c);
    }
    if(p.meshes.size()!=32||vertices!=358||quads!=260)return false;
    out=std::move(p);return true;
}
inline bool sameE021MorphTopology(const E021Bytes& a,const E021MorphLayout& x,const E021Bytes& b,const E021MorphLayout& y){
    if(x.meshes.size()!=32||y.meshes.size()!=32)return false;
    for(unsigned i=0;i<32;++i){const auto& l=x.meshes[i];const auto& r=y.meshes[i];
        if(l.child!=r.child||l.next!=r.next||l.vertexCount!=r.vertexCount||l.quads.size()!=r.quads.size())return false;
        for(unsigned j=0;j<l.quads.size();++j)for(unsigned k=0;k<4;++k)if(a.word(l.quads[j]+k*2)!=b.word(r.quads[j]+k*2))return false;
    }
    return true;
}
// MAC.L extracts bits16..47; MAC.W uses separately quantized 14-bit weights.
inline std::int32_t e021BlendLong(std::int32_t a,std::int32_t b,unsigned t){
    const auto p=std::uint64_t(std::int64_t(a)*(65536-t))+std::uint64_t(std::int64_t(b)*t);
    return e021MorphSigned(std::uint32_t(p>>16));
}
inline std::int32_t e021BlendWord(std::int32_t a,std::int32_t b,unsigned t){
    const auto p=std::uint32_t(std::int64_t(a)*((65536-t)>>2)+std::int64_t(b)*(t>>2));
    return e021MorphWord((p<<2)>>16);
}
struct E021MorphFrame {std::vector<std::uint8_t> mesh;std::array<std::array<std::int32_t,3>,32> localTranslation{};};
// Build a private output from the streamed actor's own command/texture data.
// Never patch the authored slot4 template or the active actor's cached mesh.
inline bool blendE021Morph(const E021Bytes& source,unsigned textureBytes,const E021Bytes& targets,const E021MorphDescriptor& d,unsigned t,E021MorphFrame& out){
    if(t>65536||!textureBytes)return false;
    E021MorphLayout s,a,b;
    if(!decodeE021MorphLayout(source,4,0x88,textureBytes,s)||!decodeE021MorphLayout(targets,d.fromMesh,d.fromPose,0,a)||!decodeE021MorphLayout(targets,d.toMesh,d.toPose,0,b)||
       !sameE021MorphTopology(source,s,targets,a)||!sameE021MorphTopology(source,s,targets,b))return false;
    E021MorphFrame f;f.mesh.assign(source.data,source.data+source.size);
    auto w16=[&](unsigned o,unsigned v){f.mesh[o]=std::uint8_t(v>>8);f.mesh[o+1]=std::uint8_t(v);};
    auto w32=[&](unsigned o,unsigned v){w16(o,v>>16);w16(o+2,v);};
    auto mix16=[&](unsigned dst,unsigned x,unsigned y){w16(dst,e021BlendWord(e021MorphWord(targets.word(x)),e021MorphWord(targets.word(y)),t));};
    auto mix32=[&](unsigned x,unsigned y){return e021BlendLong(e021MorphSigned(targets.longword(x)),e021MorphSigned(targets.longword(y)),t);};
    for(unsigned i=0;i<32;++i){const auto& dst=s.meshes[i];const auto& x=a.meshes[i];const auto& y=b.meshes[i];
        w32(dst.radius,mix32(x.radius,y.radius));
        for(unsigned j=0;j<dst.vertexCount*3;++j)mix16(dst.vertexOffset+j*2,x.vertexOffset+j*2,y.vertexOffset+j*2);
        for(unsigned j=0;j<dst.quads.size();++j)for(unsigned k=0;k<12;++k)mix16(dst.quads[j]+20+k*2,x.quads[j]+20+k*2,y.quads[j]+20+k*2);
        // 0601503C starts at bone1; root translation is supplied by EPK.
        for(unsigned j=0;j<3;++j)f.localTranslation[i][j]=i?mix32(a.pose+i*36+j*4,b.pose+i*36+j*4):e021MorphSigned(source.longword(s.pose+j*4));
    }
    out=std::move(f);return true;
}
struct E021MorphClock {
    int previousHalf{},phase{};std::int32_t progress{},previousSound=std::numeric_limits<std::int32_t>::min();
    bool start(int half){if(half<0||half>3450)return false;previousHalf=half+1;return true;}
    template<class Blend,class Sound>bool update(const E021MorphDescriptor& p,bool done,int half,std::int32_t soundAxis,Blend blend,Sound sound){
        if(!done&&(half<0||half>previousHalf||half>3450))return false;
        const auto delta=e021MorphSigned(std::uint32_t(soundAxis)-std::uint32_t(previousSound));
        if(soundAxis>=p.soundMin&&soundAxis<=p.soundMax&&delta<0)sound();
        previousSound=soundAxis;
        const auto ticks=done?1:previousHalf-half;if(!done)previousHalf=half;
        if(phase==0){if(!done&&half<=p.threshold)phase=1;return true;}
        if(phase==2)return true;
        if(p.duration<=0)return false;
        const unsigned fraction=unsigned(std::min<std::int64_t>(65536,std::int64_t(progress)*65536/p.duration));
        if(!blend(fraction))return false;
        // Original tests strictly greater AFTER blending current progress.
        progress+=ticks*65536;if(progress>p.duration)phase=2;return true;
    }
};
}
