#pragma once
#include <cstdint>
#include <cmath>
#include <array>
#include "rbg_coefficient_span.h"
#include "rbg_coefficient_span.h"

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
// NBG1 is a normal scroll screen: use the unmodified LCTA word, not
// RBG0's coefficient-selected index. Only the observed single-color table
// is supported by this combined route (no additional texture or pass).
constexpr bool combinedRbgNbg1LineColor(const Vdp2LineColorState& s,unsigned bgon) {
    return (s.lnclen&63u)==0x12u && (bgon&0x12u)==0x12u &&
        !(s.lcta&0x80000000u) && ((s.ramctl>>12)&3u)<=1u;
}
inline bool readCombinedNbg1LineColor(const unsigned char* raw,const Vdp2LineColorState& s,
    unsigned bgon,std::uint16_t& out) {
    return combinedRbgNbg1LineColor(s,bgon) &&
        readLineColorRgb555(raw,s,0,noCoefficientLineColor,out);
}
// Supported GPU route: RBG0 alone or combined with NBG1's single-color
// insertion, no NBG0 occupying sampler3, RGB555, no parameter windows.
// Only 32-bit scale coefficients with line-color enable are accepted.
struct RbgLineColorUniforms {float address[4]{},rotation[4]{};};
inline bool buildRbgLineColorUniforms(const Vdp2LineColorState& s,unsigned bgon,
    unsigned rpmd,unsigned ktctl,unsigned ktaof,const float* a,const float* b,
    float inverseX,RbgLineColorUniforms& out) {
    out={};
    const unsigned mode=(s.ramctl>>12)&3u;
    if(((s.lnclen&63u)!=16u && !combinedRbgNbg1LineColor(s,bgon)) ||
        (bgon&0x11u)!=0x10u || mode>1 || rpmd>2 ||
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
// One ABGR8888 texel per native line. Preserve every RGB555 channel on
// conversion back to five bits in the final compositor; MSB is not alpha.
using RbgLineColorRows=std::array<std::uint32_t,256>;
constexpr unsigned lineColorExpand5(unsigned x) {return (x<<3)|(x>>2);}
constexpr std::uint32_t packRbgLineColor(std::uint16_t rgb) {
    return 0xff000000u | (lineColorExpand5((rgb>>10)&31u)<<16) |
        (lineColorExpand5((rgb>>5)&31u)<<8) | lineColorExpand5(rgb&31u);
}
// Same index and byte order as the general shader. Use the existing row
// predecode's conservative FP32 boundary test; reject any per-dot DKAx.
inline bool buildRbgLineColorRows(const unsigned char* raw,const Vdp2LineColorState& s,
    const RbgLineColorUniforms& u,RbgLineColorRows& output) {
    const float start=u.rotation[0],step=u.rotation[1],base=u.address[3];
    if(!raw || u.rotation[2]!=0.f || !std::isfinite(start) || !std::isfinite(step) ||
        start<0.f || start>65536.f || std::abs(step)>32768.f ||
        !std::isfinite(base) || base<0.f || base>7.f*262144.f ||
        std::fmod(base,262144.f)!=0.f)return false;
    RbgLineColorRows next{};
    for(unsigned y=0;y<224;++y) {
        const double exact=double(start)+double(step)*y;
        const double index=std::floor(exact);
        volatile float product=step*float(y);
        if(std::floor(double(start+product))!=index ||
            std::floor(double(std::fma(step,float(y),start)))!=index)return false;
        const unsigned wrapped=static_cast<unsigned>(static_cast<std::int64_t>(index))&65535u;
        const unsigned selector=decodeCoefficientLineColor(raw,unsigned(base)+4u*wrapped,4);
        std::uint16_t rgb=0;
        if(!readLineColorRgb555(raw,s,y,selector,rgb))return false;
        next[y]=packRbgLineColor(rgb);
    }
    output=next;
    return true;
}

// Exact counterpart to the legacy float row route. Both coefficient consumers
// use the original frame's accumulator, including wrap and low-bit masking.
inline bool buildRbgFixedLineColorRows(const unsigned char* raw,const Vdp2LineColorState& s,
    const RbgFixedCoefficient& c,unsigned base,RbgLineColorRows& output) {
    if(!raw||!c.valid||c.dot||base>7u*262144u||base%262144u)return false;
    RbgLineColorRows next{};
    for(unsigned y=0;y<224;++y) {
        const auto addr=rbgFixedCoefficientAddress(c,base,4,y,0);
        std::uint16_t rgb=0;
        if(!readLineColorRgb555(raw,s,y,decodeCoefficientLineColor(raw,addr,4),rgb))return false;
        next[y]=packRbgLineColor(rgb);
    }
    output=next;return true;
}
// Rolled-camera line color: a bounded coefficient span, using the same
// exact relative origins as the rotation resolver. For a single-color
// LCTA table, every coefficient word maps to one RGB555 value irrespective
// of scanline. Two RG32F rows: native-line origin/step, then RGB555 LUT.
// Do not use this layout for a scanline-varying LCTA table.
struct RbgLineColorLookupTexel {float r{},g{};};
using RbgLineColorLookup=std::array<RbgLineColorLookupTexel,rbgCoefficientLookupWidth*2>;
inline bool buildRbgLineColorLookup(const unsigned char* raw,const Vdp2LineColorState& s,
    const RbgFixedCoefficient& c,float inverseX,RbgLineColorLookup& output) {
    if(!raw||!c.valid||!c.dot||(s.lcta&0x80000000u)||((s.ramctl>>12)&3u)>1u)return false;
    int lo=0,hi=0;
    RbgCoefficientSpan span;
    if(!rbgCoefficientXRange(inverseX,lo,hi)||!buildRbgCoefficientSpan(c,lo,hi,span))return false;
    RbgLineColorLookup next{};
    for(unsigned y=0;y<224;++y)next[y]={span.origin[y],span.step};
    for(unsigned i=0;i<span.count;++i) {
        const unsigned addr=(unsigned(std::uint16_t(span.first+i))*4u)&0x7ffffu;
        std::uint16_t rgb=0;
        if(!readLineColorRgb555(raw,s,0,decodeCoefficientLineColor(raw,addr,4),rgb))return false;
        next[rbgCoefficientLookupWidth+i]={float(rgb&0x7fffu),0.f};
    }
    output=next;return true;
}
inline bool buildRbgFixedLineColorRows(const unsigned char* raw,const Vdp2LineColorState& s,
    const RbgFixedCoefficient& c,unsigned base,RbgLineColorRows& output) {
    if(!raw||!c.valid||c.dot)return false;
    RbgLineColorRows next{};
    for(unsigned y=0;y<224;++y) {
        const unsigned selector=decodeCoefficientLineColor(raw,rbgFixedCoefficientAddress(c,base,4,y,0),4);
        std::uint16_t rgb=0;
        if(!readLineColorRgb555(raw,s,y,selector,rgb))return false;
        next[y]=packRbgLineColor(rgb);
    }
    output=next;return true;
}
// RG32F: first row contains exact relative origin/step per native line;
// second row contains RGB555 for each reachable coefficient word. A single
// LCTA word is mandatory: per-line palette changes need the general route.
struct RbgLineColorLookupTexel {float value{},step{};};
using RbgLineColorLookup=std::array<RbgLineColorLookupTexel,rbgCoefficientLookupWidth*2>;
inline bool buildRbgLineColorLookup(const unsigned char* raw,const Vdp2LineColorState& s,
    const RbgFixedCoefficient& c,int xMin,int xMax,RbgLineColorLookup& output) {
    if(!raw||(s.lcta&0x80000000u))return false;
    RbgCoefficientSpan span;
    if(!buildRbgCoefficientSpan(c,xMin,xMax,span))return false;
    std::array<std::uint16_t,128> palette{};
    for(unsigned i=0;i<palette.size();++i)
        if(!readLineColorRgb555(raw,s,0,i,palette[i]))return false;
    for(unsigned y=0;y<224;++y)output[y]={span.origin[y],span.step};
    for(unsigned i=0;i<span.count;++i) {
        const unsigned address=unsigned(std::uint16_t(span.first+i))*4u;
        const unsigned selector=decodeCoefficientLineColor(raw,address,4);
        output[rbgCoefficientLookupWidth+i]={float(palette[selector]&0x7fffu),0.f};
    }
    return true;
}
}
