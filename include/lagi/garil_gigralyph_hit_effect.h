#pragma once
#include "lagi/native_formation_motion.h"

namespace lagi {
struct GigralyphHitEffectState {
    std::array<std::int32_t,3> position{},rotation{},debrisImpulse{};
    std::int32_t scale=0x10000,limit=0x40000,increment=0x8000;
    std::int16_t debrisLifetime=0x35;
    std::uint8_t mode{};
};
// BTL_A5_2 0606538E. The lifetime belongs to the debris, not this model.
// Animation advances first; strict scale>limit triggers the one-time burst.
// The finishing pass still applies autoscroll after handing off the model.
template<class Hooks>
void stepGigralyphHitEffect(GigralyphHitEffectState& s,
    const std::array<std::int32_t,3>& scroll,Hooks& hooks) {
    if(s.mode==0) {
        hooks.animate();
        s.scale=formationAdd(s.scale,s.increment);
        if(s.scale>s.limit) {
            std::array<std::int32_t,3> velocity{};
            for(unsigned axis=0;axis<3;++axis)
                velocity[axis]=formationAdd(scroll[axis],formationMultiply(-0x800,s.debrisImpulse[axis]));
            hooks.debris(s,velocity);
            hooks.finish();
        }
    }
    for(unsigned axis=0;axis<3;++axis)
        s.position[axis]=formationAdd(s.position[axis],scroll[axis]);
}
} // namespace lagi
