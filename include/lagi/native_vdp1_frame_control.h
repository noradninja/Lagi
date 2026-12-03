#pragma once
#include <cstdint>

namespace lagi {
// MAIN 06030BF4 and 06030B38. Both bytes participate in the
// erase/background gate, but only graphics+4 suppresses the FBCR swap.
// Nonzero bytes are significant, not just bit zero.
struct Vdp1FrameControl {
    bool eraseDuringVblank;
    bool skipBackgroundPolygon;
    bool swapFramebuffer;
};
constexpr Vdp1FrameControl decodeVdp1FrameControl(std::uint8_t inhibitSwap,
                                                 std::uint8_t retain) {
    const bool suppressErase=inhibitSwap!=0 || retain!=0;
    return {!suppressErase,suppressErase,inhibitSwap==0};
}

// Renderer bookkeeping only. A bank is a logical VDP1 color/coverage
// surface, never the composited display buffer or its depth surface.
// The backend supplies the physical bank and whether the corresponding
// erase was suppressed; this class does not infer hardware erase timing
// from the current game's request or from the GXM display-buffer index.
class NativeVdp1History {
public:
    struct Ticket {
        std::uint64_t serial{};
        unsigned bank{};
        bool preserve{};
    };
    // Identity must change for overlay, resolution, layout, or resource
    // replacement. The renderer must reset on unsupported/direct paths.
    bool begin(std::uint64_t identity,std::uint64_t publication,unsigned bank,
               bool eraseSuppressed,Ticket& out) {
        out={};
        if(!identity || !publication || bank>=2 || pending_)return false;
        if(identity_!=identity) {
            reset();identity_=identity;
        }
        if(publication<=last_)return false;
        // A gap may hide an unobserved erase/swap. Discard both histories.
        if(last_ && publication-last_!=1)valid_[0]=valid_[1]=false;
        if(++serial_==0)++serial_;
        pending_=serial_;pendingPublication_=publication;pendingBank_=bank;
        out={pending_,bank,eraseSuppressed && valid_[bank]};
        return true;
    }
    // Accept only after the isolated VDP1 store and its presentation
    // have succeeded. Failure makes the possibly modified bank invalid;
    // a retry of the same publication cannot load its partial pixels.
    bool finish(const Ticket& ticket,bool accepted) {
        if(!pending_ || ticket.serial!=pending_ || ticket.bank!=pendingBank_)
            return false;
        valid_[pendingBank_]=accepted;
        if(accepted)last_=pendingPublication_;
        pending_=pendingPublication_=0;
        return true;
    }
    void reset() {
        valid_[0]=valid_[1]=false;
        identity_=last_=pending_=pendingPublication_=0;
        pendingBank_=0;
        // Do not reset serial: a previously issued ticket stays stale.
    }
private:
    std::uint64_t identity_{},last_{},serial_{},pending_{},pendingPublication_{};
    unsigned pendingBank_{};
    bool valid_[2]{};
};
}
