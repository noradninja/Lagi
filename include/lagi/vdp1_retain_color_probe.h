#pragma once
#include <cstdint>
namespace lagi::retain_probe {
struct Rect {
    unsigned x0,y0,x1,y1;
    std::uint32_t rgba; // little-endian R,G,B,A
    constexpr bool contains(unsigned x,unsigned y)const {
        return x>=x0 && x<x1 && y>=y0 && y<y1;
    }
};
constexpr std::uint32_t seedColor(unsigned x,unsigned y,unsigned w,unsigned h){
    constexpr std::uint32_t colors[4]={0x00234567u,0x315ac39du,0x80d26137u,0xfedb954bu};
    return colors[(x>=w/2?1u:0u)|(y>=h/2?2u:0u)];
}
// Deliberately non-tile-aligned, one crossing each quadrant boundary,
// another small write within a tile, both far from most of the surface.
constexpr Rect patches[]={{17,13,119,91,0x4d2b91e3u},
                          {451,241,509,301,0xc1ed6235u},
                          {903,507,909,513,0x167cc4a9u}};
constexpr Rect overlap={55,48,157,104,0x9b4793d1u};
constexpr std::uint32_t expected(unsigned x,unsigned y,unsigned w,unsigned h,unsigned phase){
    if(phase>=3 && overlap.contains(x,y))return overlap.rgba;
    if(phase>=2)for(const auto& r:patches)if(r.contains(x,y))return r.rgba;
    return seedColor(x,y,w,h);
}
struct Result {
    unsigned mismatch=0,rgb=0,alpha=0,untouched=0,drawn=0;
    unsigned firstX=0,firstY=0;
    std::uint32_t firstActual=0,firstExpected=0;
    void observe(unsigned x,unsigned y,std::uint32_t actual,std::uint32_t want,bool written){
        if(actual==want)return;
        if(!mismatch){firstX=x;firstY=y;firstActual=actual;firstExpected=want;}
        ++mismatch;
        rgb+=(actual&0xffffffu)!=(want&0xffffffu);
        alpha+=(actual>>24)!=(want>>24);
        if(written)++drawn;else ++untouched;
    }
};
constexpr bool drawnInPhase(unsigned x,unsigned y,unsigned phase){
    if(phase==0)return true;
    if(phase==2)for(const auto& r:patches)if(r.contains(x,y))return true;
    return phase==3 && overlap.contains(x,y);
}
}
