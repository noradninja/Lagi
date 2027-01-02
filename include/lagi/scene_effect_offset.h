#pragma once
namespace lagi {
// VDP2 CLOFEN/CLOFSL bits 0,4,6 are NBG0, RBG0 and SPR. The direct
// renderer can separate these layers when only the scenery has an offset.
constexpr bool separateEffectOffset(unsigned enable,unsigned select,
                                    int br,int bg,int bb) {
    constexpr unsigned layers=0x51;
    return (enable&layers)==layers && (select&layers)==0x40 &&
        br==0 && bg==0 && bb==0;
}
}
