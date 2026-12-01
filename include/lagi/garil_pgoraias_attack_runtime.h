#pragma once
#include <cstdint>

namespace lagi {
struct PgoraiasAttackCommand {
    std::uint8_t type{}, hotpoint{}, shots{};
    std::uint32_t body{}, factory{};
};

// Only the four authored subbattle-15 descriptors are accepted. Read the
// nested callback table rather than treating attack names as executable IDs.
template<class Read8,class Read16,class Read32>
bool readPgoraiasAttackCommand(std::uint32_t ea,Read8 byte,Read16 word,
    Read32 longword,PgoraiasAttackCommand& result) {
    result={};
    if(ea==0x060ADE6C) {
        return byte(ea+8)==0 && longword(ea)==0 && longword(ea+4)==0;
    }
    if(ea!=0x060ADE08 && ea!=0x060ADE34 && ea!=0x060ADE60)return false;
    const auto body=longword(ea);
    const auto expectedBody=ea==0x060ADE08?0x060ADDF8u:
        ea==0x060ADE34?0x060ADE24u:0x060ADE50u;
    const auto expectedFactory=ea==0x060ADE08?0x06058CF2u:
        ea==0x060ADE34?0x06058D36u:0x06058DB4u;
    if(byte(ea+8)!=3 || body!=expectedBody || longword(body+8)!=expectedFactory ||
        word(body+6)!=0 || word(body+14)!=0 || byte(body+4)!=0)return false;
    const auto descriptor=body-16;
    if(longword(descriptor)!=0 || longword(descriptor+4)!=0x06058C24 ||
        longword(descriptor+8)!=0x06058CD2 || longword(descriptor+12)!=0)return false;
    result.type=3;result.body=body;result.factory=expectedFactory;
    result.hotpoint=ea==0x060ADE08?1:ea==0x060ADE34?3:2;
    result.shots=ea==0x060ADE08?2:1;
    return true;
}

// 06058C24 then 06058CD2 are separate callbacks in the same task update.
// Both test OLD signed counters. A timer initialized to one first fires on
// update three, not update two; the lifetime 60 expires on update 62.
struct PgoraiasEmitterState {
    std::int16_t countdown=1,interval=1,lifetime=60;
    std::uint8_t shots{};
};
struct PgoraiasEmitterEvent { bool fire{},finish{}; };
inline PgoraiasEmitterEvent stepPgoraiasEmitter(PgoraiasEmitterState& state) {
    PgoraiasEmitterEvent event{};
    if(state.countdown--<0) {
        state.countdown=state.interval;
        if(state.shots){--state.shots;event.fire=true;}
    }
    event.finish=state.lifetime--<0;
    return event;
}
}
