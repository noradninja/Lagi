#pragma once
#include <cstdint>
namespace lagi {
// Supported native UI page: 16x16, four-bit dots, one-word pattern names,
// one page per plane. Both one-word auxiliary character modes are valid.
// A missing scene publication retains the legacy frontend layout (D5).
struct Nbg1UiLayout {
    bool captured=false,valid=true,noFlip=false;
    std::uint32_t mapBase=0x5800;
    unsigned caos=7,supplemental=0;
};
constexpr Nbg1UiLayout captureNbg1UiLayout(unsigned bgon,unsigned chctla,
    unsigned pncn,unsigned plsz,unsigned mpofn,unsigned mpab,unsigned craofa) {
    Nbg1UiLayout l;
    l.captured=true;
    l.mapBase=(((mpofn>>4)&7u)*64u+(mpab&63u))*0x800u;
    l.valid=(bgon&2u)&&(chctla&0x7300u)==0x100u&&(pncn&0x8000u)&&
        !(plsz&0xcu)&&l.mapBase<=0x80000u-0x800u;
    l.noFlip=(pncn&0x4000u)!=0;
    l.caos=(craofa>>4)&7u;
    l.supplemental=pncn&255u;
    return l;
}
constexpr unsigned nbg1UiCharacterNumber(unsigned pattern,unsigned supplemental,bool noFlip) {
    return ((pattern&(noFlip?0xfffu:0x3ffu))<<2) |
        (supplemental&3u) | ((supplemental&(noFlip?0x10u:0x1cu))<<10);
}
constexpr unsigned nbg1UiFlip(unsigned pattern,bool noFlip) {
    return noFlip?0u:(pattern>>10)&3u;
}
constexpr unsigned nbg1UiPaletteEntry(unsigned pattern,unsigned supplemental,
    unsigned caos,unsigned dot) {
    return caos*256u+(((pattern&0xf000u)>>8)|((supplemental&0xe0u)<<3)|dot);
}
constexpr unsigned nbg1UiTileColumns=22,nbg1UiTileRows=14,nbg1UiTileSize=16;
constexpr unsigned nbg1UiAtlasWidth=256,nbg1UiAtlasHeight=320;
constexpr unsigned nbg1UiAtlasColumns=nbg1UiAtlasWidth/nbg1UiTileSize;
constexpr unsigned nbg1UiAtlasTiles=nbg1UiAtlasColumns*(nbg1UiAtlasHeight/nbg1UiTileSize);
static_assert(nbg1UiAtlasTiles>=nbg1UiTileColumns*nbg1UiTileRows);
} // namespace lagi
