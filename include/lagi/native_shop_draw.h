#pragma once
#include "lagi/native_shop_navigation.h"
#include <string>

namespace lagi::shop {
// Native VDP2 text cells, not Vita screen coordinates. Palette indices are
// the authored CRAM palette numbers (12 normal, 13 quantity, 14 unavailable).
struct TextCell { unsigned x,y,palette; std::string text; bool operator==(const TextCell&) const = default; };
struct IconCell { unsigned x,y; ItemId id; bool operator==(const IconCell&) const = default; };
struct DrawPlan {
    std::vector<TextCell> text;
    std::vector<IconCell> icons;
    int categoryCursor=-1, rowCursor=-1, categoryHighlight=-1;
    bool previousPage=false,nextPage=false;
    // Select font before rebuilding the complete text layer.
    bool itemDetail=false;
    std::string detail;
    bool operator==(const DrawPlan&) const = default;
};
inline std::string padded(unsigned value,unsigned width) {
    auto s=std::to_string(value);
    if(s.size()<width)s.insert(0,width-s.size(),' ');
    return s;
}
// Build a transient snapshot, using live item names/counts and cached native
// unit prices. Does not issue any video commands or mutate inventory.
template<class ReadBalance,class ReadPrice,class Name,class Description>
DrawPlan make_draw_plan(const Navigation& n,const Catalog& buy,const Catalog& sell,
                        unsigned dyne,ReadBalance balance,ReadPrice price,
                        Name name,Description description) {
    DrawPlan plan;
    if(n.stage==Stage::Retired||n.stage==Stage::Closing||n.stage==Stage::Entry)return plan;
    auto text=[&](unsigned x,unsigned y,unsigned palette,std::string value){
        plan.text.push_back({x,y,palette,std::move(value)});
    };
    text(17,21,12,"STOCK");
    text(28,21,12,padded(dyne,8));
    if(n.stage==Stage::Category){
        plan.categoryCursor=n.category==Category::Item?0:3;
        if(!n.rows.empty())plan.categoryHighlight=plan.categoryCursor;
    }
    const bool list=n.stage==Stage::List||n.stage==Stage::Quantity;
    const auto& catalog=n.direction==Direction::Buy?buy:sell;
    for(std::size_t i=0;i<n.page_size();++i){
        auto id=n.rows[n.page*rowsPerPage+i];
        if(!valid_id(id,n.category))continue;
        const auto b=balance(id);const auto p=price(id);
        const bool quantity=n.stage==Stage::Quantity&&n.row==i;
        const auto cost=n.direction==Direction::Buy?p.buy:p.sell();
        const unsigned palette=n.direction==Direction::Buy&&
            quote(catalog,n.category,n.direction,id,p,1,b).status!=TradeStatus::Accepted?14:quantity?13:12;
        const unsigned y=4+3*static_cast<unsigned>(i);
        plan.icons.push_back({11,y,id});
        text(13,y,palette,name(id));
        text(34,y,quantity?13:palette,padded(quantity?unsigned(cost)*n.quantity:cost,6));
        if(quantity){text(30,y,13,"*");text(31,y,13,std::to_string(n.quantity));}
    }
    if(list&&valid_id(n.selected(),n.category)){
        const auto id=n.selected();
        plan.rowCursor=static_cast<int>(n.row);
        const auto owned=balance(id).count;
        if(owned>=0&&owned<=static_cast<int>(maxInventory))text(23,21,12,padded(static_cast<unsigned>(owned),2));
        plan.itemDetail=true;plan.detail=description(id);
    }else if(n.stage==Stage::Direction)plan.detail="Switch Sell/Buy";
    else if(n.stage==Stage::Category){
        if(n.direction==Direction::Buy)plan.detail=n.category==Category::Item?"Buy Item":"Buy Gun Part";
        else plan.detail=n.category==Category::Item?"Sell Item":"Sell Gun Part";
    }
    plan.previousPage=list&&n.page>0;
    plan.nextPage=list&&n.page+1<n.page_count();
    return plan;
}
// CARA06076ECE changes only the upper nibble of four pattern-name
// words. The shop map has 32 halfwords per row. Leave every tile ID intact.
template<class Read16,class Write16>
void apply_category_palette(int selected,Read16 read,Write16 write) {
    for(int i=0;i<4;++i){
        const unsigned base=0x6e000u+64u*(2u+2u*i)+4u;
        const unsigned palette=i==selected?0x6000u:0x3000u;
        for(auto offset:{0u,2u,64u,66u}){
            const auto old=read(base+offset);
            const auto next=static_cast<std::uint16_t>((old&0xfffu)|palette);
            if(next!=old)write(base+offset,next);
        }
    }
}
} // namespace lagi::shop
