#pragma once
#include "lagi/garil_gigralyph_initial_motion.h"
#include <cstdint>

namespace lagi {
// Controller +EC/+EE and actor +414 are independently stored signed words.
inline std::int16_t gigralyphSignedWord(std::int32_t value) {
    const auto bits=std::uint32_t(value)&0xffffu;
    return static_cast<std::int16_t>(bits<0x8000u?int(bits):int(bits)-0x10000);
}
struct GigralyphDamageState { std::int16_t pending{},cumulative{},hp{}; };
inline bool gigralyphDamageBlocked(std::uint32_t flags) {return (flags&0x10000000u)!=0;}
inline bool gigralyphAcceptHit(std::uint32_t flags,std::uint32_t targetFlags) {
    return !(flags&0x90000000u) && (targetFlags&0x80000u);
}
struct GigralyphHitReaction {
    bool particle{},flash{},strong{};
    std::int16_t reactionTimer{},holdTimer{};
    std::int32_t impulseScale{};
};
// 0605C70A..0605C81E, 0605A0C4. The impulse is added to the
// angular velocity, not the rotation target. Unknown impact kinds have
// no defined impulse coefficients in the native switch; avoid host UB.
inline GigralyphHitReaction gigralyphHitReaction(unsigned impact) {
    switch(impact) {
    case 1:return {true,true,true,5,150,0x18000};
    case 2:return {true,true,false,10,0,0x20000};
    case 3:return {true,false,false,0,0,0x40000};
    default:return {};
    }
}
inline void applyGigralyphHitImpulse(GigralyphVec& velocity,const GigralyphVec& impact,unsigned kind) {
    const auto scale=gigralyphHitReaction(kind).impulseScale;
    for(unsigned axis=0;axis<3;++axis)velocity[axis]=formationAdd(velocity[axis],formationMultiply(scale,impact[axis]));
}
inline void accountGigralyphHit(GigralyphDamageState& state,std::int16_t damage) {
    state.pending=gigralyphSignedWord(state.pending+damage);
    state.cumulative=gigralyphSignedWord(state.cumulative+damage);
    state.hp=state.hp<damage?0:gigralyphSignedWord(state.hp-damage);
}
// MOV.W @(disp,Rm),R0 (85md) scales disp by TWO bytes. The archived
// disassembler prints the raw nibble, not the effective byte offset.
constexpr std::uint32_t gigralyphHpWordEA(unsigned form) {
    return form<=4 ? 0x00201854u+8u*form:0;
}
constexpr std::uint32_t gigralyphThresholdEA(unsigned form) {
    return form>=1 ? gigralyphHpWordEA(form):0;
}
struct GigralyphDamageDecision {
    bool display{},finishMeter{},retireAuxMeter{},deathSetup{},setFB7{};
    std::uint8_t signal{};
};
// 0605CB3C..0605CD0C: display positive pending damage only during
// the engine display gate, then compare the CUMULATIVE signed word
// against the current COMMON threshold. A signal is not victory.
inline GigralyphDamageDecision gigralyphPendingDamage(const GigralyphDamageState& state,
    std::uint32_t flags,bool displayGate,unsigned form,std::int16_t threshold) {
    GigralyphDamageDecision result{};
    if(gigralyphDamageBlocked(flags)||!displayGate||state.pending<=0)return result;
    result.display=true;
    if(!gigralyphThresholdEA(form))return result;
    if(state.cumulative>=threshold) {
        result.signal=static_cast<std::uint8_t>(form);
        result.finishMeter=true;
        result.retireAuxMeter=form==2||form==3;
        result.deathSetup=form==4;
    }
    if(form==4) {
        const auto half=threshold/2-(threshold<0 && threshold%2!=0?1:0);
        result.setFB7=state.cumulative>=half;
    }
    return result;
}
}
