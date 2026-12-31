#pragma once
#include <cstdint>

namespace lagi {
// VDP1 RGB555 Gouraud offsets are biased by 16 per channel.
constexpr std::uint16_t nativeLineColor(std::uint16_t base, std::uint16_t shade) {
    unsigned result = base & 0x8000u;
    for (unsigned shift = 0; shift < 15; shift += 5) {
        const int value = ((base >> shift) & 31) + ((shade >> shift) & 31) - 16;
        result |= static_cast<unsigned>(value < 0 ? 0 : value > 31 ? 31 : value) << shift;
    }
    return static_cast<std::uint16_t>(result);
}
}
