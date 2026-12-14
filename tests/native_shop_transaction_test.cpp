#include "lagi/native_shop_transaction.h"
#include <cassert>
#include <cstdio>
using namespace lagi::shop;
int main() {
    Catalog stock{{5,6},{59}}, sale{{5,7},{59,58}};
    auto buy=[&](unsigned n, Balance b){return quote(stock,Category::Item,Direction::Buy,5,{150},n,b);};
    auto sell=[&](unsigned n, Balance b){return quote(sale,Category::Item,Direction::Sell,5,{151},n,b);};
    auto a=buy(3,{96,450});assert(a.status==TradeStatus::Accepted && a.after.count==99 && a.after.dyne==0 && a.amount==450);
    a=buy(3,{97,450});assert(a.status==TradeStatus::InventoryFull && a.after.count==97 && a.after.dyne==450);
    a=buy(3,{96,449});assert(a.status==TradeStatus::InsufficientDyne && a.after.count==96 && a.after.dyne==449);
    a=buy(9,{0,1350});assert(a.status==TradeStatus::Accepted && a.after.count==9);
    assert(buy(0,{0,1000}).status==TradeStatus::InvalidQuantity);
    assert(buy(10,{0,2000}).status==TradeStatus::InvalidQuantity);
    assert(buy(1,{-1,2000}).status==TradeStatus::InvalidBalance);
    assert(buy(1,{100,2000}).status==TradeStatus::InvalidBalance);
    assert(buy(1,{0,maxDyne+1}).status==TradeStatus::InvalidBalance);
    a=sell(3,{3,0});assert(a.status==TradeStatus::Accepted && a.after.count==0 && a.after.dyne==225 && a.amount==225);
    a=sell(3,{2,100});assert(a.status==TradeStatus::InsufficientStock && a.after.count==2 && a.after.dyne==100);
    a=sell(3,{3,maxDyne-10});assert(a.status==TradeStatus::Accepted && a.after.count==0 && a.after.dyne==maxDyne && a.amount==10);
    a=sell(1,{1,maxDyne});assert(a.status==TradeStatus::Accepted && a.after.count==0 && a.amount==0);
    a=quote(stock,Category::GunPart,Direction::Buy,59,{3000},2,{1,6000});
    assert(a.status==TradeStatus::Accepted && a.after.count==3 && a.after.dyne==0);
    a=quote(sale,Category::GunPart,Direction::Sell,58,{5000},1,{1,0});
    assert(a.status==TradeStatus::Accepted && a.after.count==0 && a.after.dyne==2500);
    assert(weapon_after_close(58,a.after.count)==0 && weapon_after_close(58,1)==58);
    assert(quote(stock,Category::GunPart,Direction::Buy,58,{5000},1,{0,6000}).status==TradeStatus::NotListed);
    assert(quote(stock,Category::Item,Direction::Buy,59,{3000},1,{0,6000}).status==TradeStatus::NotListed);
    assert(quote(sale,Category::Item,Direction::Sell,0x55,{100},1,{1,0}).status==TradeStatus::NotListed);
    puts("PASS native shop quote arithmetic, count/quantity/wallet limits, rejection and close equipment repair");
}
