#pragma once
#include "lagi/native_shop_navigation.h"
#include <array>
#include <type_traits>

namespace lagi::shop {
// A shop owns its decoded catalogs and prices, never the player's save data.
// Only the synchronous confirmation callback mutates the live game state.
struct Session {
    Catalog buy, sell;
    Navigation navigation;
    std::array<Price,0x42> prices{};
    bool ready=false;

    template<class Overlay16,class Overlay32,class OverlayValid,
             class Common16,class Common32,class CommonValid>
    bool load(std::uint32_t descriptor,unsigned mode,Overlay16 o16,Overlay32 o32,OverlayValid ov,
              Common16 c16,Common32 c32,CommonValid cv) {
        if(mode>1)return false;
        Session next;
        if(!read_buy_catalog(descriptor,o16,o32,ov,next.buy) ||
           !read_sell_catalog(c16,c32,cv,next.sell))return false;
        for(const auto* catalog:{&next.buy,&next.sell}){
            for(auto id:catalog->items)
                if(!read_price(id,Category::Item,c16,cv,next.prices[id]))return false;
            for(auto id:catalog->gunParts)
                if(!read_price(id,Category::GunPart,c16,cv,next.prices[id]))return false;
        }
        next.navigation.direction=mode?Direction::Sell:Direction::Buy;
        next.ready=true;
        *this=std::move(next);
        return true;
    }

    // In Azel, getItemCount/setItemCount take eItems and mA_weaponType
    // is that same enum. Reuse the actual API without indexing save bytes.
    template<class GameState>
    static Balance read_balance(GameState& game,ItemId id) {
        using Item=std::decay_t<decltype(game.gameStats.mA_weaponType)>;
        return {game.getItemCount(static_cast<Item>(id)),game.gameStats.m38_dyne};
    }
    template<class GameState>
    bool commit(GameState& game,ItemId id,Category category,Direction direction,unsigned quantity) const {
        if(!ready || id>=prices.size() || !valid_id(id,category))return false;
        const auto trade=quote(direction==Direction::Buy?buy:sell,category,direction,
                               id,prices[id],quantity,read_balance(game,id));
        if(trade.status!=TradeStatus::Accepted)return false;
        using Item=std::decay_t<decltype(game.gameStats.mA_weaponType)>;
        game.setItemCount(static_cast<Item>(id),static_cast<std::int8_t>(trade.after.count));
        game.gameStats.m38_dyne=trade.after.dyne;
        return true;
    }
    template<class GameState>
    int update(GameState& game,Input input) {
        if(!ready)return -1;
        return step(navigation,input,buy,sell,
            [&](ItemId id){return read_balance(game,id);},
            [&](ItemId id){return prices[id];},
            [&](ItemId id,Category cat,Direction dir,unsigned q){return commit(game,id,cat,dir,q);});
    }
    template<class GameState>
    void retire(GameState& game) {
        if(!ready)return;
        using Item=std::decay_t<decltype(game.gameStats.mA_weaponType)>;
        const auto weapon=static_cast<ItemId>(game.gameStats.mA_weaponType);
        if(valid_id(weapon,Category::GunPart))
            game.gameStats.mA_weaponType=static_cast<Item>(weapon_after_close(weapon,read_balance(game,weapon).count));
        ready=false;
    }
};
} // namespace lagi::shop
