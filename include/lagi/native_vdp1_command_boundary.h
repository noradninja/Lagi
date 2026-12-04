#pragma once
#include "native_vdp1_frame_control.h"

namespace lagi {
// MAIN 0603091A initializes graphics+2 to zero. 06030B38 reads that
// command-list selector before examining +4/+5, then 06030B74..80
// issues FBCR=3 and XORs the selector only when +4 is clear. The
// following pointer reload uses the *resulting* selector (06030B82..AC).
// Neither this selector nor the scanout buffer index identifies a physical
// VDP1 color/coverage history bank. The renderer must resolve that separately.
struct NativeVdp1CommandBoundary {
    Vdp1FrameControl control{};
    std::uint8_t previousCommandList{};
    std::uint8_t nextCommandList{};
    bool valid{};
};
constexpr NativeVdp1CommandBoundary planVdp1CommandBoundary(
    std::uint8_t commandList,std::uint8_t inhibitSwap,std::uint8_t retain) {
    if(commandList>1)return {};
    const auto control=decodeVdp1FrameControl(inhibitSwap,retain);
    return {control,commandList,std::uint8_t(commandList^(control.swapFramebuffer?1u:0u)),true};
}
} // namespace lagi
