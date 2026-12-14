#include "lagi/native_shop_session.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace lagi::shop;
struct Memory {
    std::uint32_t base;
    std::vector<std::uint8_t> bytes;
    bool valid(std::uint32_t a,unsigned n)const{return a>=base&&a-base<=bytes.size()&&n<=bytes.size()-(a-base);}
    std::uint16_t r16(std::uint32_t a)const{assert(valid(a,2));return bytes[a-base]*256u+bytes[a-base+1];}
    std::uint32_t r32(std::uint32_t a)const{return std::uint32_t(r16(a))<<16|r16(a+2);}
};
static Memory load(const char* path,std::uint32_t base){std::ifstream f(path,std::ios::binary);assert(f);return {base,{std::istreambuf_iterator<char>(f),{}}};}
enum class Item:int {None=0,Gun=59};
struct Game {
    std::array<std::int8_t,0x4d> counts{};
    struct {Item mA_weaponType=Item::Gun; std::uint32_t m38_dyne=6000;}gameStats;
    unsigned writes=0;
    std::int8_t getItemCount(Item id){return counts.at(static_cast<int>(id));}
    void setItemCount(Item id,std::int8_t count){counts.at(static_cast<int>(id))=count;++writes;}
};
int main(int argc,char** argv){
    assert(argc==3);auto cara=load(argv[1],0x6054000),common=load(argv[2],0x200000);
    auto o16=[&](auto a){return cara.r16(a);};auto o32=[&](auto a){return cara.r32(a);};auto ov=[&](auto a,auto n){return cara.valid(a,n);};
    auto c16=[&](auto a){return common.r16(a);};auto c32=[&](auto a){return common.r32(a);};auto cv=[&](auto a,auto n){return common.valid(a,n);};
    Session s;Game g;
    assert(!s.commit(g,5,Category::Item,Direction::Buy,1)&&!s.ready&&g.writes==0);
    assert(s.load(0x6083978,0,o16,o32,ov,c16,c32,cv)&&s.ready&&s.buy.items.size()==4);
    assert(!s.load(0x6083979,0,o16,o32,ov,c16,c32,cv)&&s.ready&&s.buy.items.size()==4);
    assert(!s.load(0x6083978,2,o16,o32,ov,c16,c32,cv)&&s.ready);
    auto tick=[&](unsigned p=0,unsigned r=0){return s.update(g,{p,r});};
    tick();tick(confirmMask);tick(confirmMask);tick(0,upMask);
    assert(s.navigation.selected()==5&&s.navigation.quantity==2&&g.writes==0);
    assert(tick(confirmMask)==41&&g.counts[5]==2&&g.gameStats.m38_dyne==5700&&g.writes==1);
    assert(s.commit(g,59,Category::GunPart,Direction::Buy,1)&&g.counts[59]==1&&g.gameStats.m38_dyne==2700);
    assert(!s.commit(g,59,Category::GunPart,Direction::Buy,1)&&g.writes==2);
    assert(!s.commit(g,0xffff,Category::GunPart,Direction::Buy,1)&&g.writes==2);
    assert(s.commit(g,59,Category::GunPart,Direction::Sell,1)&&g.counts[59]==0&&g.gameStats.m38_dyne==4200);
    assert(g.gameStats.mA_weaponType==Item::Gun);s.retire(g);assert(g.gameStats.mA_weaponType==Item::None&&!s.ready);
    assert(!s.commit(g,5,Category::Item,Direction::Sell,1)&&g.writes==3);
    assert(s.load(0x6083978,1,o16,o32,ov,c16,c32,cv));tick();tick(confirmMask);
    assert(s.navigation.rows==std::vector<ItemId>{5});tick(confirmMask);tick(0,upMask);assert(tick(confirmMask)==41);
    assert(g.counts[5]==0&&g.gameStats.m38_dyne==4350&&g.writes==4);
    s.retire(g);s.retire(g);assert(g.writes==4);
    puts("PASS real native catalogs/prices, session input, typed inventory and Dyne commit, close equipment rule");
}
