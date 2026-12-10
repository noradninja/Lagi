#pragma once
#include "vdp2_line_color.h"

namespace lagi {
constexpr unsigned rbgLineMapWidth=352, rbgLineMapHeight=224;
using RbgLineColorNativeMap=std::array<std::uint32_t,rbgLineMapWidth*rbgLineMapHeight>;
// Only decoded inputs that affect the actual output; equality is exact,
// not a hash of VRAM or a frame counter.
struct RbgLineColorNativeMapPlan {
    std::array<std::uint32_t,rbgLineMapWidth> dotOffset{};
    std::array<std::uint32_t,rbgCoefficientLookupWidth> palette{};
    std::uint32_t origin{},line{};
    bool operator==(const RbgLineColorNativeMapPlan& other) const {
        return origin==other.origin&&line==other.line&&dotOffset==other.dotOffset&&palette==other.palette;
    }
};
inline bool prepareRbgLineColorNativeMap(const unsigned char* raw,const Vdp2LineColorState& s,
    const RbgFixedCoefficient& c,float inverseX,RbgLineColorNativeMapPlan& output) {
    if(!raw||!c.valid||!c.dot||(s.lcta&0x80000000u)||((s.ramctl>>12)&3u)>1u)return false;
    int lo=0,hi=0;
    RbgCoefficientSpan span;
    if(!rbgCoefficientXRange(inverseX,lo,hi)||!buildRbgCoefficientSpan(c,lo,hi,span))return false;
    RbgLineColorNativeMapPlan next{};
    for(unsigned sx=0;sx<rbgLineMapWidth;++sx) {
        const float centered=float(sx)+0.5f-176.f;
        volatile float product=centered*inverseX;
        const float x=std::floor(176.f+product);
        // With bounded finite binary32 inputs, the half-integer centred
        // coordinate product and sum are representable to sufficient
        // precision in binary64 to round to the fused binary32 result.
        // Reject disagreements with the old shader's separate FP32 path.
        const float fused=float(176.0+double(centered)*double(inverseX));
        if(x!=std::floor(fused)||x<lo||x>hi)return false;
        next.dotOffset[sx]=c.dot*std::uint32_t(int(x));
    }
    for(unsigned i=0;i<span.count;++i) {
        const auto addr=(unsigned(std::uint16_t(span.first+i))*4u)&0x7ffffu;
        std::uint16_t rgb=0;
        if(!readLineColorRgb555(raw,s,0,decodeCoefficientLineColor(raw,addr,4),rgb))return false;
        next.palette[i]=packRbgLineColor(rgb);
    }
    next.origin=c.start-(std::uint32_t(span.first)<<16);next.line=c.line;
    output=next;return true;
}
inline void renderRbgLineColorNativeMap(const RbgLineColorNativeMapPlan& p,RbgLineColorNativeMap& output) {
    auto origin=p.origin;
    // Admitted relative indices are bounded and monotone in X, in either
    // direction. Equal endpoint indices prove the entire 8-dot run equal.
    // Keep writes contiguous in cached CPU memory for the bulk GPU upload.
    for(unsigned y=0;y<rbgLineMapHeight;++y,origin+=p.line) {
        auto* dst=output.data()+y*rbgLineMapWidth;
        for(unsigned sx=0;sx<rbgLineMapWidth;sx+=8) {
            const unsigned first=(origin+p.dotOffset[sx])>>16;
            const unsigned last=(origin+p.dotOffset[sx+7])>>16;
            if(first==last)std::fill_n(dst+sx,8,p.palette[first]);
            else {
                dst[sx]=p.palette[first];
                for(unsigned k=1;k<7;++k)dst[sx+k]=p.palette[(origin+p.dotOffset[sx+k])>>16];
                dst[sx+7]=p.palette[last];
            }
        }
    }
}
inline bool buildRbgLineColorNativeMap(const unsigned char* raw,const Vdp2LineColorState& s,
    const RbgFixedCoefficient& c,float inverseX,RbgLineColorNativeMap& output) {
    RbgLineColorNativeMapPlan plan;
    if(!prepareRbgLineColorNativeMap(raw,s,c,inverseX,plan))return false;
    renderRbgLineColorNativeMap(plan,output);return true;
}
}
