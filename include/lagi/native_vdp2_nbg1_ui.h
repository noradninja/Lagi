#pragma once
#include <cstdint>
#include "lagi/nbg1_ui_scroll.h"
namespace lagi {
// Supported native UI page: 16x16, four-bit dots, one-word pattern names,
// one page per plane. Both one-word auxiliary character modes are valid.
// A missing scene publication retains the legacy frontend layout (D5).
struct Nbg1UiLayout {
    bool captured=false,valid=true,noFlip=false;
    std::uint32_t mapBase=0x5800;
    std::uint32_t planeBases[4]{0x5800,0x5800,0x5800,0x5800};
    unsigned scrollX=0,scrollY=0;
    unsigned caos=7,supplemental=0;
};
constexpr Nbg1UiLayout captureNbg1UiLayout(unsigned bgon,unsigned chctla,
    unsigned pncn,unsigned plsz,unsigned mpofn,unsigned mpab,unsigned craofa,
    unsigned mpcd=0x10000u,unsigned scrollX=0,unsigned scrollY=0) {
    Nbg1UiLayout l;
    l.captured=true;
    const unsigned bank=((mpofn>>4)&7u)*64u;
    l.mapBase=(bank+(mpab&63u))*0x800u;
    l.planeBases[0]=l.mapBase;
    l.planeBases[1]=(bank+((mpab>>8)&63u))*0x800u;
    l.planeBases[2]=mpcd==0x10000u?l.mapBase:(bank+(mpcd&63u))*0x800u;
    l.planeBases[3]=mpcd==0x10000u?l.mapBase:(bank+((mpcd>>8)&63u))*0x800u;
    l.scrollX=scrollX&1023u;l.scrollY=scrollY&1023u;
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
// Partial edge tiles when the published integer scroll is not tile aligned.
constexpr unsigned nbg1UiMaxCells=(nbg1UiTileColumns+1u)*(nbg1UiTileRows+1u);
constexpr unsigned nbg1UiAtlasWidth=256,nbg1UiAtlasHeight=352;
constexpr unsigned nbg1UiAtlasColumns=nbg1UiAtlasWidth/nbg1UiTileSize;
constexpr unsigned nbg1UiAtlasTiles=nbg1UiAtlasColumns*(nbg1UiAtlasHeight/nbg1UiTileSize);
static_assert(nbg1UiAtlasTiles>=nbg1UiMaxCells);
} // namespace lagi
