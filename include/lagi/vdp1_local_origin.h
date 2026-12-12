#pragma once
#include <cstdint>

namespace lagi {
// Convert a native list's local coordinates to the centered logical canvas
// already consumed by Neptune. This is translation, not aspect scaling.
struct Vdp1LocalOrigin {
    std::int16_t x = 176;
    std::int16_t y = 112;

    template<class Command>
    constexpr void normalize(Command& command) const {
        const int dx = int(x) - 176;
        const int dy = int(y) - 112;
        if (!dx && !dy) return;
        const auto shift = [&](std::int16_t& px, std::int16_t& py) {
            px = static_cast<std::int16_t>(int(px) + dx);
            py = static_cast<std::int16_t>(int(py) + dy);
        };
        // Only coordinate-bearing fields are translated. In particular,
        // normal sprite size and scaled sprite XB/YB (zoom dimensions) are
        // not absolute positions; the existing renderer uses A/C corners.
        switch (command.cmdCtrl & 15u) {
        case 0: shift(command.xa, command.ya); break;
        case 1:
            shift(command.xa, command.ya);
            if (!(command.cmdCtrl & 0x0F00u))
                shift(command.xc, command.yc);
            break;
        case 2: case 3: case 4: case 5:
            shift(command.xa, command.ya);
            shift(command.xb, command.yb);
            shift(command.xc, command.yc);
            shift(command.xd, command.yd);
            break;
        case 6:
            shift(command.xa, command.ya);
            shift(command.xb, command.yb);
            break;
        default: return; // setup/control records do not carry draw positions
        }
        if (command.leftEdgeAnchored)
            command.leftEdgeOrigin = static_cast<std::int16_t>(int(command.leftEdgeOrigin) + dx);
    }
};
} // namespace lagi
