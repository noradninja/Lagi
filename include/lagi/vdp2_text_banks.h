#pragma once
#include <cstddef>
#include <cstdint>

namespace lagi::vdp2_snapshot {
constexpr bool exchangeEligible(unsigned mode, bool retention, unsigned menu,
                                bool saveLayout, unsigned scope) {
    return mode>=1 && mode<=3 && !retention && !menu && !saveLayout && !scope;
}

// Only the producer changes indices, under the existing frame slot.
// The renderer reads front() until it returns that slot.
template<std::size_t Vram, std::size_t Cram>
class TextBanks {
    struct Bank {
        std::uint8_t vram[Vram];
        std::uint8_t cram[Cram];
    };
    Bank banks[2]{};
    unsigned current=0;
    bool recycled=false;
public:
    auto& front() { return banks[current]; }
    auto& pending() { return banks[current^1u]; }

    // Preserve the logical pending image before incremental staging,
    // movie publication or an independent frontend write to front().
    void restore() {
        if(recycled) pending()=front();
        recycled=false;
    }
    void beginStage(bool completeOverwrite) {
        if(!completeOverwrite) restore();
        recycled=false;
    }
    bool exchange(bool enabled, bool complete) {
        if(!enabled || !complete || recycled) return false;
        current^=1u;
        recycled=true;
        return true;
    }
};
}
