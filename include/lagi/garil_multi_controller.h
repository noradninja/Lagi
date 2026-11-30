#pragma once
#include <cstdint>

namespace lagi {

// BTL_A5 06058490..06058586. The lead orientation is stored in the
// high word of its flags. 06061C2C/06061C6A write safety/danger bits.
// Preserve the attack nibble and upper bits: the original only clears
// safety/danger. 060584E4 tests all ten member flags for bit 2; when a
// member lacks it, only the authored absolute sector (0 or 2) survives
// the danger-mask filtering. The opposite of the lead is the initial
// danger sector, not all three non-safe sectors.
constexpr std::uint16_t garilMultiQuadrantStatus(std::uint16_t previous,
    std::uint32_t leadFlags, bool memberLacksFlag2, bool controllerFlag34)
{
    const unsigned lead = (leadFlags >> 16) & 3u;
    const unsigned opposite = (lead + 2u) & 3u;
    const bool danger = !memberLacksFlag2 || opposite == (controllerFlag34 ? 2u : 0u);
    return static_cast<std::uint16_t>((previous & 0xFF00u) | (1u << lead) |
        (danger ? (1u << (opposite + 4u)) : 0u));
}

// BTL_A5 060576BC..06057738. 0x1000 is consumed even in the opposite
// quadrant (no attack); bit 2 suppresses consumption. A nonzero nextMode
// requests engine mode 9 and resets the formation submode to zero.
struct GarilMultiReaction {
    std::uint32_t leadFlags;
    std::uint8_t nextMode;
};
constexpr GarilMultiReaction garilMultiReaction(std::uint32_t leadFlags,
    unsigned dragonQuadrant)
{
    if ((leadFlags & 2u) || !(leadFlags & 0x1000u))
        return {leadFlags, 0};
    const unsigned relative = (dragonQuadrant + 4u - ((leadFlags >> 16) & 3u)) & 3u;
    return {leadFlags & ~0x1000u,
        static_cast<std::uint8_t>(relative == 0u ? 3u : relative == 2u ? 0u : 2u)};
}

// BTL_A5 06057664..060576BA. Only advance once all eleven actors
// advertise flag 0x40. The optional palette task receives its stop
// signal while the countdown runs. The initial timer is 0x5A (90),
// and retirement occurs after decrementing below zero, not at zero.
struct GarilMultiCompletion {
    std::int16_t remaining;
    bool signalPalette;
    bool finished;
};
constexpr GarilMultiCompletion garilMultiCompletionStep(std::int16_t remaining,
    bool leadReady, std::uint16_t readyMembers, bool palettePresent)
{
    if (!leadReady || (readyMembers & 0x03FFu) != 0x03FFu)
        return {remaining, false, false};
    const int next = remaining == -32768 ? 32767 : static_cast<int>(remaining) - 1;
    return {static_cast<std::int16_t>(next), palettePresent, next < 0};
}

} // namespace lagi
