#pragma once
#include "lagi/native_formation_motion.h"
#include <array>
#include <cstdint>

namespace lagi {
// Original member work area 060B1094. Host storage is named, not offset-cast.
struct GarilMultiMemberMotion {
    std::array<std::int32_t,3> local{}, target{}, velocity{}, rotation{}, desired{}, angularVelocity{};
    std::uint32_t flags{}, orbit{}, bobPhase{}, direction{};
    std::int32_t bobStep{}, bobAcceleration{};
    std::uint16_t phaseFrame{}, driftElapsed{}, driftTimer{};
    std::uint8_t phase{};
};
struct GarilMultiIdleResult { std::uint8_t nextMode{}; bool retireTargets{}; };
inline std::int32_t garilMultiSignedAngle(std::uint32_t bits) {
    return formationSignedBits((bits & 0x08000000u) ? bits|0xF0000000u : bits&0x0FFFFFFFu);
}
// 0605DDDC: local position lerp at 0CCC and pitch/yaw lerp at 147A.
// Roll is explicitly authored by the turn phases, not interpolated.
inline void garilMultiSmoothMember(GarilMultiMemberMotion& m) {
    for(unsigned i=0;i<3;++i) {
        m.velocity[i]=formationMultiply(0x0CCC,formationSubtract(m.target[i],m.local[i]));
        m.local[i]=formationAdd(m.local[i],m.velocity[i]);
    }
    for(unsigned i=0;i<2;++i) {
        const auto delta=garilMultiSignedAngle(std::uint32_t(m.desired[i])-std::uint32_t(m.rotation[i]));
        m.angularVelocity[i]=formationMultiply(0x147A,delta);
        m.rotation[i]=formationAdd(m.rotation[i],m.angularVelocity[i]);
    }
    m.angularVelocity[2]=0;
}
// 0605D71C..0605DA2A. Invoke only in major state 0. Animation callback
// advances one native animation frame and returns the updated frame index.
// Engine/actor transition callbacks remain the owner of target retirement.
template<class Random,class Cos,class Sin,class Animate>
GarilMultiIdleResult garilMultiStepMemberIdle(GarilMultiMemberMotion& m,
    std::uint16_t sharedFlags,std::uint8_t radius,Random&& random,Cos&& cosine,Sin&& sine,Animate&& animate) {
    if(sharedFlags&1) m.flags|=0x4000u;
    if(sharedFlags&2) m.flags&=~0x4000u;
    m.desired[1]=formationSignedBits(0x04000000u-m.orbit);
    m.bobPhase+=std::uint32_t(m.bobStep);
    const auto bobDelta=formationSubtract(sine((m.bobPhase>>16)&0xFFFu),sine(((m.bobPhase-std::uint32_t(m.bobStep))>>16)&0xFFFu));
    m.target[1]=formationAdd(m.target[1],formationMultiply(0x8000,bobDelta));
    constexpr std::int32_t rollStep=0x16C16C, orbitStep=0x2D82D8;
    switch(m.phase) {
    case 0: {
        m.desired[0]=m.desired[2]=0;
        if(animate()==31 && (std::uint32_t(random())>>16)<0x2000u) m.phase=1;
        ++m.driftElapsed;
        const auto magnitude=m.bobStep<0 ? formationSubtract(0,m.bobStep) : m.bobStep;
        if(magnitude>0xAAAAAA) { m.driftTimer=15; m.bobAcceleration=m.bobStep>0?-0x91A2:0x91A2; }
        if(m.driftElapsed>m.driftTimer) {
            const bool negative=(std::uint32_t(random())&0x08000000u)!=0;
            const auto word=std::uint32_t(random());
            m.bobAcceleration=formationMultiply(formationSignedBits(negative?word|0xF0000000u:word&0x0FFFFFFFu),0x20);
            m.driftTimer=std::uint16_t(std::uint32_t(random())>>27); m.driftElapsed=0;
        }
        m.bobStep=formationAdd(m.bobStep,m.bobAcceleration);
        break;
    }
    case 1: m.direction=std::uint32_t(random())>>16; m.phase=2; m.phaseFrame=1; break;
    case 2:
        m.rotation[2]=formationAdd(m.rotation[2],m.direction>0x8000u?rollStep:-rollStep);
        if(m.phaseFrame>20) { m.phase=3; m.phaseFrame=1; }
        ++m.phaseFrame; break;
    case 3: {
        m.orbit+=std::uint32_t(m.direction>0x8000u?orbitStep:-orbitStep);
        const auto a=(m.orbit>>16)&0xFFFu; const auto r=std::int32_t(radius)<<12;
        m.target[0]=formationMultiply(cosine(a),r); m.target[2]=formationMultiply(sine(a),r);
        if(++m.phaseFrame>=40) { m.phase=4; m.phaseFrame=1; }
        break;
    }
    case 4:
        m.rotation[2]=formationAdd(m.rotation[2],m.direction>0x8000u?-rollStep:rollStep);
        if(m.phaseFrame>20) { m.rotation[2]=0; m.phase=0; }
        ++m.phaseFrame; break;
    default: break;
    }
    garilMultiSmoothMember(m);
    if(m.flags&2u) return {11,true};
    if(m.flags&4u) return {1,false};
    return {};
}
} // namespace lagi
