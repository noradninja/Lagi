#pragma once
#include "lagi/native_shop_transaction.h"
#include <cstddef>

namespace lagi::shop {
// Native CARA06077284 dispatch: 0 entry, 1 category, 2 buy/sell,
// 3 merchandise, 4 quantity, 5 close. No renderer or saved state here.
enum class Stage { Entry, Category, Direction, List, Quantity, Closing, Retired };
struct Input {
    unsigned pressed = 0; // native input +8, edge-triggered
    unsigned repeated = 0; // native input +C, quantity repeat
};
constexpr unsigned cancelMask=1, confirmMask=6, upMask=0x10, downMask=0x20,
                   leftMask=0x40, rightMask=0x80;
constexpr unsigned rowsPerPage=5;
struct Navigation {
    Stage stage=Stage::Entry;
    Direction direction=Direction::Buy;
    Category category=Category::Item;
    std::size_t page=0, row=0;
    unsigned quantity=1;
    int closeTicks=0;
    std::vector<ItemId> rows;
    ItemId selected() const {
        return row<page_size() ? rows[page*rowsPerPage+row] : ItemId(0);
    }
    std::size_t page_count() const { return (rows.size()+rowsPerPage-1)/rowsPerPage; }
    std::size_t page_size() const {
        return page<page_count() ? std::min<std::size_t>(rowsPerPage,rows.size()-page*rowsPerPage) : 0;
    }
    template<class ReadBalance>
    void refresh(const Catalog& buy,const Catalog& sell,ReadBalance balance) {
        const auto& catalog=direction==Direction::Buy ? buy : sell;
        const auto& ids=category==Category::Item ? catalog.items : catalog.gunParts;
        rows.clear();
        for(auto id:ids)
            if(direction==Direction::Buy || balance(id).count>0) rows.push_back(id);
        page=page_count()?std::min(page,page_count()-1):0;
        row=page_size()?std::min(row,page_size()-1):0;
    }
};
// Sound numbers come from the native state dispatch. -1 means no sound.
// Commit is a synchronous host boundary: revalidate live balance before write.
template<class ReadBalance,class ReadPrice,class Commit>
int step(Navigation& n,Input input,const Catalog& buy,const Catalog& sell,
         ReadBalance balance,ReadPrice price,Commit commit) {
    const auto p=input.pressed;
    auto refresh=[&]{n.refresh(buy,sell,balance);};
    auto reset=[&]{n.page=n.row=0;refresh();};
    auto close=[&]{n.stage=Stage::Closing;n.closeTicks=2;return 1;};
    auto canTrade=[&](unsigned q){
        const auto id=n.selected();
        return id && quote(n.direction==Direction::Buy?buy:sell,n.category,n.direction,
                           id,price(id),q,balance(id)).status==TradeStatus::Accepted;
    };
    switch(n.stage){
    case Stage::Entry:n.stage=Stage::Category;reset();return -1;
    case Stage::Category:
        if(p&upMask){if(n.category==Category::GunPart)n.category=Category::Item;else n.stage=Stage::Direction;reset();return 10;}
        if(p&downMask){if(n.category==Category::Item)n.category=Category::GunPart;else n.stage=Stage::Direction;reset();return 10;}
        if(p&(confirmMask|rightMask)){
            reset();n.stage=n.rows.empty()?Stage::Direction:Stage::List;
            return n.rows.empty()?5:0;
        }
        if(p&cancelMask)return close();
        break;
    case Stage::Direction:
        if(p&upMask){n.category=Category::GunPart;n.stage=Stage::Category;reset();return 10;}
        if(p&downMask){n.category=Category::Item;n.stage=Stage::Category;reset();return 10;}
        if(p&leftMask){if(n.direction==Direction::Sell){n.direction=Direction::Buy;reset();return 10;}return -1;}
        if(p&rightMask){if(n.direction==Direction::Buy){n.direction=Direction::Sell;reset();return 10;}return -1;}
        if(p&cancelMask)return close();
        break;
    case Stage::List:
        if(!n.page_size()){n.stage=Stage::Direction;return -1;}
        if(p&upMask){n.row=n.row?n.row-1:n.page_size()-1;return 2;}
        if(p&downMask){n.row=(n.row+1)%n.page_size();return 2;}
        if(p&leftMask){
            if(n.page){--n.page;n.row=0;return 6;}
            n.stage=Stage::Category;n.row=0;return 1;
        }
        if(p&rightMask){if(n.page+1<n.page_count()){++n.page;n.row=0;return 6;}return 5;}
        if(p&confirmMask){if(!canTrade(1))return 5;n.quantity=1;n.stage=Stage::Quantity;return 0;}
        if(p&cancelMask){n.stage=Stage::Category;reset();return 1;}
        break;
    case Stage::Quantity:
        if(input.repeated&upMask){if(canTrade(n.quantity+1)){++n.quantity;return 40;}return -1;}
        if(input.repeated&downMask){if(n.quantity>1){--n.quantity;return 40;}return -1;}
        if(p&confirmMask){
            if(!canTrade(n.quantity) || !commit(n.selected(),n.category,n.direction,n.quantity))return 5;
            n.stage=Stage::List;n.quantity=1;refresh();
            if(n.rows.empty())n.stage=Stage::Direction;
            return 41;
        }
        if(p&cancelMask){n.stage=Stage::List;n.quantity=1;return 1;}
        break;
    case Stage::Closing:if(--n.closeTicks<0)n.stage=Stage::Retired;break;
    case Stage::Retired:break;
    }
    return -1;
}
} // namespace lagi::shop
