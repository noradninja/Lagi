#pragma once
#include "lagi/e021_scene_preflight.h"
namespace lagi {
struct E021TimedEffect {unsigned remainingHalf{};std::uint32_t descriptor{},factory{};};
// Original 060581DC/06058154: pointer-to-table and 12-byte rows. Validate
// only the scheduling records and fixed descriptor spans, not the models.
inline bool decodeE021TimedEffects(const E021Bytes& prg,std::uint32_t address,std::vector<E021TimedEffect>& out){
    if(address!=0x06060d3c||!prg.span(address,4))return false;
    const auto table=prg.longword(address);
    if(table!=0x06060370||!prg.span(table,209*12))return false;
    std::vector<E021TimedEffect> records;
    unsigned previous=3450;
    for(unsigned i=0;i<=208;++i){
        const auto a=table+i*12,t=prg.longword(a),arg=prg.longword(a+4),fn=prg.longword(a+8);
        if(i==208){if(t||arg||fn)return false;out=std::move(records);return true;}
        if(!t||t>previous)return false;
        const unsigned size=fn==0x060582b2?24:fn==0x060583fa?36:0;
        if(!size||!prg.span(arg,size)||prg.word(arg)!=2)return false;
        records.push_back({t,arg,fn});previous=t;
    }
    return false;
}
struct E021TimedEffectCursor {
    std::size_t index{};bool finished{};
    // Retire on the next update after the final positive row; playback done
    // also retires immediately. Never dispatch the null terminator. On a
    // rejected child creation, leave that row pending and report failure.
    template<class Dispatch>bool update(const std::vector<E021TimedEffect>& rows,bool done,int remainingHalf,Dispatch dispatch){
        if(finished)return true;
        if(done||index==rows.size()){finished=true;return true;}
        if(index>rows.size()||remainingHalf<0||remainingHalf>3450)return false;
        while(index<rows.size()&&unsigned(remainingHalf)<=rows[index].remainingHalf){
            if(!dispatch(rows[index]))return false;
            ++index;
        }
        return true;
    }
};
}
