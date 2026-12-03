#pragma once
#include <cstdint>
namespace lagi {
// 0609F052..0609F078: the growth channel's high nibble is the
// authored OR-accumulated pulse stage, not a separate pulse count.
constexpr int bossGrowthPulseReturnTicks(std::uint8_t flags) {
    return (flags>>4)>=4?20:10;
}
// 0609F0FC..0609F15E: phase0 starts from the authored color and
// ends at the result-light baseline; phase1 reverses those endpoints.
constexpr bool bossGrowthPulseEffectFirst(int phase) {return phase==0;}
}
