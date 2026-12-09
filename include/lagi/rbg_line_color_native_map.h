#pragma once
#include "vdp2_line_color.h"

namespace lagi {
// The final compositor already selects a 352x224 resolved RBG texel.
// Materialize its exact RGB555 second image once, rather than evaluate
// the affine coefficient lookup at every full-resolution fragment.
constexpr unsigned rbgLineMapWidth=352, rbgLineMapHeight=224;
using RbgLineColorNativeMap=std::array<std::uint32_t,rbgLineMapWidth*rbgLineMapHeight>;
inline bool buildRbgLineColorNativeMap(const unsigned char* raw,const Vdp2LineColorState& s,
    const RbgFixedCoefficient& c,float inverseX,RbgLineColorNativeMap& output) {
    if(!raw||!c.valid||!c.dot||(s.lcta&0x80000000u)||((s.ramctl>>12)&3u)>1u)return false;
    int lo=0,hi=0;
    RbgCoefficientSpan span;
    if(!rbgCoefficientXRange(inverseX,lo,hi)||!buildRbgCoefficientSpan(c,lo,hi,span))return false;
    std::array<std::uint32_t,rbgLineMapWidth> dotOffset{};
    for(unsigned sx=0;sx<rbgLineMapWidth;++sx) {
        const float centered=float(sx)+0.5f-176.f;
        volatile float product=centered*inverseX;
        const float x=std::floor(176.f+product);
        // Reject a projected-dot boundary where fused and separate FP32
        // arithmetic could select different dots in the old shader.
        if(x!=std::floor(std::fma(centered,inverseX,176.f))||x<lo||x>hi)return false;
        dotOffset[sx]=c.dot*std::uint32_t(int(x));
    }
    std::array<std::uint32_t,rbgCoefficientLookupWidth> palette{};
    for(unsigned i=0;i<span.count;++i) {
        const auto addr=(unsigned(std::uint16_t(span.first+i))*4u)&0x7ffffu;
        std::uint16_t rgb=0;
        if(!readLineColorRgb555(raw,s,0,decodeCoefficientLineColor(raw,addr,4),rgb))return false;
        palette[i]=packRbgLineColor(rgb);
    }
    // The admitted span proves every relative index is in [0,count).
    // Unsigned arithmetic preserves wrap even when the original accumulator
    // crosses zero or the 16-bit coefficient-index boundary.
    auto origin=c.start-(std::uint32_t(span.first)<<16);
    for(unsigned y=0;y<rbgLineMapHeight;++y,origin+=c.line) {
        auto* dst=output.data()+y*rbgLineMapWidth;
        for(unsigned sx=0;sx<rbgLineMapWidth;++sx)
            dst[sx]=palette[(origin+dotOffset[sx])>>16];
    }
    return true;
}
}
