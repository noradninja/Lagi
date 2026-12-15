#pragma once
#include <cstdint>

namespace lagi {
// Native one-page-per-plane NBG1, 16x16 tiles. Four 512x512
// pages form a 1024x1024 address space. Clip in logical screen space.
struct Nbg1UiAxisTile {
    unsigned tile=0,localStart=0,localEnd=0;
    int screenStart=0,screenEnd=0;
};
constexpr unsigned nbg1UiTileCount(unsigned extent,unsigned scroll) {
    return (extent+(scroll&15u)+15u)/16u;
}
constexpr Nbg1UiAxisTile nbg1UiClipTile(unsigned extent,unsigned scroll,unsigned ordinal) {
    const int start=int(ordinal*16u)-int(scroll&15u);
    const int end=start+16;
    const int clippedStart=start<0?0:start;
    const int clippedEnd=end>int(extent)?int(extent):end;
    return {((scroll>>4)+ordinal)&63u,unsigned(clippedStart-start),
        unsigned(clippedEnd-start),clippedStart,clippedEnd};
}
constexpr unsigned nbg1UiPatternAddress(const std::uint32_t (&planes)[4],
    unsigned tileX,unsigned tileY) {
    return planes[((tileY>>5)&1u)*2u+((tileX>>5)&1u)]+
        (((tileY&31u)*32u)+(tileX&31u))*2u;
}
} // namespace lagi
