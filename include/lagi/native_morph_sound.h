#pragma once
#include <array>
#include <cstdint>
#include <algorithm>

namespace lagi {
// MAIN 0601AEE0 / 0601B000 / 0601B220 / 0601B46A / 0601B2B0.
// Native SCSP driver packet fields; byte 1 is reserved. No PCM synthesis.
struct MorphSoundPacket {
    std::uint8_t type, p1, p2, p3, p4;
    constexpr bool operator==(const MorphSoundPacket&) const = default;
};
using MorphSoundVolumes = std::array<std::int16_t,8>;

constexpr std::array<MorphSoundPacket,4> morph_sound_parameters(int x,int y)
{
    // Azel bounds each selector coordinate by 0x800. Guard malformed inputs
    // at the protocol boundary without altering any valid authored position.
    x=std::clamp(x,-2048,2048);
    y=std::clamp(y,-2048,2048);
    const int horizontal=120+20*x/2048;
    const auto bend=static_cast<std::uint8_t>(64+50*y/2048);
    const auto left=static_cast<std::uint8_t>(std::min(horizontal,120));
    const auto right=static_cast<std::uint8_t>(std::min(240-horizontal,120));
    return {{{9,6,0x80,0,bend},{9,6,0x81,0,bend},
             {9,3,0x80,7,left},{9,3,0x81,7,right}}};
}

// Worker-owned transaction only. Native task state drives trigger/update and
// the four-draw restore delay. Sequence replacement and delivery fencing are
// integration responsibilities; this class never touches SCSP memory.
class MorphSoundTransaction {
public:
    enum class Phase { Idle, Primed, Playing, Released };
    std::uint32_t owner() const { return owner_; }
    Phase phase() const { return phase_; }
    template<class Emit>
    bool begin(std::uint32_t owner,const MorphSoundVolumes& volumes,Emit&& emit)
    {
        if(!owner || phase_!=Phase::Idle)return false;
        owner_=owner;
        saved_=volumes;
        for(auto& v:saved_)if(v<0)v=127;
        emit(MorphSoundPacket{5,4,127,0,0});
        for(std::uint8_t i=0;i<8;++i)
            if(i!=4)emit(MorphSoundPacket{5,i,100,2,0});
        emit(MorphSoundPacket{1,4,1,16,0});
        phase_=Phase::Primed;
        return true;
    }
    template<class Emit>
    bool trigger(std::uint32_t owner,int x,int y,Emit&& emit)
    {
        if(!matches(owner,Phase::Primed))return false;
        for(auto p:morph_sound_parameters(x,y))emit(p);
        emit(MorphSoundPacket{9,1,0x80,57,127});
        emit(MorphSoundPacket{9,1,0x81,57,127});
        phase_=Phase::Playing;
        return true;
    }
    template<class Emit>
    bool update(std::uint32_t owner,int x,int y,Emit&& emit)
    {
        if(!matches(owner,Phase::Playing))return false;
        for(auto p:morph_sound_parameters(x,y))emit(p);
        return true;
    }
    template<class Emit>
    bool release(std::uint32_t owner,Emit&& emit)
    {
        if(owner!=owner_ || (phase_!=Phase::Primed && phase_!=Phase::Playing))return false;
        emit(MorphSoundPacket{9,0,0x80,57,127});
        emit(MorphSoundPacket{9,0,0x81,57,127});
        phase_=Phase::Released;
        return true;
    }
    template<class Emit>
    bool restore(std::uint32_t owner,Emit&& emit)
    {
        if(!matches(owner,Phase::Released))return false;
        for(std::uint8_t i=0;i<8;++i)
            emit(MorphSoundPacket{5,i,static_cast<std::uint8_t>(saved_[i]),2,0});
        phase_=Phase::Idle;
        owner_=0;
        return true;
    }
    template<class Emit>
    bool abort(Emit&& emit)
    {
        if(phase_==Phase::Idle)return false;
        const auto owner=owner_;
        release(owner,emit);
        return restore(owner,emit);
    }
private:
    bool matches(std::uint32_t owner,Phase phase) const
    { return owner!=0 && owner==owner_ && phase_==phase; }
    std::uint32_t owner_=0;
    Phase phase_=Phase::Idle;
    MorphSoundVolumes saved_{};
};
}
