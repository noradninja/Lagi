#include "lagi/native_shop_navigation.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace lagi::shop;
int main(){
    Catalog buy{{5,6,7,8,9,10,11},{59}},sell{{5,6,7,8,9,10,11},{59,58}};
    Navigation n;
    std::array<int,66> counts{};
    unsigned dyne=1000, writes=0;
    auto balance=[&](ItemId id){return Balance{counts.at(id),dyne};};
    auto price=[](ItemId id){return Price{static_cast<std::uint16_t>(id>=58?3000:100)};};
    auto commit=[&](ItemId id,Category cat,Direction dir,unsigned q){
        auto t=quote(dir==Direction::Buy?buy:sell,cat,dir,id,price(id),q,balance(id));
        if(t.status!=TradeStatus::Accepted)return false;
        counts.at(id)=t.after.count;dyne=t.after.dyne;++writes;return true;
    };
    auto tick=[&](unsigned p=0,unsigned r=0){return step(n,{p,r},buy,sell,balance,price,commit);};
    assert(tick()==-1&&n.stage==Stage::Category&&n.page_count()==2);
    assert(tick(downMask)==10&&n.category==Category::GunPart);
    assert(tick(confirmMask)==0&&n.selected()==59);
    assert(tick(confirmMask)==5&&n.stage==Stage::List&&writes==0);
    assert(tick(cancelMask)==1&&n.stage==Stage::Category);
    assert(tick(upMask)==10&&n.category==Category::Item);
    assert(tick(rightMask)==0&&n.stage==Stage::List&&n.selected()==5);
    assert(tick(upMask|downMask)==2&&n.selected()==9);
    assert(tick(downMask)==2&&n.selected()==5);
    assert(tick(rightMask)==6&&n.selected()==10&&n.page_size()==2);
    assert(tick(upMask)==2&&n.selected()==11);
    assert(tick(rightMask)==5&&n.selected()==11);
    assert(tick(leftMask)==6&&n.selected()==5);
    assert(tick(confirmMask)==0&&n.stage==Stage::Quantity);
    assert(tick(0,upMask)==40&&n.quantity==2);
    for(int i=0;i<8;++i)tick(0,upMask);
    assert(n.quantity==9&&writes==0);
    assert(tick(0,downMask)==40&&n.quantity==8);
    assert(tick(cancelMask)==1&&n.stage==Stage::List&&writes==0);
    assert(tick(confirmMask)==0);tick(0,upMask);
    dyne=100;assert(tick(confirmMask)==5&&writes==0&&n.stage==Stage::Quantity);
    dyne=1000;assert(tick(confirmMask)==41&&dyne==800&&counts[5]==2&&writes==1);
    assert(tick(leftMask)==1&&n.stage==Stage::Category);
    assert(tick(upMask)==10&&n.stage==Stage::Direction);
    assert(tick(rightMask)==10&&n.direction==Direction::Sell);
    assert(tick(downMask)==10&&n.stage==Stage::Category);
    assert(tick(confirmMask)==0&&n.rows.size()==1&&n.selected()==5);
    assert(tick(confirmMask)==0);assert(tick(0,upMask)==40);
    assert(tick(0,upMask)==-1&&n.quantity==2);
    assert(tick(confirmMask)==41&&counts[5]==0&&dyne==900&&writes==2);
    assert(n.stage==Stage::Direction&&n.rows.empty()&&!n.selected());
    assert(tick(cancelMask)==1&&n.stage==Stage::Closing);
    tick(confirmMask);tick();assert(n.stage==Stage::Closing);tick();assert(n.stage==Stage::Retired);
    tick(confirmMask);assert(writes==2);
    puts("PASS native shop navigation, page boundaries, repeat quantity, live revalidation and closing");
}
