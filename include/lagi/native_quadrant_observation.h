#pragma once

#include <cstdint>

namespace lagi {

// Read-only descriptions of the two existing shared service representations.
// A radar publication and a target's high-nibble mask are not interchangeable.
// Invalid indices are reported as zero bits, never wrapped into an eligible one.
constexpr std::uint16_t nativeRadarQuadrantBit(unsigned quadrant)
{
    return quadrant < 4 ? std::uint16_t(1u << quadrant) : 0;
}

constexpr std::uint32_t nativeTargetQuadrantBit(unsigned quadrant)
{
    return quadrant < 4 ? (0x80000000u >> quadrant) : 0;
}

struct NativeRadarObservation {
    std::uint16_t safe;
    std::uint16_t danger;
    std::uint16_t attack;
    std::uint16_t quadrantBit;
};

constexpr NativeRadarObservation observeNativeRadar(std::uint16_t status,
                                                    unsigned quadrant)
{
    return {std::uint16_t(status & 0xf), std::uint16_t((status >> 4) & 0xf),
            std::uint16_t((status >> 8) & 0xf), nativeRadarQuadrantBit(quadrant)};
}
}
