#pragma once
#include "lagi/garil_boss_growth_effect.h"

namespace lagi {
// BTL_A3.PRG 06085B84 factory, 06085A10 update and 06085AE4 draw.
// The original task stores endpoints along local Z, not a textured billboard.
struct BossGrowthParticleState {
    BossGrowthEffectVec position{}, velocity{}, rotation{};
    std::int32_t extent{}, decay{}, scale{0x10000};
    std::uint8_t type{};
    bool moved{}, finished{};
};
constexpr std::array<std::uint16_t,4> bossGrowthParticleColors{0x8014,0xabca,0x8318,0xc3e0};
constexpr std::uint16_t bossGrowthParticleControl=0x1006, bossGrowthParticleMode=0x04c0;
constexpr std::uint16_t bossGrowthParticleBucket=0;
// Original 06035664 uses the SH2 hardware divider; positive / zero saturates.
constexpr std::int32_t bossGrowthParticleDecay(std::uint16_t duration) {
    return duration ? 0x10000 / duration : std::numeric_limits<std::int32_t>::max();
}
// The shared 06036388 look-at service provides X/Y. The factory sets Z=0.
// Preserve the explicit vertical case (upstream computeLookAt differs for Y<0).
template<class LookAt>
BossGrowthParticleState makeBossGrowthParticle(const BossGrowthEffectParticle& input, LookAt lookAt) {
    BossGrowthParticleState state;
    state.position=input.position;state.velocity=input.velocity;
    state.extent=input.axisExtent;state.type=input.type;
    state.decay=bossGrowthParticleDecay(static_cast<std::uint16_t>(input.duration));
    if(!state.velocity[0] && !state.velocity[2])
        state.rotation[0]=state.velocity[1]>=0 ? 0x04000000 : -0x04000000;
    else {
        const auto angles=lookAt(state.velocity);
        state.rotation[0]=angles[0];state.rotation[1]=angles[1];
    }
    return state;
}
// +1 starts zero. On the first update only velocity is added. Later updates
// add the live battle scroll delta first, then velocity. Retire at scale <= 0.
inline void stepBossGrowthParticle(BossGrowthParticleState& state,const BossGrowthEffectVec& scroll) {
    if(state.finished)return;
    for(unsigned i=0;i<3;++i){
        if(state.moved)state.position[i]=growthEffectAdd(state.position[i],scroll[i]);
        state.position[i]=growthEffectAdd(state.position[i],state.velocity[i]);
    }
    state.scale=growthEffectSub(state.scale,state.decay);
    state.finished=state.scale<=0;state.moved=true;
}
using BossGrowthParticleLine=std::array<BossGrowthEffectVec,2>;
// 06085AE4 scales all six local components independently with 06035644.
// In particular, -extent must be multiplied separately, not negated after rounding.
constexpr BossGrowthParticleLine bossGrowthParticleLocalLine(const BossGrowthParticleState& state) {
    return {{{0,0,growthEffectMul(state.scale,state.extent)},
             {0,0,growthEffectMul(state.scale,growthEffectSub(0,state.extent))}}};
}
// The draw callback pushes, translates, rotates Y-X-Z, transforms both endpoints,
// then pops before invoking the native line projector. Hooks use native matrices.
template<class Matrix>
BossGrowthParticleLine bossGrowthParticleViewLine(const BossGrowthParticleState& state,Matrix& matrix) {
    const auto local=bossGrowthParticleLocalLine(state);
    matrix.push();matrix.translate(state.position);matrix.rotateYXZ(state.rotation);
    const BossGrowthParticleLine result{{matrix.transform(local[0]),matrix.transform(local[1])}};
    matrix.pop();return result;
}
} // namespace lagi
