#include "lagi/native_point_corner_exact.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>

int main() {
    std::uint32_t seed=0x51554f54u;
    const auto next=[&]() {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return seed;
    };
    unsigned checked=0;
    const auto check=[&](std::int32_t n,std::int32_t d) {
        if(!d || (n==std::numeric_limits<std::int32_t>::min() && d==-1))return;
        assert(lagi::native_point_exact_quotient(n,d)==n/d);
        ++checked;
    };
    // Positive candidate domain and random full signed fallback domain.
    for(unsigned i=0;i<1000000;++i) {
        check(static_cast<std::int32_t>(next()&0xffffffu),
            static_cast<std::int32_t>((next()&0xffffffu)+1u));
        check(static_cast<std::int32_t>(next()&0xffffffu),
            static_cast<std::int32_t>((next()&0x3ffu)+1u));
        check(static_cast<std::int32_t>(next()),static_cast<std::int32_t>(next()));
    }
    // Rounding-sensitive near-integer quotients, exact division and
    // both sides of the admission limit.
    for(std::int32_t d=1;d<=4096;++d) {
        const auto q=0x01000000/d;
        const auto n=q*d;
        for(int k=-2;k<=2;++k)check(n+k,d);
        check(0x01000000,d);
        check(0x01000001,d);
        check(0x00100000,d);
    }
    check(std::numeric_limits<std::int32_t>::min(),1);
    check(std::numeric_limits<std::int32_t>::max(),-1);
    check(0,1);
    std::printf("exact native quotient PASS (%u comparisons)\n",checked);
}
