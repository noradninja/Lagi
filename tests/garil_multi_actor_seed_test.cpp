#include "lagi/garil_multi_actor_seed.h"
#include <array>
#include <cassert>
#include <cstdint>
int main(){
    constexpr std::array<std::uint8_t,10> heights{30,29,26,24,22,20,17,15,13,10};
    constexpr std::array<std::uint8_t,10> radii{22,27,35,20,27,23,30,23,33,23};
    for(unsigned i=0;i<10;++i) for(unsigned q=0;q<4;++q) for(unsigned sign=0;sign<2;++sign){
        const std::array<std::uint32_t,4> rng{0xF0000000u|(q<<26),0xFFFFFFFFu,sign?0x08000000u:0u,0x01234567u};
        unsigned calls=0,cosCalls=0,sinCalls=0;
        constexpr std::int32_t cosValues[]{65536,0,-65536,0};
        constexpr std::int32_t sinValues[]{0,65536,0,-65536};
        auto seed=lagi::garilMultiSeedMember(heights[i],radii[i],
            [&]{assert(calls<rng.size());return rng[calls++];},
            [&](unsigned a){assert(a==q*1024);++cosCalls;return cosValues[q];},
            [&](unsigned a){assert(a==q*1024);++sinCalls;return sinValues[q];});
        assert(calls==4&&cosCalls==1&&sinCalls==1);
        assert(seed.x==cosValues[q]/65536*(radii[i]<<12));
        assert(seed.z==sinValues[q]/65536*(radii[i]<<12));
        assert(seed.y==heights[i]*4096);
        assert(seed.orbitAngle==q*0x04000000u&&seed.yaw==0x04000000u-seed.orbitAngle);
        assert(seed.driftTimer==56);
        const auto p=(sign? -249346713LL:19088743LL)*655;
        assert(seed.bobAngle==(p>=0?p/65536:(p-65535)/65536));
    }
    for(unsigned t=0;t<32;++t){unsigned calls=0; auto seed=lagi::garilMultiSeedMember(0,0,[&]{return ++calls==2?t<<27:0u;},[](unsigned){return 0;},[](unsigned){return 0;});assert(seed.driftTimer==25+t&&calls==4);}
    static_assert(lagi::garilMultiSeedMul(-1,1)==-1);
    static_assert(lagi::garilMultiSeedMul(1,1)==0);
    std::uint8_t frame=0;
    for(unsigned i=1;i<=66;++i){frame=lagi::garilMultiNextLeadModelFrame(frame);assert(frame==i%33);}
}
