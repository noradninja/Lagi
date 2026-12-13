#pragma once
#include <cstdint>
#include <vector>
#include <utility>

namespace lagi {
struct NativePaletteFrame {
    std::uint32_t address=0;
    std::uint16_t duration=0;
};
struct NativePaletteTrack {
    std::uint32_t offset=0,bytes=0;
    bool stopAtEnd=false;
    std::vector<NativePaletteFrame> frames;
};

// Shared native descriptor: u16 CRAM slot, +4 frame table pointer,
// +8 flags. Eight-byte frame records terminate with a null source.
// All reads use the caller's native memory service and checked file range.
template<class Read16,class Read32,class Read8,class Valid>
bool read_native_palette_track(std::uint32_t address,Read16 r16,Read32 r32,
    Read8 r8,Valid valid,NativePaletteTrack& out) {
    if(!valid(address,9))return false;
    NativePaletteTrack next;
    const auto flags=r8(address+8);
    next.bytes=(flags&2)?0x200u:0x20u;
    next.offset=std::uint32_t(r16(address))*next.bytes;
    next.stopAtEnd=(flags&1)!=0;
    if(next.offset>4096u || next.bytes>4096u-next.offset)return false;
    auto entry=r32(address+4);
    for(;;) {
        if(!valid(entry,8))return false;
        const auto source=r32(entry);
        if(!source)break;
        if(!valid(source,next.bytes))return false;
        next.frames.push_back({source,r16(entry+4)});
        if(entry>0xfffffff7u)return false;
        entry+=8;
    }
    if(next.frames.empty())return false;
    out=std::move(next);
    return true;
}

// Native decrement-before-fetch convention; duration N retains a frame
// for N ticks (zero also advances on the next tick). A looping terminator
// immediately emits frame zero, a one-shot terminator retires the task.
class NativePaletteCursor {
public:
    template<class Emit>
    bool advance(std::uint32_t ticks,const NativePaletteTrack& track,Emit emit) {
        if(track.frames.empty())return true;
        while(ticks && !finished_) {
            const auto held=remaining_>0?remaining_-1:0;
            if(ticks<=held){remaining_-=ticks;return false;}
            ticks-=held+1;
            if(index_==track.frames.size()) {
                if(track.stopAtEnd){finished_=true;break;}
                index_=0;
            }
            const auto& frame=track.frames[index_++];
            emit(frame.address,track.offset,track.bytes);
            remaining_=frame.duration;
        }
        return finished_;
    }
private:
    std::size_t index_=0;
    std::uint32_t remaining_=0;
    bool finished_=false;
};

// EPK uses remaining half-position; a paused frame advances zero ticks.
// Native creation adds one so the first draw emits the first palette.
// A backwards/restarted stream does not turn a negative delta into a
// huge unsigned tick count. The owning task still follows native teardown.
class NativePaletteClock {
public:
    void start(std::int32_t position) { previous_=std::int64_t(position)+1; }
    std::uint32_t ticks(bool cutsceneDone,std::int32_t position) {
        if(cutsceneDone)return 1;
        const auto delta=previous_-position;
        previous_=position;
        return delta>0?static_cast<std::uint32_t>(delta>0xffffffffll?0xffffffffll:delta):0;
    }
private:
    std::int64_t previous_=0;
};
}
