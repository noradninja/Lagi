#pragma once
#include "native_vdp1_frame_control.h"

namespace lagi {
// VDP1 manual ST-013-R3, 2 (Frame buffer) and 4.2 (FBCR): VBlank erase
// acts on the outgoing display bank, then FBCR manual change exchanges
// display and draw roles. A newly drawn command list is not itself a swap.
// Disc 1 MAIN 06030BF4 / 06030B38 gates both erase and the complementary
// background polygon; 06030900..0E initializes zero erase data, EWLR=0,
// EWRR=58E0; 06030998..EA initializes the bottom clear polygon.
// This is a prospective physical-role plan, not native scanout scheduling.
constexpr unsigned noVdp1FieldBank=2;
struct NativeVdp1FieldBankPlan {
    unsigned previousDraw=noVdp1FieldBank;
    unsigned previousDisplay=noVdp1FieldBank;
    unsigned draw=noVdp1FieldBank;
    unsigned display=noVdp1FieldBank;
    unsigned erase=noVdp1FieldBank;
    bool clearPolygon{};
    bool valid{};
};
constexpr NativeVdp1FieldBankPlan planVdp1FieldBanks(unsigned previousDraw,
    std::uint8_t inhibitSwap,std::uint8_t retain) {
    if(previousDraw>=2)return {};
    const auto control=decodeVdp1FrameControl(inhibitSwap,retain);
    const unsigned previousDisplay=previousDraw^1u;
    const unsigned draw=control.swapFramebuffer?previousDisplay:previousDraw;
    return {previousDraw,previousDisplay,draw,draw^1u,
        control.eraseDuringVblank?previousDisplay:noVdp1FieldBank,
        !control.skipBackgroundPolygon,true};
}
} // namespace lagi
