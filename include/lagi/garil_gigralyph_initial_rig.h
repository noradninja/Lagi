#pragma once
#include <array>
#include <cstdint>

namespace lagi {
// Original BTL_A5_2 factories: 0605A948 (large actor) and 060584BC
// (small actor). These are bundle slot keys, not offsets in a host task.
struct GigralyphInitialModel {
    std::uint16_t hierarchy{},pose{};
    std::uint32_t hotpoints{};
    std::array<std::uint32_t,3> localPositionBits{};
    std::uint8_t bones{},targetCount{};
};
struct GigralyphInitialRig {
    GigralyphInitialModel core{};
    std::array<GigralyphInitialModel,4> groups{};
    GigralyphInitialModel gigra{};
    std::uint32_t paletteEA{};
    std::uint8_t npcSlot{},largeMeterEntry{},smallMeterEntry{};
};
// 0605A9D0..0605AD84 constructs four model records at native +F0,
// stride 50; +230 is the core. Initial form byte +3BE=1 chooses the
// hotpoint and position rows, while the constructor takes model/pose row 0.
// Subsequent form swaps are a separate callback and must not use this loader.
template<class Read8,class Read16,class Read32>
bool readGigralyphInitialRig(GigralyphInitialRig& out,Read8 byte,Read16 word,Read32 lng) {
    GigralyphInitialRig d{};
    if(lng(0x06054170)!=0x060AEF24 || lng(0x06054194)!=0x060584BC ||
       lng(0x06054190)!=0x0605A948 || lng(0x06054178)!=0x25F00240 ||
       lng(0x0605417C)!=0x060AEF04 || word(0x060540A2)!=0xe508 ||
       word(0x0605B02E)!=0xe718 || word(0x060586F6)!=0xe717 ||
       word(0x0605A986)!=0xe101 || word(0x0605A98C)!=0x0e14)return false;
    d.paletteEA=lng(0x0605417C);d.npcSlot=8;
    d.largeMeterEntry=24;d.smallMeterEntry=23;
    d.core.hierarchy=word(0x060AFEAC);d.core.pose=word(0x060AFEAE);d.core.bones=1;
    d.gigra.hierarchy=word(0x060AFC64);d.gigra.pose=static_cast<std::uint16_t>(lng(0x060AFCB4));
    d.gigra.hotpoints=lng(0x06058580);d.gigra.bones=1;
    const auto validEA=[](std::uint32_t ea){return ea>=0x06054000 && ea<=0x060ba610;};
    const auto count=[&](GigralyphInitialModel& model)->bool {
        if(!validEA(model.hotpoints))return false;
        unsigned n=0;
        for(unsigned i=0;i<model.bones;++i) {
            const auto ptr=lng(model.hotpoints+i*8);
            const auto c=lng(model.hotpoints+i*8+4);
            if(c>128-n || (c && (!validEA(ptr)||ptr+20*c>0x060ba610)))return false;
            n+=c;
        }
        model.targetCount=static_cast<std::uint8_t>(n);
        return true;
    };
    if(d.core.hierarchy!=4 || d.core.pose!=0x584 || d.gigra.hierarchy!=0xa8 ||
       d.gigra.pose!=0x628 || d.gigra.hotpoints!=0x060AF850 || !count(d.gigra) || d.gigra.targetCount!=4)return false;
    constexpr std::array<std::uint8_t,4> bones{1,2,2,6},points{1,6,6,6};
    for(unsigned i=0;i<d.groups.size();++i) {
        auto& m=d.groups[i];
        const auto h=lng(0x060AF8B8+4*i),p=lng(0x060AFA44+4*i),
            t=lng(0x060AFC54+4*i),v=lng(0x060AFBAC+4*i);
        if(!validEA(h)||!validEA(p)||!validEA(t)||!validEA(v))return false;
        m.hierarchy=word(h);const auto pose=lng(p);
        if(pose>0xffffu)return false;
        m.pose=static_cast<std::uint16_t>(pose);m.hotpoints=lng(t+4);m.bones=bones[i];
        for(unsigned axis=0;axis<3;++axis)m.localPositionBits[axis]=lng(v+12+4*axis);
        if(m.hierarchy!=8+20*i || m.pose!=0x588+20*i || !count(m) || m.targetCount!=points[i])return false;
    }
    // Controller starts with zero phase/command fields and form F9=0.
    // Do not create either meter here; their authored factories own that.
    if(byte(0x060AEF04)!=0x80)return false;
    out=d;return true;
}
}
