#include "lagi/garil_boss_growth_pulse.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){const auto i=a-0x06054000;return unsigned(b.at(i))*256+b.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(l(0x0609efb8)==0x8000 && l(0x0609efbc)==0xffff7fff);
    assert(w(0x0609ef48)==0x224b && w(0x0609f052)==0xe304);
    assert(w(0x0609f06e)==0xe114 && w(0x0609f076)==0xe20a);
    assert(w(0x0609f0fa)==0x6dde && l(0x0609f248)==0x060ae38c);
    assert(w(0x0609f120)==0x31ec && w(0x0609f142)==0x7124);
    assert(l(0x060ae3b0)==0 && l(0x060ae3b4)==31 && l(0x060ae3b8)==16);
    for(unsigned bits=0;bits<256;++bits)
        assert(lagi::bossGrowthPulseReturnTicks(static_cast<std::uint8_t>(bits))==(bits<64?10:20));
    assert(lagi::bossGrowthPulseEffectFirst(0) && !lagi::bossGrowthPulseEffectFirst(1));
}
