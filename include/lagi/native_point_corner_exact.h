#pragma once
#include "lagi/lagi_corner_point_light.h"

namespace lagi {
// Same three rounded translation words as prepare_point_corner_matrix.
// The identity 3x3 in that function is not part of the scene view basis.
inline void native_corner_view_position(const float world[3],
    const std::int32_t view[12],std::int32_t position[3]) {
    for(unsigned row=0;row<3;++row) {
        double v=double(view[row*4+3]);
        for(unsigned col=0;col<3;++col)
            v+=double(view[row*4+col])*double(world[col]);
        position[row]=round_clamped_point_word(v);
    }
}
inline bool native_corner_broad_delta(const std::int32_t position[3],
    const std::int32_t params[5],std::int32_t delta[3],std::uint64_t& squared) {
    const auto limit=std::uint64_t(std::uint32_t(params[3]))<<16;
    squared=0;
    for(unsigned axis=0;axis<3;++axis) {
        const auto d=std::int64_t(params[axis])-position[axis];
        if(d < -6000000 || d > 6000000)return false;
        delta[axis]=static_cast<std::int32_t>(d);
        squared+=std::uint64_t(d*d);
        if(squared>limit)return false;
    }
    return true;
}
// The positive, bounded quotient is exactly representable as a float
// integer. The float division is only an estimate; verify the defining
// integer quotient inequalities, and use the native signed division
// whenever the estimate is not correctable by one. No reciprocal
// approximation is permitted to change a native result.
inline std::int32_t native_point_exact_quotient(std::int32_t dividend,
    std::int32_t divisor) {
    // Caller has already checked divide-by-zero and signed overflow.
    if(dividend<0 || divisor<=0 || dividend>0x01000000)
        return dividend/divisor;
    const auto n=static_cast<std::uint32_t>(dividend);
    const auto d=static_cast<std::uint32_t>(divisor);
    if(n<d)return 0;
    auto q=static_cast<std::uint32_t>(float(n)/float(d));
    auto product=std::uint64_t(q)*d;
    if(product>n && q) {--q;product-=d;}
    else if(product+d<=n) {++q;product+=d;}
    if(product<=n && product+d>n)return static_cast<std::int32_t>(q);
    return dividend/divisor;
}

// Exact specialization for the identity rotation of the prepared corner
// matrix. Preserve the native signed quotient, narrowing and overflow rules.
inline bool evaluate_native_identity_corner(const std::int32_t position[3],
    const std::int32_t params[5],const std::uint16_t color[3],
    const PreparedPointCornerBasis& basis,AdditionalModelLight& out) {
    std::int32_t delta[3];
    std::uint64_t squared;
    if(!native_corner_broad_delta(position,params,delta,squared))return false;
    const auto distance=static_cast<std::uint32_t>(squared>>16);
    const bool near=distance<std::uint32_t(params[4]);
    const auto divisor=static_cast<std::int32_t>(
        near?native_point_integer_sqrt(distance):distance);
    const auto dividend=static_cast<std::int32_t>(
        near?0x00100000u:std::uint32_t(params[3]));
    if(!divisor || (dividend==std::numeric_limits<std::int32_t>::min() && divisor==-1))
        return false;
    // The broad phase already guarantees distance <= unsigned params[3].
#if LAGI_NATIVE_POINT_EXACT_QUOTIENT
    const auto factor=native_point_exact_quotient(dividend,divisor);
#else
    const auto factor=dividend/divisor;
#endif
    std::int16_t vector[3];
    for(unsigned i=0;i<3;++i)
        vector[i]=static_cast<std::int16_t>(
            static_cast<std::uint64_t>(std::int64_t(delta[i])*factor)>>16);
    out={};
    out.active=true;
#if LAGI_NATIVE_POINT_NEON_ROTATE
    if(g_nativePointNeonRotateReady && basis.packedValid)
        native_point_neon_rotate(basis.packedRows,vector,out.vector);
    else
#endif
    for(unsigned axis=0;axis<3;++axis) {
        std::int64_t rotated=0;
        for(unsigned row=0;row<3;++row)
            rotated+=basis.column[axis][row]*vector[row];
        out.vector[axis]=static_cast<std::int16_t>(rotated>>16);
    }
    for(unsigned axis=0;axis<3;++axis)out.color[axis]=color[axis];
    return true;
}

struct NativePointWorldBounds {
    float lo[3]{},hi[3]{};
    bool initialized=false,valid=true;
    void include(const float xyz[3]) {
        for(unsigned i=0;i<3;++i) {
            if(!std::isfinite(xyz[i])){valid=false;return;}
            if(!initialized)lo[i]=hi[i]=xyz[i];
            else {lo[i]=std::min(lo[i],xyz[i]);hi[i]=std::max(hi[i],xyz[i]);}
        }
        initialized=true;
    }
    // Products and rounded/clamped sums are monotone in each signed
    // coordinate. Select extrema using the same accumulation order as
    // native_corner_view_position, not an inverse transform or float sphere.
    bool outside(const std::int32_t params[5],const std::int32_t view[12]) const {
        if(!valid || !initialized)return false;
        std::uint64_t squared=0;
        const auto limit=std::uint64_t(std::uint32_t(params[3]))<<16;
        for(unsigned row=0;row<3;++row) {
            double a=double(view[row*4+3]),b=a;
            for(unsigned col=0;col<3;++col) {
                const auto m=view[row*4+col];
                a+=double(m)*double(m<0?hi[col]:lo[col]);
                b+=double(m)*double(m<0?lo[col]:hi[col]);
            }
            const auto lower=round_clamped_point_word(a);
            const auto upper=round_clamped_point_word(b);
            const auto p=std::int64_t(params[row]);
            const auto d=p<lower?std::int64_t(lower)-p:
                p>upper?p-std::int64_t(upper):0;
            if(d>6000000)return true;
            squared+=std::uint64_t(d*d);
            if(squared>limit)return true;
        }
        return false;
    }
};
}
