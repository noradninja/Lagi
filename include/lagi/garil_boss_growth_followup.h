#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

namespace lagi {
// BTL_A3 06070E9C: three large-font strings, then five icon/name rows.
// Decode everything before touching the text layer; no inventory writes.
struct GrowthFollowupData {
    struct Text { unsigned x{},y{},palette{};std::string value; };
    struct Item { unsigned id{},x{},y{},icon{},palette{};std::string name; };
    std::array<Text,3> text;
    std::array<Item,5> items;
};
struct GrowthFollowupReader {
    const std::uint8_t* bytes{};std::size_t size{};std::uint32_t base{};
    bool span(std::uint32_t address,std::size_t count)const {
        return bytes && address>=base && address-base<=size && count<=size-(address-base);
    }
    unsigned word(std::uint32_t address)const {const auto* p=bytes+(address-base);return unsigned(p[0])*256+p[1];}
    std::uint32_t longword(std::uint32_t address)const {return (std::uint32_t(word(address))<<16)|word(address+2);}
    bool string(std::uint32_t address,unsigned limit,std::string& out)const {
        if(!span(address,1))return false;
        const auto offset=address-base;
        for(unsigned i=0;i<=limit && i<size-offset;++i){
            const auto c=bytes[offset+i];
            if(!c)return !out.empty();
            if(i==limit || c<0x20 || c>0x7e)return false;
            out.push_back(static_cast<char>(c));
        }
        return false;
    }
};
inline bool decodeGrowthFollowup(const GrowthFollowupReader& battle,const GrowthFollowupReader& common,GrowthFollowupData& out){
    GrowthFollowupData decoded;
    for(unsigned i=0;i<decoded.text.size();++i){
        const auto record=0x060aba80u+16*i;
        if(!battle.span(record,16))return false;
        auto& t=decoded.text[i];t.x=battle.longword(record);t.y=battle.longword(record+4);
        t.palette=battle.longword(record+8)&15;
        if(t.x>=44 || t.y>26 || !battle.string(battle.longword(record+12),44-t.x,t.value))return false;
    }
    for(unsigned i=0;i<decoded.items.size();++i){
        const auto record=0x060abb30u+16*i, idAddress=0x060a96ccu+2*i;
        if(!battle.span(record,16)||!battle.span(idAddress,2))return false;
        auto& item=decoded.items[i];item.id=battle.word(idAddress);
        if(item.id<0x91 || item.id>=0xb4)return false;
        item.x=battle.longword(record);item.y=battle.longword(record+4);
        const auto font=battle.longword(record+8),object=0x0020c3f4u+12*item.id;
        if(item.x>26 || item.y>26 || font>=10 || !common.span(object,12) || !common.span(0x00210e70u+4*font,4))return false;
        item.palette=common.longword(0x00210e70u+4*font);
        const unsigned type=common.bytes[object+1-common.base];
        if(item.palette>15 || type>=10 || !common.span(0x00216e58u+4*type,4))return false;
        item.icon=common.longword(0x00216e58u+4*type);
        if(item.icon>=10 || !common.string(common.longword(object+4),16,item.name))return false;
    }
    out=std::move(decoded);return true;
}
// Original order: icon at x,y, name at x+2,y, two-row large font.
template<class Print,class Icon>
void drawGrowthFollowup(const GrowthFollowupData& data,Print print,Icon icon){
    for(const auto& t:data.text)print(t.x,t.y,t.palette,t.value.c_str());
    for(const auto& i:data.items){icon(i.x,i.y,i.icon);print(i.x+2,i.y,i.palette,i.name.c_str());}
}
}
