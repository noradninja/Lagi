#pragma once
#include <array>
#include <cstdint>

namespace lagi {
// BTL_A3 06061318 uses the CURRENT overlay and subbattle (not the field
// encounter index). Lathum 12/0 and Pgoraias 1/15 take the ordinary path.
constexpr bool bossResultUsesGrowthTask(unsigned overlay,unsigned subbattle) {
    return (subbattle==0 && (overlay==0x11 || overlay==4 || overlay==0x16 || overlay==0x1a)) ||
        (overlay==0x0e && subbattle==2);
}
// The value is staged in the new task +12, not written to gameStats here.
constexpr std::int8_t bossResultStagedDragonLevel(std::int8_t level) {
    return static_cast<std::int8_t>(level>=7?7:level+1);
}
// Original five-word table, in award order. Caller must create the growth
// task first, then use mainGameState.setItemCount(item,1), not addItemCount.
template<class Read16>
std::array<std::uint16_t,5> bossResultUnlockIds(Read16 word) {
    std::array<std::uint16_t,5> ids{};
    for(unsigned i=0;i<ids.size();++i)ids[i]=word(0x060a96cc+2*i);
    return ids;
}
}
