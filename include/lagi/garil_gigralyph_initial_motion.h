#pragma once
#include "lagi/native_formation_motion.h"
namespace lagi {
using GigralyphVec=std::array<std::int32_t,3>;
struct GigralyphInitialMotion {
    GigralyphVec local{0,-0x400000,0};
    GigralyphVec desired{0,0,-0x400000};
    GigralyphVec velocity{},world{},anchor{};
};
// 0605AFAE..0605AFC4 seeds Y current / Z desired, then calls
// 06059DEC. Initial controller F9=0 zeros the bob phase step/amplitude.
// The spring is added BEFORE damping the resulting velocity, unlike
// the generic formation helper. World and meter anchor are distinct.
inline void stepGigralyphInitialMotion(GigralyphInitialMotion& m,
    const GigralyphVec& center,const GigralyphVec& rootPose) {
    for(unsigned axis=0;axis<3;++axis) {
        auto v=formationAdd(m.velocity[axis],formationMultiply(
            formationSubtract(m.desired[axis],m.local[axis]),0x028f));
        v=formationSubtract(v,formationMultiply(v,0x3333));
        m.velocity[axis]=v;
        m.local[axis]=formationAdd(m.local[axis],v);
        m.world[axis]=formationAdd(center[axis],m.local[axis]);
        m.anchor[axis]=formationAdd(m.world[axis],rootPose[axis]);
    }
}
struct GigraInitialMotion {
    GigralyphVec local{0,0x17000,0},rotation{0,0x08000000,0},world{};
};
inline GigraInitialMotion initialGigraMotion(const GigralyphVec& center) {
    GigraInitialMotion result;
    for(unsigned axis=0;axis<3;++axis)result.world[axis]=formationAdd(center[axis],result.local[axis]);
    return result;
}
}
