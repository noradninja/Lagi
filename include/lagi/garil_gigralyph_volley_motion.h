#pragma once
#include "lagi/garil_gigralyph_initial_motion.h"
namespace lagi {
// MAIN0602676E: unsigned shift counts >=32 saturate to the sign bit.
// A negative caller count is therefore NOT a left shift.
inline std::int32_t gigralyphArithmeticShift(std::int32_t value,std::uint32_t count) {
    if(count>=32)return value<0?-1:0;
    if(!count)return value;
    auto bits=std::uint32_t(value)>>count;
    if(value<0)bits|=(~std::uint32_t(0))<<(32-count);
    return formationSignedBits(bits);
}
// 0605796E..060579FE: retarget only at exact power-of-two countdowns.
inline void retargetGigralyphVolley(std::int16_t timer,const GigralyphVec& target,
    const GigralyphVec& position,const GigralyphVec& velocity,GigralyphVec& acceleration) {
    for(unsigned power=0;power<7;++power) {
        if(timer!=std::int32_t(1u<<power))continue;
        for(unsigned axis=0;axis<3;++axis)
            acceleration[axis]=formationSubtract(
                gigralyphArithmeticShift(formationSubtract(target[axis],position[axis]),2*power-1),
                gigralyphArithmeticShift(velocity[axis],power-1));
        break;
    }
}
}
