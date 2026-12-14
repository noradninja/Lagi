#pragma once
#include "lagi/native_shop_art.h"
#include "lagi/native_shop_navigation.h"

namespace lagi::shop {
struct Indicator {
    std::uint16_t source,size,flip;
    std::int16_t x,y;
    bool operator==(const Indicator&)const=default;
};
using Indicators=std::array<Indicator,5>;
inline bool read_indicators(const OverlayView& view,std::uint32_t entry,Indicators& out){
    constexpr unsigned back[]={0x165a,0x164c,0x1630,0x1626,0x15fa};
    if(entry<back[0])return false;
    Indicators next{};
    for(unsigned i=0;i<next.size();++i){
        std::uint32_t a;
        if(!view.literal(entry-back[i],a)||!view.contains(a,10))return false;
        next[i]={view.u16(a),view.u16(a+2),view.u16(a+4),
                 static_cast<std::int16_t>(view.u16(a+6)),static_cast<std::int16_t>(view.u16(a+8))};
        if(next[i].flip&~0x30u)return false;
    }
    out=next;return true;
}
// Native 0607660C: page arrows use fixed resident menu addresses; the
// direction buttons and their selector use the town's first file bundle.
template<class Emit>
void emit_indicators(const Indicators& art,const Navigation& n,std::uint16_t bundleBase,bool pal,Emit emit){
    if(n.stage==Stage::Entry||n.stage==Stage::Retired)return;
    auto draw=[&](unsigned i,int x,int y,unsigned palette,bool relative){
        const auto& s=art[i];
        const unsigned source=s.source+(relative?bundleBase:0);
        if(source>0xffffu)return;
        emit(static_cast<std::uint16_t>(0x1000|s.flip),std::uint16_t(0x80),
            static_cast<std::uint16_t>(0x4000+palette),static_cast<std::uint16_t>(source),s.size,
            static_cast<std::int16_t>(x+s.x-176),static_cast<std::int16_t>(y+s.y-(pal?96:112)));
    };
    if(n.stage==Stage::List||n.stage==Stage::Quantity||n.stage==Stage::Closing){
        if(n.page>0)draw(0,72,80,0x680,false);
        if(n.page+1<n.page_count())draw(1,320,80,0x680,false);
    }
    const bool sell=n.direction==Direction::Sell;
    draw(2,26,168,sell?0x670:0x660,true);
    draw(3,66,168,sell?0x660:0x670,true);
    if(n.stage==Stage::Direction)draw(4,26,168,0x640,true);
}
} // namespace lagi::shop
