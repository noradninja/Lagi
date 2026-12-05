#pragma once
#include <array>
#include <cstdint>
#include <limits>

namespace lagi {
// BTL_A3.PRG 060608EC..06060D30. Host representation, not a Saturn task layout.
using BossGrowthEffectVec = std::array<std::int32_t, 3>;
using BossGrowthEffectHotpoints = std::array<BossGrowthEffectVec, 6>;
struct BossGrowthEffectParticle {
    BossGrowthEffectVec position{}, velocity{};
    std::int32_t axisExtent{}, duration{};
    std::uint8_t type{3};
};
struct BossGrowthEffectState {
    std::uint8_t phase{};
    std::int16_t timer{};
    bool finished{};
};
constexpr std::int32_t growthEffectSigned(std::uint32_t v) {
    return v <= std::uint32_t(std::numeric_limits<std::int32_t>::max())
        ? static_cast<std::int32_t>(v) : -1 - static_cast<std::int32_t>(~v);
}
constexpr std::int32_t growthEffectAdd(std::int32_t a, std::int32_t b) {
    return growthEffectSigned(std::uint32_t(a) + std::uint32_t(b));
}
constexpr std::int32_t growthEffectSub(std::int32_t a, std::int32_t b) {
    return growthEffectSigned(std::uint32_t(a) - std::uint32_t(b));
}
constexpr std::int32_t growthEffectMul(std::int32_t a, std::int32_t b) {
    const auto p = std::int64_t(a) * b;
    // DMULS.L / XTRCT retains bits 16..47 (floor for negative products).
    return growthEffectSigned(static_cast<std::uint32_t>(static_cast<std::uint64_t>(p) >> 16));
}
// 060608EC: eight RNG draws per particle, in the original call order.
template<class Random, class Emit>
void emitBossGrowthEffect(const BossGrowthEffectVec& anchor, Random& random, Emit& emit) {
    for (unsigned i = 0; i < 5; ++i) {
        BossGrowthEffectParticle p;
        p.velocity[0] = static_cast<std::int32_t>(std::uint32_t(random()) % 0x333u) - 0x199;
        p.velocity[1] = static_cast<std::int32_t>(std::uint32_t(random()) % 0x333u) - 0x199;
        p.velocity[2] = static_cast<std::int32_t>(std::uint32_t(random()) % 0x199u) + 0x333;
        p.duration = static_cast<std::int32_t>(std::uint32_t(random()) & 0x19u);
        p.axisExtent = static_cast<std::int32_t>(std::uint32_t(random()) % 0x7au) + 0x199;
        for (unsigned axis = 0; axis < 3; ++axis)
            p.position[axis] = growthEffectAdd(anchor[axis], static_cast<std::int32_t>(std::uint32_t(random()) % 0x199u) - 0xcc);
        emit(p);
    }
}
// 060609E8: hotpoints start at Saturn dragon+FC, stride 0C.
// 120 = index 3; endpoints 12C,138,108 = indices 4,5,1.
// Deliberately keep both fixed-point multiplies; combining changes rounding/wrap.
template<class Random, class Emit>
void stepBossGrowthEffect(BossGrowthEffectState& state, const BossGrowthEffectHotpoints& points, Random& random, Emit& emit) {
    if (state.finished) return;
    if (state.phase == 0) {
        if (++state.timer > 30) { state.timer = 30; state.phase = 1; }
        emitBossGrowthEffect(points[3], random, emit);
    } else if (state.phase == 1) {
        if (--state.timer < 0) { state.phase = 2; return; }
        const auto weight = ((30 - state.timer) * 0x10000) / 30;
        for (const unsigned index : {4u, 5u, 1u}) {
            BossGrowthEffectVec anchor{};
            for (unsigned axis = 0; axis < 3; ++axis) {
                const auto delta = growthEffectSub(points[index][axis], points[3][axis]);
                anchor[axis] = growthEffectAdd(points[3][axis], growthEffectMul(weight, growthEffectMul(0x20000, delta)));
            }
            emitBossGrowthEffect(anchor, random, emit);
        }
    } else if (state.phase == 2) {
        state.finished = true;
    }
}
} // namespace lagi
