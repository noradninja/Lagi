#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace neptune {

// A proof describes one interval in the canonical flattened stream, not
// model content in general. A globally increasing write stamp means the
// maximum stamp of a fixed interval changes on ANY subsequent write to it.
// Never reset or wrap the clock while resident entries can retain proofs.
struct GeometryPayloadProof {
    std::size_t first=0;
    std::size_t count=0;
    std::uint64_t revision=0;
    explicit operator bool() const noexcept { return count && revision; }
    bool operator==(const GeometryPayloadProof& b) const noexcept {
        return first==b.first && count==b.count && revision==b.revision;
    }
};

template<std::size_t Slots>
class GeometryPayloadRevisions {
public:
    void wrote(std::size_t slot) noexcept {
        if(slot>=Slots || clock_==std::numeric_limits<std::uint64_t>::max()) {
            failed_=true;
            return;
        }
        stamps_[slot]=++clock_;
    }
    std::uint64_t stamp(std::size_t slot) const noexcept {
        return !failed_ && slot<Slots ? stamps_[slot] : 0;
    }
    GeometryPayloadProof proof(std::size_t first,std::size_t count) const noexcept {
        if(failed_ || first>=Slots || !count || count>Slots-first) return {};
        std::uint64_t newest=0;
        for(std::size_t i=first;i<first+count;++i) {
            const auto s=stamps_[i];
            if(!s) return {};
            if(s>newest) newest=s;
        }
        return {first,count,newest};
    }
    // Invalidate all interval proofs without recycling a revision number.
    void invalidate() noexcept { stamps_.fill(0); }
private:
    std::array<std::uint64_t,Slots> stamps_{};
    std::uint64_t clock_=0;
    bool failed_=false;
};

} // namespace neptune
