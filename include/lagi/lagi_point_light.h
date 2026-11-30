#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace lagi {
// Original 0601FD52/0601FCDC. Matrix is the native view/model 3x4,
// not the bridge's view-stripped world matrix. Result is three signed words.
struct NativePointLightResult {
    std::array<std::int16_t,3> vector{};
    std::uint32_t distance = 0;
    std::uint32_t divisor = 0;
    bool outside = false;
    bool divisionOverflow = false;
};
// Estimate on the Vita FPU, then correct with integer comparisons. The
// correction makes this the exact floor square root for every u32 input,
// including rounded-up float estimates at perfect-square boundaries.
inline std::uint32_t native_point_integer_sqrt(std::uint32_t value)
{
    std::uint32_t root=static_cast<std::uint32_t>(
        std::sqrt(static_cast<float>(value)));
    while(std::uint64_t(root)*root>value) --root;
    while(std::uint64_t(root+1u)*(root+1u)<=value) ++root;
    return root;
}
inline NativePointLightResult native_point_light_from_delta(
    const std::int32_t matrix[12], const std::int32_t params[5],
    const std::int32_t inputDelta[3], std::uint64_t squared)
{
    NativePointLightResult result;
    std::int32_t delta[3]{inputDelta[0],inputDelta[1],inputDelta[2]};
    // SH-2 XTRCT retains the middle 32 bits, including wraparound.
    result.distance=static_cast<std::uint32_t>(squared>>16);
    std::uint32_t numerator;
    if (result.distance < std::uint32_t(params[4])) {
        // Exactly the native restoring root, with fewer serial steps.
        result.divisor=native_point_integer_sqrt(result.distance);
        numerator=0x00100000;
    } else {
        numerator=std::uint32_t(params[3]);
        if (result.distance>numerator) { result.outside=true; return result; }
        result.divisor=result.distance;
    }
    // DIVU signed 32/32 mode; expose overflow rather than hiding it.
    const auto dividend=static_cast<std::int32_t>(numerator);
    const auto divisor=static_cast<std::int32_t>(result.divisor);
    std::int32_t factor;
    if (!divisor || (dividend==std::numeric_limits<std::int32_t>::min() && divisor==-1)) {
        result.divisionOverflow=true;
        // SH7604 Hardware Manual 10.3.3/10.4.2: with OVF interrupt
        // disabled, clamp to the signed quotient limit. MIN/-1 is positive.
        factor=(!divisor && dividend<0) ? std::numeric_limits<std::int32_t>::min()
            : std::numeric_limits<std::int32_t>::max();
    } else factor=dividend/divisor;
    for (auto& component:delta)
        component=static_cast<std::int32_t>(static_cast<std::uint64_t>(std::int64_t(component)*factor)>>16);
    for (unsigned axis=0;axis<3;++axis) {
        std::uint64_t mac=0;
        for (unsigned row=0;row<3;++row)
            mac+=static_cast<std::uint64_t>(std::int64_t(matrix[row*4+axis])*delta[row]);
        result.vector[axis]=static_cast<std::int16_t>(mac>>16);
    }
    return result;
}

inline NativePointLightResult native_point_light(
    const std::int32_t matrix[12], const std::int32_t params[5])
{
    std::int32_t delta[3];
    std::uint64_t squared = 0;
    for (unsigned axis=0; axis<3; ++axis) {
        delta[axis]=static_cast<std::int32_t>(std::uint32_t(params[axis])-
            std::uint32_t(matrix[axis*4+3]));
        squared+=static_cast<std::uint64_t>(std::int64_t(delta[axis])*delta[axis]);
    }
    return native_point_light_from_delta(matrix,params,delta,squared);
}

// Disc 1 0601EF58 uses the same projection as 0601FCDC. Its near
// threshold comes from the slave literal, not the staged radius-squared word.
inline NativePointLightResult native_battle_point_light(
    const std::int32_t matrix[12],const std::int32_t viewPosition[3],std::uint32_t range)
{
    const std::int32_t params[5]{
        viewPosition[0],viewPosition[1],viewPosition[2],
        static_cast<std::int32_t>(range<<12),0x1000};
    return native_point_light(matrix,params);
}
}
