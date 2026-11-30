#pragma once
#include <cstdint>

namespace lagi {

struct GarilMultiMemberSeed {
    std::int32_t x, y, z;
    std::uint32_t orbitAngle, yaw;
    std::uint16_t driftTimer;
    std::int32_t bobAngle;
};

// Signed 16.16 product, rounded toward negative infinity as on SH-2.
// Products used here are bounded by the original byte-sized radius and
// sine/cosine table range, or the signed 28-bit RNG word and 0x28F.
constexpr std::int32_t garilMultiSeedMul(std::int32_t a, std::int32_t b)
{
    const auto product = static_cast<std::int64_t>(a) * b;
    return static_cast<std::int32_t>(product >= 0 ? product / 65536 : -((-product + 65535) / 65536));
}

// 0605D37C..0605D474, 0605D574..0605D580. The controller at
// 060585E8 passes R6=R7=0. The other factory entry modes are not covered.
// Read height and radius bytes from 060B1080+index and 060B108A+index.
// The injected RNG and trig lookups are the native runtime services, not
// independent host PRNG or floating-point approximations.
template<class Random, class Cos, class Sin>
GarilMultiMemberSeed garilMultiSeedMember(std::uint8_t height, std::uint8_t radius,
    Random&& random, Cos&& cosine, Sin&& sine)
{
    GarilMultiMemberSeed seed{};
    seed.orbitAngle = static_cast<std::uint32_t>(random()) & 0x0FFFFFFFu;
    const auto angle = (seed.orbitAngle >> 16) & 0xFFFu;
    const auto r = static_cast<std::int32_t>(radius) << 12;
    seed.x = garilMultiSeedMul(cosine(angle), r);
    seed.z = garilMultiSeedMul(sine(angle), r);
    seed.y = static_cast<std::int32_t>(height) << 12;
    seed.driftTimer = static_cast<std::uint16_t>((static_cast<std::uint32_t>(random()) >> 27) + 25);
    const bool negative = (static_cast<std::uint32_t>(random()) & 0x08000000u) != 0;
    const auto word = static_cast<std::uint32_t>(random());
    // Native sign selection ORs the upper nibble, or clears it; the sign
    // is not taken from the magnitude word itself.
    const auto signedWord = negative ? static_cast<std::int64_t>(word | 0xF0000000u) - 0x100000000LL
                                     : static_cast<std::int64_t>(word & 0x0FFFFFFFu);
    seed.bobAngle = garilMultiSeedMul(static_cast<std::int32_t>(signedWord), 0x28F);
    seed.yaw = 0x04000000u - seed.orbitAngle;
    return seed;
}

// 06055892..060558BA: central actor advances the 33-entry model table
// once per update before applying the model key. Read key at 060AD630.
constexpr std::uint8_t garilMultiNextLeadModelFrame(std::uint8_t frame)
{
    const unsigned next = static_cast<unsigned>(frame) + 1u;
    return static_cast<std::uint8_t>(next >= 33u ? 0u : next);
}

} // namespace lagi
