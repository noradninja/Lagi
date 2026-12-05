#pragma once
#include <cstdint>

namespace lagi {
struct NativeVdp1RetentionReceipt {
    std::uint64_t epoch{},serial{},publication{};
    bool accepted{};
};
// Game-thread state only. Render receipts cross the existing frame-slot
// semaphore; no scheduler task or graphics-register pointer crosses threads.
class NativeVdp1Retention {
public:
    std::uint64_t request(std::uint64_t epoch) {
        if(!epoch || serial_)return 0;
        if(++sequence_==0)++sequence_;
        epoch_=epoch;serial_=sequence_;return serial_;
    }
    std::uint64_t pending(std::uint64_t epoch) const {
        return epoch && epoch==epoch_ && !completed_?serial_:0;
    }
    bool complete(const NativeVdp1RetentionReceipt& receipt) {
        if(!serial_ || completed_ || receipt.epoch!=epoch_ || receipt.serial!=serial_)return false;
        completed_=true;accepted_=receipt.accepted && receipt.publication!=0;return true;
    }
    // Called before the next authored update: a missing receipt faults the
    // effect, rather than replaying the wrong pose on a later publication.
    bool take(std::uint64_t serial) {
        if(!serial || serial!=serial_)return false;
        const bool result=completed_&&accepted_;reset();return result;
    }
    void cancel(std::uint64_t serial) {if(serial && serial==serial_)reset();}
    void reset(){epoch_=serial_=0;completed_=accepted_=false;}
private:
    std::uint64_t sequence_{},epoch_{},serial_{};
    bool completed_{},accepted_{};
};
}
