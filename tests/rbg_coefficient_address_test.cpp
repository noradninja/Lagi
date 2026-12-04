#include "lagi/rbg_coefficient_address.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <random>

// Independent signed 64-bit arithmetic oracle: wrap in the unsigned 32-bit
// accumulator domain before >>16, including negative projected X.
static std::int64_t signedWord(std::uint32_t v) {
    return v<=0x7fffffffu?std::int64_t(v):std::int64_t(v)-0x100000000ll;
}
static unsigned reference(std::uint32_t start,std::uint32_t line,
    std::uint32_t dot,unsigned y,int x) {
    std::int64_t accum=std::int64_t(start&0xffffffc0u)+
        signedWord(line&0xffffffc0u)*y+signedWord(dot&0xffffffc0u)*x;
    return std::uint32_t(accum)>>16;
}
int main() {
    using namespace lagi;
    assert(!RbgFixedCoefficient{}.valid);
    unsigned cases=0;
    constexpr std::uint32_t words[]={0,1,63,64,0xffc0,0xffff,0x10000,
        0x7fffffc0,0x80000000,0xfffeffc0,0xffff0000,0xffffffff};
    for(auto start:words)for(auto line:words)for(auto dot:words) {
        const auto c=captureRbgFixedCoefficient(start,line,dot);
        for(unsigned y:{0u,1u,111u,223u})for(int x:{-512,-1,0,1,175,351,512}) {
            auto idx=reference(start,line,dot,y,x);
            assert(rbgFixedCoefficientIndex(c,y,x)==idx);
            for(unsigned size:{2u,4u})for(unsigned bank=0;bank<8;++bank) {
                unsigned base=bank*size*65536u;
                assert(rbgFixedCoefficientAddress(c,base,size,y,x)==
                    (((dot&0xffffffc0u?0u:base)+idx*size)&0x7ffffu));
                ++cases;
            }
        }
    }
    std::mt19937 rng(0x8f2);
    for(unsigned i=0;i<200000;++i) {
        auto a=std::uint32_t(rng()),b=std::uint32_t(rng()),d=std::uint32_t(rng());
        unsigned y=rng()%224;int x=int(rng()%1025)-512;
        assert(rbgFixedCoefficientIndex(captureRbgFixedCoefficient(a,b,d),y,x)==reference(a,b,d,y,x));
        ++cases;
    }
    // A float cannot represent the authored word one unit below wrap.
    auto c=captureRbgFixedCoefficient(0xffffffc0u,0,0);
    assert(rbgFixedCoefficientIndex(c,0,0)==65535u);
    assert(float(0xffffffc0u)/65536.f==65536.f);
    std::printf("PASS %u exact coefficient addressing cases (including per-dot and wrap)\n",cases);
}
