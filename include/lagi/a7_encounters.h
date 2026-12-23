#pragma once
#include <array>
#include <cstdint>

namespace lagi::a7 {
using Weights=std::array<std::int16_t,4>;
// BTL_A7 0605816C, 06058FFA, 0605A690..A6D2, 06054CD4.
// These are damage factors in tenths, shared by damage and the WEAK HUD.
constexpr Weights weights(int slot,int variant) {
    switch(slot) {
    case 14: return {20,10,1,10};
    case 16: return {20,10,20,10};
    case 18: return variant==2 ? Weights{12,10,10,10} : Weights{0,10,12,10};
    default: return {10,10,10,10};
    }
}

// The six-skimmer factory writes +F000 both to current and target Y
// (06059D48..50). The paired formation has its own altitude table.
constexpr int centerLift(unsigned factory) {return factory==0x06059d14 ? 0xf000 : 0;}
constexpr int diveStep=0x999;
constexpr int diveBottom=-0xd000;
constexpr int depth(int old,bool diving) {
    if (diving) return old<diveBottom+diveStep ? diveBottom : old-diveStep;
    return old>-diveStep ? 0 : old+diveStep;
}
constexpr int liveIndex(unsigned mask,unsigned first) {
    for(unsigned i=0;i<8;++i) if(mask & (1u<<((first+i)&7)))return (first+i)&7;
    return -1;
}
} // namespace lagi
