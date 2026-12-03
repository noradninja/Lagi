#pragma once
#include <cstdint>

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
// Native little-endian VRAM followed by CRAM; normal, noninterlaced RGB555
// only. Caller owns mode/coordinate eligibility and coefficient addressing.
// False means unsupported, not a transparent or black line color.
inline bool readLineColorRgb555(const unsigned char* raw,const Vdp2LineColorState& s,
    unsigned nativeY,unsigned coefficient,std::uint16_t& out) {
    const unsigned mode=(s.ramctl>>12)&3u;
    if(!raw || mode>1 || nativeY>=224 || coefficient>noCoefficientLineColor)return false;
    const unsigned address=((s.lcta&0x7ffffu)*2u+((s.lcta&0x80000000u)?2u*nativeY:0u))&0x7ffffu;
    const unsigned lineWord=unsigned(raw[address])|(unsigned(raw[(address+1u)&0x7ffffu])<<8);
    const unsigned index=lineColorPaletteIndex(lineWord,coefficient)&(mode?0x7ffu:0x3ffu);
    const unsigned pos=0x80000u+2u*index;
    out=std::uint16_t(unsigned(raw[pos])|(unsigned(raw[pos+1u])<<8));
    return true;
}
}
