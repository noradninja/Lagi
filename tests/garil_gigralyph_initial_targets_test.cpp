#include "lagi/garil_gigralyph_initial_targets.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
    auto byte=[&](std::uint32_t a){return unsigned(p.at(a-0x06054000));};
    auto word=[&](std::uint32_t a){return byte(a)*256+byte(a+1);};
    auto lng=[&](std::uint32_t a){return word(a)*65536+word(a+2);};
    lagi::GigralyphInitialRig rig;
    assert(lagi::readGigralyphInitialRig(rig,byte,word,lng));
    lagi::GigralyphInitialTargets targets;
    assert(lagi::readGigralyphInitialTargets(rig,lng,targets));
    const std::array<std::array<std::uint32_t,6>,4> flags{{
        {{0x20000002}},{{0x10000002,0x10000002,0x10000002,0xb0000000,0x10000002,0x20000002}},
        {{0x40000002,0x40000002,0x40000002,0xe0000000,0x40000002,0x20000002}},
        {{0xf0000001,0x50000000,0x80000002,0xd0000000,0x80000002,0x80000002}}
    }};
    unsigned calls=0,total=0,hidden=0;
    for(unsigned g=0;g<4;++g) {
        auto& group=targets.large[g];
        assert(group.count==(g?6:1));
        for(unsigned q=0;q<4;++q)assert(lagi::gigralyphInitialWeight(g,q,byte)==10);
        for(unsigned i=0;i<group.count;++i) {
            const auto& t=group.entries[i];
            assert(t.flags==flags[g][i] && t.radiusBits==0x3000);
            assert(t.bone==(g==3?i:g==0?0:1) && t.point==(g==1||g==2?i:0));
            ++total;hidden+=(t.flags&1)!=0;
            const auto hit=lagi::gigralyphInitialHitValue([&](){return 123u+calls++;},[](unsigned a,unsigned b){return b%a;});
            assert(hit==static_cast<int>(20+(122+calls)%10));
        }
    }
    assert(calls==19 && total==19 && hidden==1);
    assert(targets.small.count==4);
    for(unsigned i=0;i<4;++i) {
        const auto& t=targets.small.entries[i];
        assert(t.flags==(i==1?0xf0000000u:0xf0000002u) && t.radiusBits==0x1000);
        assert(t.bone==0 && t.point==i);
    }
    assert(word(0x0605AEFA)==0xe140 && word(0x0605AEFC)==0x2f36);
    assert(word(0x0605861A)==0xe214 && word(0x0605861E)==0xe301);
    rig.groups[0].targetCount=7;
    assert(!lagi::readGigralyphInitialTargets(rig,lng,targets));
}
