#pragma once
#include <array>
#include <cstdint>

namespace lagi {
// 0607F76A: one group, at most six members. Keep queued and active
// separate: controller publishes requests before the child acknowledges.
enum class PgoraiasTurnMember : std::uint8_t { Unavailable, Eligible, Queued, Active, Done, Failed };
struct PgoraiasTurn {
    std::uint8_t phase=1;
    std::int16_t delay=0;
};
struct PgoraiasTurnEvent {
    std::uint8_t requestMask{};
    bool releaseAttack{},idle{},failed{};
};
// Native type-3 bodies all encode zero spacing, count 8, concurrency 2.
// The controller owns the pending set; actor tasks own the active handshake.
inline PgoraiasTurnEvent stepPgoraiasTurn(PgoraiasTurn& turn,
    std::array<PgoraiasTurnMember,6>& members,bool ready,
    unsigned total,unsigned simultaneous) {
    PgoraiasTurnEvent event{};
    using M=PgoraiasTurnMember;
    for(auto m:members)if(m==M::Failed){event.failed=true;return event;}
    switch(turn.phase) {
    case 1: {
        if(!ready)return event;
        unsigned selected=0;
        for(auto& m:members)if(m==M::Eligible && selected<total){m=M::Queued;++selected;}
        turn.phase=selected?2:0x1e;
        turn.delay=0;
        return event;
    }
    case 2: {
        // Native predecrement test. Zero spacing leaves the timer negative;
        // it is not a separate artificial delay between each pair.
        if(turn.delay>=0 && --turn.delay>=0)return event;
        unsigned active=0;
        for(auto m:members)active+=m==M::Active;
        if(active>=simultaneous)return event;
        for(unsigned i=0;i<members.size() && active<simultaneous;++i) {
            if(members[i]!=M::Queued)continue;
            members[i]=M::Active;
            event.requestMask|=std::uint8_t(1u<<i);
            ++active;
        }
        for(auto m:members)if(m==M::Queued)return event;
        turn.phase=3;
        return event;
    }
    case 3:
        for(auto m:members)if(m==M::Active)return event;
        turn.phase=0x1e;
        return event;
    case 0x1e:
        event.releaseAttack=true;
        turn.phase=0x20;
        return event;
    case 0x20:
        event.idle=true;
        return event;
    default:
        event.failed=true;
        return event;
    }
}
}
