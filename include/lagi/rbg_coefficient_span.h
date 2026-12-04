#pragma once
#include "lagi/rbg_coefficient_address.h"
#include <array>
#include <algorithm>
#include <cmath>

namespace lagi {
constexpr unsigned rbgCoefficientLookupWidth=1024;
struct RbgCoefficientSpan {
    std::uint16_t first{};
    unsigned count{};
    std::array<float,224> origin{};
    float step{};
};
constexpr std::int64_t rbgSignedWord(std::uint32_t v) {
    return v<=0x7fffffffu?std::int64_t(v):std::int64_t(v)-0x100000000ll;
}
constexpr std::int64_t rbgFloorFixed(std::int64_t v) {
    return v>=0?v/65536:-((-v+65535)/65536);
}
// Include the projected native dot range, including widened camera overscan.
// One guard dot at either edge covers sampling the centre of a resolved texel.
inline bool rbgCoefficientXRange(float inverse,int& lo,int& hi) {
    if(!std::isfinite(inverse)||inverse<=0.f||inverse>3.f)return false;
    lo=int(std::floor(176.0-176.0*double(inverse)))-1;
    hi=int(std::ceil(176.0+176.0*double(inverse)))+1;
    return true;
}
// Decode only the source words actually reachable by this affine accumulator.
// The first index may be negative or cross a 16-bit wrap; keep unwrapped
// arithmetic while deriving relative origins and wrap only at the table read.
// All terms are multiples of 1/1024, and each float arithmetic operand and
// result is bounded to +/-8192, so FP32 multiplication/addition are exact.
inline bool buildRbgCoefficientSpan(const RbgFixedCoefficient& c,int xMin,int xMax,
    RbgCoefficientSpan& out) {
    if(!c.valid||!c.dot||xMin>xMax||xMin<-1024||xMax>1024||
        ((c.start|c.line|c.dot)&63u))return false;
    const auto dy=rbgSignedWord(c.line),dx=rbgSignedWord(c.dot);
    const auto x0=dx*xMin,x1=dx*xMax,y1=dy*223;
    const auto low=std::int64_t(c.start)+std::min(x0,x1)+std::min(std::int64_t(0),y1);
    const auto high=std::int64_t(c.start)+std::max(x0,x1)+std::max(std::int64_t(0),y1);
    const auto first=rbgFloorFixed(low),last=rbgFloorFixed(high);
    if(last-first>=rbgCoefficientLookupWidth)return false;
    constexpr std::int64_t limit=8192ll*65536;
    if(x0<-limit||x0>limit||x1<-limit||x1>limit)return false;
    RbgCoefficientSpan next{};
    next.first=static_cast<std::uint16_t>(first);
    next.count=unsigned(last-first+1);
    next.step=float(dx)/65536.f;
    for(unsigned y=0;y<224;++y) {
        const auto origin=std::int64_t(c.start)+dy*y-first*65536;
        if(origin<-limit||origin>limit)return false;
        next.origin[y]=float(origin)/65536.f;
    }
    out=next;
    return true;
}
} // namespace lagi
