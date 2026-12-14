#include "lagi/native_shop_catalog.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace lagi::shop;
struct Memory {
    std::uint32_t base;
    std::vector<std::uint8_t> bytes;
    bool valid(std::uint32_t a, unsigned n) const {
        return a >= base && a - base <= bytes.size() && n <= bytes.size() - (a - base);
    }
    std::uint16_t r16(std::uint32_t a) const {
        assert(valid(a, 2)); return std::uint16_t(bytes[a-base] * 256u + bytes[a-base+1]);
    }
    std::uint32_t r32(std::uint32_t a) const { return std::uint32_t(r16(a)) << 16 | r16(a+2); }
    void w16(std::uint32_t a, unsigned v) {
        assert(valid(a, 2)); bytes[a-base]=v>>8; bytes[a-base+1]=v;
    }
    void w32(std::uint32_t a, unsigned v) { w16(a,v>>16); w16(a+2,v); }
};
static Memory load(const char* path, std::uint32_t base) {
    std::ifstream f(path,std::ios::binary); assert(f);
    return {base, {std::istreambuf_iterator<char>(f), {}}};
}
int main(int argc,char** argv) {
    assert(argc==3);
    auto cara=load(argv[1],0x6054000), common=load(argv[2],0x200000);
    auto r16=[&](auto a){return cara.r16(a);}; auto r32=[&](auto a){return cara.r32(a);};
    auto valid=[&](auto a,auto n){return cara.valid(a,n);};
    auto cr16=[&](auto a){return common.r16(a);}; auto cr32=[&](auto a){return common.r32(a);};
    auto cv=[&](auto a,auto n){return common.valid(a,n);};
    Catalog stock;
    const std::uint32_t descriptors[]={0x6083978,0x60839a4,0x60839d8,0x6083a10};
    const unsigned itemCounts[]={4,12,15,16}, gunCounts[]={1,4,5,5};
    for(unsigned i=0;i<4;++i){
        assert(read_buy_catalog(descriptors[i],r16,r32,valid,stock));
        assert(stock.items.size()==itemCounts[i] && stock.gunParts.size()==gunCounts[i]);
        assert(stock.items.front()==5 && stock.items.back()==4 && stock.gunParts.front()==59);
        for(auto id:stock.items){Price p;assert(read_price(id,Category::Item,cr16,cv,p) && p.buy>0);}
        for(auto id:stock.gunParts){Price p;assert(read_price(id,Category::GunPart,cr16,cv,p) && p.buy>0);}
    }
    Catalog sale;
    assert(read_sell_catalog(cr16,cr32,cv,sale));
    assert(sale.items.size()==56 && sale.gunParts.size()==8 && sale.items.front()==5);
    assert(sale.gunParts==(std::vector<ItemId>{59,58,60,62,61,64,65,63}));
    Price p;assert(read_price(5,Category::Item,cr16,cv,p) && p.buy==150 && p.sell()==75);
    assert(read_price(59,Category::GunPart,cr16,cv,p) && p.buy==3000 && p.sell()==1500);
    common.w16(0x20c3f6+12*5,65535);
    assert(read_price(5,Category::Item,cr16,cv,p) && p.buy==65535 && p.sell()==32767);
    assert(!read_price(59,Category::Item,cr16,cv,p) && p.buy==65535);
    // Rejection is transactional: neither list of the previous result is lost.
    auto old=stock;
    const auto descriptor=descriptors[3], guns=cara.r32(descriptor+4);
    cara.w32(descriptor+4,0xffffffffu);
    assert(!read_buy_catalog(descriptor,r16,r32,valid,stock));
    assert(stock.items==old.items && stock.gunParts==old.gunParts);
    cara.w32(descriptor+4,guns);cara.w16(guns,0x39);
    assert(!read_buy_catalog(descriptor,r16,r32,valid,stock));
    assert(!read_buy_catalog(descriptor+1,r16,r32,valid,stock));
    assert(!read_buy_catalog(0xfffffffcu,r16,r32,valid,stock));
    Memory bad{0x1000,std::vector<std::uint8_t>(120,0)};
    for(unsigned i=0;i<60;++i)bad.w16(0x1000+2*i,5);
    auto br=[&](auto a){return bad.r16(a);};auto bv=[&](auto a,auto n){return bad.valid(a,n);};
    std::vector<ItemId> ids{42};
    assert(!read_list(0x1000,Category::Item,br,bv,ids) && ids==std::vector<ItemId>{42});
    bad.w16(0x1000,0xffff);assert(read_list(0x1000,Category::Item,br,bv,ids) && ids.empty());
    puts("PASS original shop catalogs, COMMON prices, half-price and malformed data rejection");
}
