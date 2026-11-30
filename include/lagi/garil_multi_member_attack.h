#pragma once
#include "lagi/garil_multi_member_motion.h"

namespace lagi {
struct GarilMultiMemberAttack {
    std::array<std::int32_t,2> heading{};
    std::uint16_t elapsed{};
    std::uint8_t phase{};
};
struct GarilMultiAttackEvents {
    bool startSound{}, hit{}, returnIdle{};
};
using GarilMultiVector = std::array<std::int32_t,3>;
inline GarilMultiVector garilMultiDifference(const GarilMultiVector& a,const GarilMultiVector& b) {
    return {formationSubtract(a[0],b[0]),formationSubtract(a[1],b[1]),formationSubtract(a[2],b[2])};
}
template<class Cos,class Sin>
void garilMultiAttackVelocity(GarilMultiMemberMotion& m,const GarilMultiMemberAttack& a,Cos&& cosine,Sin&& sine) {
    const auto yaw=(std::uint32_t(a.heading[1])>>16)&0xFFFu;
    const auto pitch=(std::uint32_t(a.heading[0])>>16)&0xFFFu;
    m.velocity[0]=formationMultiply(-0x3B42,sine(yaw));
    m.velocity[2]=formationMultiply(-0x3B42,cosine(yaw));
    m.velocity[1]=formationMultiply(0x3B42,sine(pitch));
}
// 0605DA5C..0605DDDA. Caller advances animation once in the outer
// 0605D66C dispatch. The inner state advances it again and publishes
// camera focus at engine 3F4 every update before branching.
// lookAt implements native 06036388 (computeLookAt), contact uses the
// shared native sphere test 06064400, not an approximate radius test.
// A hit requests damage 0x16, type 3, actor world position/velocity,
// final argument zero, and sound 0x67. Start sound is 0x68.
template<class Random,class Cos,class Sin,class LookAt,class Contact,class Animate,class Focus>
GarilMultiAttackEvents garilMultiStepMemberAttack(GarilMultiMemberMotion& m,GarilMultiMemberAttack& a,
    const GarilMultiVector& world,const GarilMultiVector& dragonPosition,const GarilMultiVector& dragonAim,
    bool engineReady,Random&& random,Cos&& cosine,Sin&& sine,LookAt&& lookAt,Contact&& contact,Animate&& animate,Focus&& focus) {
    animate(); focus(world);
    GarilMultiAttackEvents events{};
    switch(a.phase) {
    case 0:
        if(engineReady) {
            events.startSound=true; a.heading=lookAt(garilMultiDifference(dragonAim,world));
            garilMultiAttackVelocity(m,a,cosine,sine); a.elapsed=0; ++a.phase;
        }
        break;
    case 1: {
        const auto facing=lookAt(garilMultiDifference(world,dragonAim));
        m.rotation[0]=facing[0]; m.rotation[1]=facing[1]; m.desired[2]=0;
        garilMultiAttackVelocity(m,a,cosine,sine);
        // Native order: X, Z, Y. ADD #80 is signed -128.
        for(unsigned i : {0u,2u,1u}) m.velocity[i]=formationAdd(m.velocity[i],std::int32_t(std::uint32_t(random())&255u)-128);
        for(unsigned i=0;i<3;++i) m.local[i]=formationAdd(m.local[i],m.velocity[i]);
        // World position was published before local movement this update.
        if(contact(world,0x2000,dragonPosition,0x3000)) { events.hit=true; ++a.phase; }
        else { const auto previous=a.elapsed++; if(previous>39) { a.elapsed=0; ++a.phase; } }
        break;
    }
    case 2:
        m.flags&=~4u; a.phase=0; events.returnIdle=true; break;
    default: break;
    }
    return events;
}
} // namespace lagi
