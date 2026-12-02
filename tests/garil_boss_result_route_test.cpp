#include "lagi/garil_boss_result_route.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
    auto word=[&](unsigned a){auto i=a-0x06054000;return unsigned(p.at(i))*256+p.at(i+1);};
    auto lng=[&](unsigned a){return word(a)*65536u+word(a+2);};
    assert(word(0x06061332)==0xe411 && word(0x0606133e)==0xe404 && word(0x0606134a)==0xe416);
    assert(word(0x06061350)==0xe502 && word(0x06061356)==0xe40e && word(0x06061362)==0xe41a);
    assert(lng(0x0606140c)==0x060642f8 && word(0x06061404)==0x90 && lng(0x06061410)==0x06060d7c);
    assert(word(0x06061386)==0xe507 && word(0x06061392)==0xe012 && word(0x06061406)==0x1c4);
    assert(lng(0x06061424)==0x060a96cc && word(0x06061408)==0xf3 && word(0x060613a6)==0xe44d);
    assert(lng(0x0606152c)==0x06060266 && lng(0x06061530)==0x0607a962);
    unsigned special=0;
    for(unsigned overlay=0;overlay<256;++overlay)for(unsigned sub=0;sub<256;++sub) {
        bool expected=(overlay==0x11&&sub==0)||(overlay==4&&sub==0)||(overlay==0x16&&sub==0)||(overlay==0xe&&sub==2)||(overlay==0x1a&&sub==0);
        assert(lagi::bossResultUsesGrowthTask(overlay,sub)==expected);special+=expected;
    }
    assert(special==5 && !lagi::bossResultUsesGrowthTask(0x12,0) && !lagi::bossResultUsesGrowthTask(1,15));
    for(int level=-128;level<128;++level)assert(lagi::bossResultStagedDragonLevel(static_cast<std::int8_t>(level))==(level>=7?7:level+1));
    const std::array<std::uint16_t,5> expected{0xb2,0x9a,0xae,0xb0,0xaf};
    assert(lagi::bossResultUnlockIds(word)==expected);
}
