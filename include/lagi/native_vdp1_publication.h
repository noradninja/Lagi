#pragma once
#include <cstdint>

namespace lagi {
// Game-thread lifetime token. Every successful supported battle entry gets
// a new generation, even when the work-area address has been recycled.
// The borrowed owner address never enters a renderer snapshot.
class NativeVdp1OverlayEpoch {
public:
    void enter(const void* owner,bool supported) {
        owner_=supported?owner:nullptr;
        if(owner_ && ++generation_==0)++generation_;
    }
    void retire(const void* owner) {if(owner==owner_)owner_=nullptr;}
    std::uint64_t epoch(const void* owner) const {
        return owner && owner==owner_?generation_:0;
    }
private:
    const void* owner_{};
    std::uint64_t generation_{};
};
struct NativeVdp1Control {
    std::uint64_t epoch{};
    std::uint8_t inhibitSwap{},retain{};
    std::uint64_t request{}; // explicit authored +5 service, NOT a raw flag
};
struct NativeVdp1PublishedControl {
    NativeVdp1Control control{};
    std::uint64_t publication{};
};
// Staging and publication occur under the existing free-slot protocol.
// Rejected frames discard the staging copy, not the producer's flags.
// Only the actual consumer may acknowledge a one-shot request later.
class NativeVdp1ControlMailbox {
public:
    void stage(NativeVdp1Control control) {pending_=control.epoch?control:NativeVdp1Control{};}
    void discard() {pending_={};}
    NativeVdp1PublishedControl publish(std::uint64_t publication) {
        const auto control=pending_;discard();
        return publication?NativeVdp1PublishedControl{control,publication}:NativeVdp1PublishedControl{};
    }
private:
    NativeVdp1Control pending_{};
};
} // namespace lagi
