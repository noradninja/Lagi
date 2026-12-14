#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

namespace lagi::shop {
// Native presentation data, independent of the town in which it is used.
constexpr unsigned mapOffset=0x6e000, mapBytes=0x800;
constexpr unsigned characterOffset=0x70000, characterBytes=0x2f80;
constexpr unsigned paletteOffset=0xc00, paletteBytes=0x120;
constexpr unsigned mapStreamBytes=0x128;
struct OverlayView {
    std::uint32_t base;
    const std::uint8_t* data;
    std::size_t size;
    bool contains(std::uint32_t a,std::size_t n) const {
        return data && a>=base && a-base<=size && n<=size-(a-base);
    }
    std::uint16_t u16(std::uint32_t a) const {
        const auto* p=data+(a-base);return std::uint16_t(p[0]*256u+p[1]);
    }
    std::uint32_t u32(std::uint32_t a) const {
        return std::uint32_t(u16(a))<<16|u16(a+2);
    }
    bool literal(std::uint32_t pc,std::uint32_t& value) const {
        if(!contains(pc,2)||pc>0xfffffbfbu||(pc&1))return false;
        const auto op=u16(pc);
        if((op>>12)!=0xd)return false;
        const auto address=((pc+4)&~3u)+4u*(op&255u);
        if(!contains(address,4))return false;
        value=u32(address);return true;
    }
};
// Preflight only: verify bounds and output extent before handing the original
// stream to Azel's existing unpackGraphicsToVDP2. No second graphics decoder.
inline bool valid_map_stream(const std::array<std::uint8_t,mapStreamBytes>& data) {
    unsigned pos=0, count=0, bits=0, left=0;
    auto byte=[&](unsigned& v){if(pos>=data.size())return false;v=data[pos++];return true;};
    auto bit=[&](unsigned& v){
        if(!left){if(!byte(bits))return false;left=8;}
        v=bits&1u;bits>>=1;--left;return true;
    };
    for(;;){
        unsigned a,b;
        if(!bit(a))return false;
        if(a){if(!byte(b)||count==mapBytes)return false;++count;continue;}
        if(!bit(a))return false;
        unsigned distance,length;
        if(a){
            if(!byte(a)||!byte(b))return false;
            const unsigned word=a|(b<<8);
            if(!word)return count==mapBytes && pos==data.size();
            distance=8192u-(word>>3);
            if(word&7u)length=(word&7u)+2u;
            else {if(!byte(a))return false;length=a+1u;}
        }else{
            if(!bit(a)||!bit(b))return false;
            length=2u+2u*a+b;
            if(!byte(a))return false;
            distance=256u-a;
        }
        if(distance>count||length>mapBytes-count)return false;
        count+=length;
    }
}
struct Art {
    std::array<std::uint8_t,mapStreamBytes> map{};
    std::array<std::uint8_t,paletteBytes> palette{};
    std::array<std::pair<std::uint32_t,std::uint32_t>,6> layer{};
    using Point=std::pair<std::uint16_t,std::uint16_t>;
    std::array<Point,4> category{};
    std::array<Point,5> rows{},rowsPal{};
};
inline bool read_art(const OverlayView& file,std::uint32_t entry,Art& out) {
    // PC-relative literal loads at the verified common shop body, relative to
    // its entry (CARA06077C80). The pointed-to data is relocated per overlay.
    if(entry<0x1760||entry>0xfffffbfbu)return false;
    Art next;
    auto address=[&](unsigned back,std::size_t size,std::uint32_t& a){
        return file.literal(entry-back,a)&&file.contains(a,size);
    };
    std::uint32_t a;
    if(!address(0x15e,mapStreamBytes,a))return false;
    std::memcpy(next.map.data(),file.data+(a-file.base),next.map.size());
    if(!valid_map_stream(next.map))return false;
    if(!address(0x152,paletteBytes,a))return false;
    std::memcpy(next.palette.data(),file.data+(a-file.base),next.palette.size());
    if(!address(0x175e,52,a))return false;
    constexpr std::array<std::pair<std::uint32_t,std::uint32_t>,6> expected{{
        {2,0},{5,1},{6,1},{7,1},{12,0},{40,6}}};
    for(unsigned i=0;i<next.layer.size();++i)next.layer[i]={file.u32(a+8*i),file.u32(a+8*i+4)};
    if(next.layer!=expected||file.u32(a+48)!=0)return false;
    auto points=[&](unsigned back,auto& dest){
        if(!address(back,4*dest.size(),a))return false;
        for(unsigned i=0;i<dest.size();++i){
            dest[i]={file.u16(a+4*i),file.u16(a+4*i+2)};
            if(dest[i].first>351||dest[i].second>255)return false;
        }
        return true;
    };
    if(!points(0x108,next.category)||!points(0x50,next.rows)||!points(0xb8,next.rowsPal))return false;
    auto name=[&](unsigned back,const char* expectedName){
        const auto n=std::strlen(expectedName)+1;
        return address(back,n,a)&&std::memcmp(file.data+(a-file.base),expectedName,n)==0;
    };
    if(!name(0x148,"SHOP.SCB")||!name(0x13c,"SHOP.FNT")||!name(0x118,"ITEM.FNT"))return false;
    out=std::move(next);return true;
}
} // namespace lagi::shop
