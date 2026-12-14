#include "lagi/native_shop_draw.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace lagi::shop;
int main(){
    Catalog buy{{5,6,7,8,9,10},{59}},sell{{5,7},{59}};
    Navigation n;n.stage=Stage::Category;
    auto balance=[](ItemId id){return Balance{id==5?3:99,500};};
    auto price=[](ItemId id){return Price{static_cast<std::uint16_t>(id==5?151:1000)};};
    auto name=[](ItemId id){return std::to_string(id);};
    auto desc=[](ItemId id){return "Description "+std::to_string(id);};
    n.refresh(buy,sell,balance);
    auto draw=[&]{return make_draw_plan(n,buy,sell,500,balance,price,name,desc);};
    auto cell=[](const DrawPlan& p,unsigned x,unsigned y)->const TextCell&{
        for(const auto& t:p.text)if(t.x==x&&t.y==y)return t;
        assert(false);return p.text.front();
    };
    auto p=draw();assert(p.categoryCursor==0&&p.categoryHighlight==0&&p.rowCursor==-1&&p.detail=="Buy Item");
    assert(p.icons.size()==5&&p.icons[4].x==11&&p.icons[4].y==16);
    assert(cell(p,13,4).palette==12&&cell(p,13,7).palette==14);
    assert(cell(p,34,4).text=="   151"&&cell(p,28,21).text=="     500");
    n.stage=Stage::List;p=draw();assert(p.rowCursor==0&&p.categoryCursor==-1&&p.nextPage&&p.itemDetail);
    assert(p.detail=="Description 5"&&cell(p,23,21).text==" 3");
    n.stage=Stage::Quantity;n.quantity=3;p=draw();assert(cell(p,30,4).text=="*"&&cell(p,31,4).text=="3");
    assert(cell(p,34,4).text=="   453"&&cell(p,34,4).palette==13&&p.rowCursor==0&&p.nextPage);
    n.stage=Stage::List;n.page=1;p=draw();assert(p.icons.size()==1&&p.previousPage&&!p.nextPage&&p.detail=="Description 10");
    n.direction=Direction::Sell;n.page=0;n.refresh(buy,sell,balance);p=draw();assert(cell(p,34,4).text=="    75");
    n.stage=Stage::Quantity;n.quantity=3;p=draw();assert(cell(p,34,4).text=="   225");
    n.stage=Stage::Direction;p=draw();assert(p.detail=="Switch Sell/Buy"&&p.rowCursor==-1);
    n.stage=Stage::Closing;p=draw();assert(p.text.empty()&&p.icons.empty()&&p.detail.empty());
    std::array<std::uint16_t,1024> map{};map.fill(0xabcd);unsigned writes=0;
    auto read=[&](unsigned a){return map.at((a-0x6e000)/2);};
    auto write=[&](unsigned a,std::uint16_t v){map.at((a-0x6e000)/2)=v;++writes;};
    apply_category_palette(3,read,write);assert(writes==16);
    for(int i=0;i<4;++i){const unsigned base=0x6e000+64*(2+2*i)+4;
        for(auto off:{0u,2u,64u,66u})assert(read(base+off)==(i==3?0x6bcd:0x3bcd));}
    assert(map[0]==0xabcd);apply_category_palette(3,read,write);assert(writes==16);
    apply_category_palette(-1,read,write);assert(writes==20);
    puts("PASS shop native cell layout, price palettes, quantities, stock, wallet, details and cursor indices");
}
