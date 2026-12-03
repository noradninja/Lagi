#pragma once
#include <cstdint>
#include <cmath>

namespace lagi {
// Frame-matched register state, captured together with VDP2 priorities.
struct Vdp2LineColorState {
    std::uint32_t lcta{};
    std::uint16_t lnclen{},ccrlb{},ramctl{};
};
constexpr bool lineColorInserted(const Vdp2LineColorState& s,unsigned topLayer) {
    return topLayer<6 && (s.lnclen&(1u<<topLayer));
}
// VDP2 manual 6.4: mode 2 uses A's line color even for B geometry.
// Mode 3 uses the selected parameter. This is independent of scale source.
constexpr unsigned lineColorCoefficientPlane(unsigned rpmd,bool selectedB) {
    return (rpmd&3)==1 || ((rpmd&3)==3 && selectedB) ? 1u:0u;
}
// Four-byte coefficient data carries a seven-bit CRAM selector even when
// the sign bit is set. Two-byte coefficients do not carry this metadata.
constexpr unsigned noCoefficientLineColor=128;
inline unsigned decodeCoefficientLineColor(const unsigned char* raw,unsigned address,unsigned size) {
    return raw && size==4 ? raw[(address+3u)&0x7ffffu]&127u : noCoefficientLineColor;
}
constexpr unsigned lineColorPaletteIndex(unsigned lineWord,unsigned coefficient) {
    return coefficient<128 ? ((lineWord&0x780u)|coefficient):(lineWord&0x7ffu);
}
// Native little-endian VRAM table words, followed by big-endian CRAM DMA
// palette words (same as the existing RBG palette LUT). Normal RGB555 only.
inline bool readLineColorRgb555(const unsigned char* raw,const Vdp2LineColorState& s,
    unsigned nativeY,unsigned coefficient,std::uint16_t& out) {
    const unsigned mode=(s.ramctl>>12)&3u;
    if(!raw || mode>1 || nativeY>=224 || coefficient>noCoefficientLineColor)return false;
    const unsigned address=((s.lcta&0x7ffffu)*2u+((s.lcta&0x80000000u)?2u*nativeY:0u))&0x7ffffu;
    const unsigned lineWord=unsigned(raw[address])|(unsigned(raw[(address+1u)&0x7ffffu])<<8);
    const unsigned index=lineColorPaletteIndex(lineWord,coefficient)&(mode?0x7ffu:0x3ffu);
    const unsigned pos=0x80000u+2u*index;
    out=std::uint16_t((unsigned(raw[pos])<<8)|unsigned(raw[pos+1u]));
    return true;
}
// First supported GPU route: RBG0 alone inserts line color, no NBG0
// occupying sampler3, normal RGB555 source, no parameter-window selection.
// Only 32-bit scale coefficients with line-color enable are accepted.
struct RbgLineColorUniforms {float address[4]{},rotation[4]{};};
inline bool buildRbgLineColorUniforms(const Vdp2LineColorState& s,unsigned bgon,
    unsigned rpmd,unsigned ktctl,unsigned ktaof,const float* a,const float* b,
    float inverseX,RbgLineColorUniforms& out) {
    out={};
    const unsigned mode=(s.ramctl>>12)&3u;
    if((s.lnclen&63u)!=16u || (bgon&0x11u)!=0x10u || mode>1 || rpmd>2 ||
        !std::isfinite(inverseX) || inverseX<=0)return false;
    const unsigned shift=rpmd==1?8:0;
    if(((ktctl>>shift)&31u)!=0x11u)return false;
    const float* k=shift?b:a;
    if(!k || !std::isfinite(k[0]) || !std::isfinite(k[1]) || !std::isfinite(k[2]))return false;
    out.address[0]=float((s.lcta&0x7ffffu)*2u);
    out.address[1]=(s.lcta&0x80000000u)?2.f:0.f;
    out.address[2]=mode?2048.f:1024.f;
    out.address[3]=float(((ktaof>>shift)&7u)*4u*65536u);
    out.rotation[0]=k[0];out.rotation[1]=k[1];out.rotation[2]=k[2];out.rotation[3]=inverseX;
    return true;
}
}
