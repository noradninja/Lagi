#pragma once
#include "lagi/garil_pgoraias_data.h"
#include <array>
#include <cstdint>

namespace lagi {
struct PgoraiasAttackRow {
    std::uint32_t initCallback{};
    std::array<std::uint32_t,4> attack{};
    std::array<std::uint8_t,4> changeAfter{},nextRow{};
    std::uint8_t quadrantStatus{};
    std::uint16_t turnInterval{};
};
template<class Read8,class Read16,class Read32>
PgoraiasAttackRow readPgoraiasAttackRow(std::uint32_t table,unsigned index,
    Read8 byte,Read16 word,Read32 longword) {
    const auto ea=table+index*36;
    PgoraiasAttackRow row{};row.initCallback=longword(ea);
    for(unsigned i=0;i<4;++i){
        row.attack[i]=longword(ea+4+i*4);
        row.changeAfter[i]=byte(ea+20+i);row.nextRow[i]=byte(ea+24+i);
    }
    row.quadrantStatus=byte(ea+30);row.turnInterval=word(ea+32);
    return row;
}
struct PgoraiasAttackSelectionState {
    std::uint8_t row{},previousRow{};
    std::array<std::uint8_t,4> counts{};
};
struct PgoraiasAttackSelection {
    std::uint32_t descriptor{};
    std::uint16_t nextInterval{};
    bool rowChanged{};
};
// 0607EF4A..0607F06E. The attack pointer is obtained from the OLD row.
// Row change and counter reset happen before the chosen attack is dispatched.
// attackType is the chosen descriptor's byte +8; value 1 is not dispatched.
template<class Read8>
PgoraiasAttackSelection selectPgoraiasAttack(PgoraiasAttackSelectionState& state,
    const std::array<PgoraiasAttackRow,2>& rows,unsigned orientation,unsigned dragonQuadrant,Read8 byte) {
    PgoraiasAttackSelection result{};
    if(state.row>=rows.size()||orientation>=4||dragonQuadrant>=4)return result;
    const auto relative=(dragonQuadrant+6-orientation)&3u;
    const auto& row=rows[state.row];
    const auto selected=row.attack[relative];
    if(!selected)return result;
    if(row.changeAfter[relative]&&++state.counts[relative]>=row.changeAfter[relative]) {
        const auto next=row.nextRow[relative]==0xff?state.row:row.nextRow[relative];
        if(next>=rows.size())return result;
        state.previousRow=state.row;state.row=next;state.counts={};
        result.rowChanged=true;result.nextInterval=rows[next].turnInterval;
    }
    if(byte(selected+8)!=1)result.descriptor=selected;
    return result;
}
} // namespace lagi
