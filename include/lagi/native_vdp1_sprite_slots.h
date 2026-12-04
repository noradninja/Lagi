#pragma once
namespace lagi {
// Pinned Azel s_vdp1Context::m24_vdp1Packets[1024], master + slave.
// flushVdp1 merges both packet lists. Background, projected world effects,
// and foreground share one immutable vertex slice per submitted primitive
// until GXM finishes. The former 128-slot cap could starve late HUD draws.
inline constexpr unsigned kNativeVdp1SpriteSlots=2u*1024u;
constexpr bool reserveNativeVdp1SpriteSlot(unsigned& next,unsigned& slot) {
    if(next>=kNativeVdp1SpriteSlots)return false;
    slot=next++;
    return true;
}
}
