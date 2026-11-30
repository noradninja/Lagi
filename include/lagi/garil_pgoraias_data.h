#pragma once
#include <array>
#include <cstdint>

namespace lagi {
// Typed view of BTL_A5 060ADEFC and its linked data, not a host task layout.
struct PgoraiasFormationData {
    std::uint8_t count{};
    std::uint8_t npcSlot{}, enemyId{}, formationName{}, nameMode{}, nameDuration{};
    std::uint16_t hierarchy{}, pose{};
    std::uint32_t hotpoints{}, actorDescriptor{}, motionDescriptor{}, attackTable{};
    std::array<std::array<std::int32_t,3>,6> positions{};
};
constexpr std::int32_t pgoraiasSignedLong(std::uint32_t v) {
    return v<=0x7fffffffu?std::int32_t(v):std::int32_t(std::int64_t(v)-0x100000000LL);
}
// Only the single-group authored subbattle 15 descriptor is supported here.
// Reader supplies bounded, big-endian overlay reads; EAs are data addresses.
template<class Read8,class Read16,class Read32>
bool readPgoraiasFormation(PgoraiasFormationData& out,Read8 byte,Read16 word,Read32 longword) {
    constexpr std::uint32_t root=0x060ADEFC;
    PgoraiasFormationData data{};
    data.count=byte(root);
    if(data.count!=data.positions.size()||byte(root+1)!=data.count||byte(root+2)||byte(root+3))return false;
    const auto actor=longword(root+4);
    const auto motion=longword(root+16);
    if(actor!=0x060ADEC0||motion!=0x060ADD94||longword(root+8)||longword(root+12))return false;
    data.actorDescriptor=actor;data.motionDescriptor=motion;
    data.enemyId=byte(actor);data.npcSlot=byte(actor+1);
    data.hierarchy=word(actor+8);data.pose=word(actor+10);data.hotpoints=longword(actor+12);
    data.attackTable=longword(actor+28);
    data.formationName=byte(root+21);data.nameMode=byte(root+22);data.nameDuration=byte(root+23);
    const auto positions=longword(motion);
    if(positions!=0x060ADD4C)return false;
    for(unsigned i=0;i<data.positions.size();++i)
        for(unsigned axis=0;axis<3;++axis)data.positions[i][axis]=pgoraiasSignedLong(longword(positions+i*12+axis*4));
    out=data;return true;
}
} // namespace lagi
