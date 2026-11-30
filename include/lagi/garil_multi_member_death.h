#pragma once
#include "lagi/garil_multi_member_motion.h"

namespace lagi {
struct GarilMultiMemberDeath {
    std::uint8_t phase{};
    std::int32_t gravity{};
};
struct GarilMultiDeathEvents {
    bool meterDefeated{}, deathSound{}, impact{}, hideModel{};
};
// 0605DEEC..0605E138. Caller has already published world position from
// local+center and advanced the native animation. Dispatch events using
// the original resource owner (NPC slot 6, descriptor 060B056C).
// Phase 5 remains alive for the formation controller to observe flag 40.
template<class Random>
GarilMultiDeathEvents garilMultiStepMemberDeath(GarilMultiMemberMotion& m,
    GarilMultiMemberDeath& death, std::array<std::int32_t,3>& world,
    bool variant, Random&& random) {
    GarilMultiDeathEvents events{};
    switch(death.phase) {
    case 0:
        events.meterDefeated=events.deathSound=true;
        death.gravity=-0x160;
        m.angularVelocity[0]=std::int32_t((std::uint32_t(random())&3u)+1u)*0x2D82D8;
        m.angularVelocity[1]=std::int32_t((std::uint32_t(random())&3u)+1u)*0x5B05B0;
        ++death.phase;
        break;
    case 1:
        m.rotation[0]=formationSubtract(m.rotation[0],m.angularVelocity[0]);
        m.rotation[1]=formationAdd(m.rotation[1],m.angularVelocity[1]);
        m.velocity[1]=formationAdd(m.velocity[1],death.gravity);
        m.local[1]=formationAdd(m.local[1],m.velocity[1]);
        if(m.rotation[0]<-0x08000000) m.rotation[0]=-0x08000000;
        // Native ground test uses the previously published world Y, not
        // the just-integrated local Y. Do not clamp the local coordinate.
        if(world[1]<0) { world[1]=0; events.impact=true; ++death.phase; }
        break;
    case 2:
        if(!variant) { death.phase=4; break; }
        m.velocity[1]=0;
        m.velocity[0]=std::int32_t(std::uint32_t(random())&0x3FFFu)-0x1FFF;
        m.velocity[2]=std::int32_t(std::uint32_t(random())&0x3FFFu)-0x1FFF;
        ++death.phase;
        break;
    case 3: {
        for(unsigned i : {0u,2u}) {
            const auto acceleration=formationSubtract(formationMultiply(-0x28F,m.local[i]),formationMultiply(0x0CCC,m.velocity[i]));
            m.velocity[i]=formationAdd(m.velocity[i],acceleration);
        }
        for(unsigned i=0;i<3;++i) m.local[i]=formationAdd(m.local[i],m.velocity[i]);
        events.impact=(std::uint32_t(random())&7u)==0;
        // Resident 1ST_READ.PRG 060359A4: signed DMULS and XTRCT.
        const auto radiusSquared=formationAdd(formationMultiply(m.local[0],m.local[0]),formationMultiply(m.local[2],m.local[2]));
        if(radiusSquared<0x800) ++death.phase;
        break;
    }
    case 4:
        m.flags|=0x40u; events.hideModel=events.impact=true; ++death.phase;
        break;
    default: break;
    }
    return events;
}
} // namespace lagi
