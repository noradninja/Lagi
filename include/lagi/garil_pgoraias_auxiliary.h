#pragma once
#include <array>
#include <cstdint>
#include "lagi/native_formation_motion.h"

namespace lagi {
using PgoraiasAuxiliaryPosition=std::array<std::int32_t,3>;
struct PgoraiasAuxiliaryFrame {
    PgoraiasAuxiliaryPosition body{},lower{},upper{};
    PgoraiasAuxiliaryPosition particlePosition{},particleVelocity{};
    bool emit{};
};

// BTL_A5 0605898C..06058A92. The caller supplies the actor world
// position and the two hotpoints transformed by the original camera inverse.
// Reset anchors each update; do not accumulate the offsets. RNG calls occur
// in X, Z, gate, then (if emitted) particle velocity X, Z order.
template<class Random>
PgoraiasAuxiliaryFrame stepPgoraiasAuxiliary(
    PgoraiasAuxiliaryPosition actor,PgoraiasAuxiliaryPosition lower,
    PgoraiasAuxiliaryPosition upper,Random&& random) {
    PgoraiasAuxiliaryFrame frame;
    frame.body=actor;
    frame.lower=lower;
    frame.upper=upper;
    frame.body[1]=frame.lower[1]=frame.upper[1]=0;
    frame.body[0]=formationAdd(frame.body[0],std::int32_t(random()&0x333u)-0x199);
    frame.body[2]=formationAdd(frame.body[2],std::int32_t(random()&0x333u)-0x199);
    frame.lower[0]=formationAdd(frame.lower[0],-0x1000);
    frame.upper[0]=formationAdd(frame.upper[0],0x1000);
    frame.emit=(random()&2u)!=0;
    if(frame.emit) {
        frame.particlePosition=frame.body;
        frame.particlePosition[1]=formationAdd(frame.particlePosition[1],0x2000);
        frame.particleVelocity[0]=std::int32_t(random()&0xffu)-127;
        frame.particleVelocity[2]=std::int32_t(random()&0xfffu)-0x7ff;
    }
    return frame;
}
}
