#pragma once
#include <cstddef>
#include <cstdint>
namespace lagi {
struct E022DragonCue {
    unsigned bone{};
    std::int32_t minimum{},maximum{},sound{};
};
// Original E022 update table at 0605FA98, descriptor at 0605E044.
// Read only the mounted overlay. Native callers must verify the live model and
// bone count before sampling the indicated pose rotation.
inline bool readE022DragonCue(const std::uint8_t* prg,std::size_t size,unsigned dragonType,E022DragonCue& out){
    if(!prg||size!=49208||dragonType>=9)return false;
    auto word=[&](unsigned p){return unsigned(prg[p])*256u+prg[p+1];};
    auto lng=[&](unsigned p){return (std::uint32_t(word(p))<<16)|word(p+2);};
    auto signed32=[](std::uint32_t x){return x<0x80000000u?std::int32_t(x):std::int32_t(std::int64_t(x)-0x100000000ll);};
    const unsigned p=0xba98+12*dragonType;
    const auto bone=word(p),sound=word(0xa046);
    if(bone>=32||prg[0xa044]!=8||prg[0xa045]!=0)return false;
    E022DragonCue cue{bone,signed32(lng(p+4)),signed32(lng(p+8)),
        sound<0x8000u?std::int32_t(sound):std::int32_t(sound)-0x10000};
    if(cue.minimum>cue.maximum)return false;
    out=cue;return true;
}
// Saturn angles wrap in 28 bits. Unsigned subtraction reproduces SH-2
// register wrap without invoking signed-overflow UB on the host.
inline std::int32_t e022DragonAngleDelta(std::int32_t current,std::uint32_t previous){
    const auto delta=(std::uint32_t(current)-previous)&0x0fffffffu;
    return delta<0x08000000u?std::int32_t(delta):std::int32_t(delta)-0x10000000;
}
struct E022DragonCueState {
    std::uint32_t previous{0x80000000u};
    // A negative result means no sound this tick. Caller samples exactly one
    // live bone angle on the engine thread and submits any sound via Azel.
    std::int32_t update(const E022DragonCue& cue,std::int32_t angle){
        const auto delta=e022DragonAngleDelta(angle,previous);
        previous=std::uint32_t(angle);
        return angle>=cue.minimum&&angle<=cue.maximum&&delta< -0x222222&&cue.sound>=0?cue.sound:-1;
    }
};
}
