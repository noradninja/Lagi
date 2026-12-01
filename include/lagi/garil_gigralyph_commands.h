#pragma once
#include "lagi/garil_gigralyph_damage_runtime.h"

namespace lagi {
// 06061EF4: resolve native command callbacks; command 7 is selected
// by controller F9, not by the actor's independent model form.
inline std::uint32_t gigralyphCommandEA(unsigned command,unsigned controllerForm) {
    constexpr std::uint32_t entries[]={0,0x0605ce64,0x0605d220,0x0605d7aa,
        0x0605dcd0,0x0605e196,0x0605ec1c,0,0x0605e794,0,0,0x060604e0,
        0x06060978,0x06061064,0x06060ca6,0x06061886};
    if(command==7) {
        constexpr std::uint32_t forms[]={0,0x0605f370,0x0605f888,0x0605fea4};
        return controllerForm<4?forms[controllerForm]:0;
    }
    return command<16?entries[command]:0;
}
// Command 13 (06061064): timer/offset state only. The caller owns the
// actual camera begin/update/reset, effect 060739A0 and ground emitter.
// Keep +DC external: it is shared with other native movement callbacks.
struct GigralyphCommand13 {
    std::uint8_t phase{};
    std::int16_t timer{},soundTimer{};
    std::int32_t delta{};
    GigralyphVec camera418{},camera448{};
};
template<class Hooks>
void stepGigralyphCommand13(GigralyphCommand13& s,std::int32_t& displacement,
    std::uint8_t& command,bool ready,Hooks& hooks) {
    s.soundTimer=gigralyphSignedWord(s.soundTimer-1);
    if(s.soundTimer<=0){s.soundTimer=60;hooks.sound(0x69);}
    switch(s.phase) {
    case 0:
        if(!ready)return;
        s.phase=1;s.timer=180;hooks.sound(0x68);
        s.delta=0x400000/180;
        s.camera418={0,0,-0x200000};s.camera448={0,0,-0xa000};
        hooks.beginCamera(s.camera418,s.camera448);hooks.sound(0x6d);
        return;
    case 1:
        hooks.updateCamera(s.camera418,s.camera448);
        s.timer=gigralyphSignedWord(s.timer-1);
        if(s.timer>90)s.camera418[0]=formationAdd(s.camera418[0],0x555);
        else {
            if(s.timer==90)hooks.midpoint();
            if(s.timer<0)s.timer=0;
            s.camera418[2]=static_cast<std::int32_t>(std::int64_t(s.timer)*(-0x180000)/90-0x80000);
            s.camera418[0]=formationSubtract(s.camera418[0],0xaaa);
            s.camera448[2]=formationSubtract(s.camera448[2],0x555);
        }
        displacement=formationAdd(displacement,s.delta);
        if(displacement>=0){displacement=0;s.delta=0;s.timer=60;s.phase=2;}
        hooks.ground();return;
    case 2:
        hooks.updateCamera(s.camera418,s.camera448);
        s.timer=gigralyphSignedWord(s.timer-1);
        if(s.timer<0){s.phase=3;hooks.resetCamera();}
        hooks.ground();return;
    case 3:
        command=0;s.phase=0;s.timer=0;return;
    default:return;
    }
}
}
