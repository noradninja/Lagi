#pragma once
#include <array>
#include <cstdint>
#include "lagi/garil_pgoraias_actor.h"

namespace lagi {
struct PgoraiasQuadrants { std::uint8_t safe{},danger{}; };
// 0607EC1E: table 060B4420 rotates the absolute quadrant; 060B4528
// supplies the shift for the two-bit field of attack-row byte +1E.
// Caller clears existing engine quadrant masks before publishing these.
constexpr PgoraiasQuadrants pgoraiasQuadrantStatus(std::uint8_t groupOrientation,
    std::uint8_t attackRowStatus,bool groupActive) {
    PgoraiasQuadrants result{};
    if(groupOrientation>=4)return result;
    for(unsigned q=0;q<4;++q) {
        const auto relative=(q+6u-groupOrientation)&3u;
        const auto value=groupActive?((attackRowStatus>>(6-2*relative))&3u):0u;
        if(value==3)result.safe|=std::uint8_t(1u<<q);
        if(value==0)result.danger|=std::uint8_t(1u<<q);
    }
    return result;
}
struct PgoraiasCompletion {
    std::uint8_t mode=1,phase=0;
    std::int16_t remaining=60;
};
struct PgoraiasCompletionEvents { bool releaseAttack{},clearRunningCount{},finish{}; };
// Host mailbox guard: an absent heartbeat alone cannot prove defeat if a
// scheduled actor was paused or never initialized. The final defeated actor
// still publishes its last native heartbeat before mode 6 retires it.
enum class PgoraiasGroupState { Active, Waiting, Defeated, Failed };
inline PgoraiasGroupState pgoraiasGroupState(const std::array<LagiPgoraiasActorLink,6>& actors) {
    using Link=LagiPgoraiasActorLink;
    bool heartbeat=false,allDefeated=true;
    for(const auto& actor:actors) {
        if(actor.state!=Link::State::Ready && actor.state!=Link::State::Defeated)
            return PgoraiasGroupState::Failed;
        if(actor.attackState==Link::AttackState::Failed ||
           (actor.state==Link::State::Ready && !actor.task))
            return PgoraiasGroupState::Failed;
        heartbeat|=actor.alive;
        allDefeated&=actor.state==Link::State::Defeated;
    }
    if(heartbeat)return PgoraiasGroupState::Active;
    return allDefeated?PgoraiasGroupState::Defeated:PgoraiasGroupState::Waiting;
}
// 0607EB50: actor updates set the group liveness byte each scheduler pass.
// Controller enters mode 3 only when no group published activity. Failure
// to construct an actor must be handled before calling this path.
inline bool pgoraiasGroupActive(PgoraiasCompletion& state,bool anyGroupActive) {
    if(state.mode==3)return false;
    if(anyGroupActive)return true;
    state.mode=3;state.phase=0;return false;
}
// 0607FC38, descriptor +1C == 0 (subbattle 15 only). The controller
// remains scheduled until the authored signed count becomes negative.
inline PgoraiasCompletionEvents pgoraiasCompletionStep(PgoraiasCompletion& state,
    bool engineFrozen,unsigned battleMode,unsigned previousOverlay,unsigned subBattle) {
    PgoraiasCompletionEvents events{};
    if(state.mode!=3)return events;
    if(state.phase==0){state.phase=10;return events;}
    if(state.phase!=10)return events;
    events.releaseAttack=engineFrozen&&battleMode>6;
    // 0607FD56..0607FD7A: manager +4 == 9 AND engine +3B0 == 4.
    // BF at 0607FD6A goes to the decrement, not the zero-count branch.
    if(previousOverlay==9&&subBattle==4){events.clearRunningCount=true;return events;}
    state.remaining=state.remaining==-32768?32767:std::int16_t(state.remaining-1);
    events.finish=state.remaining<0;
    return events;
}
} // namespace lagi
