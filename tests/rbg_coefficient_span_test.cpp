#include "lagi/rbg_coefficient_span.h"
#include <cassert>
#include <cstdio>
#include <random>

int main() {
    using namespace lagi;
    int lo=0,hi=0;
    assert(rbgCoefficientXRange(960.f/544.f/(4.f/3.f),lo,hi));
    assert(lo<=-57&&hi>=408);
    unsigned long long cases=0;
    unsigned accepted=0;
    std::mt19937 rng(0x8f3);
    for(unsigned i=0;i<240;++i) {
        const unsigned start=(i%4==0)?0xfffff000u:(i%4==1)?0x00001000u:rng();
        // Camera roll produces signed fractional X increments and signed Y.
        const int dx=(int(rng()%2049)-1024)*64;
        const int dy=(int(rng()%2049)-1024)*64;
        const auto c=captureRbgFixedCoefficient(start,std::uint32_t(dy),std::uint32_t(dx?dx:64));
        RbgCoefficientSpan s;
        if(!buildRbgCoefficientSpan(c,lo,hi,s))continue;
        ++accepted;
        for(unsigned y=0;y<224;++y)for(int x=lo;x<=hi;++x) {
            volatile float product=s.step*float(x);
            const auto a=int(std::floor(s.origin[y]+product));
            const auto b=int(std::floor(std::fma(s.step,float(x),s.origin[y])));
            assert(a>=0&&unsigned(a)<s.count&&a==b);
            assert(std::uint16_t(s.first+a)==rbgFixedCoefficientIndex(c,y,x));
            ++cases;
        }
    }
    assert(accepted>200);
    RbgCoefficientSpan s;s.count=19;
    assert(!buildRbgCoefficientSpan(captureRbgFixedCoefficient(0,65536,0),lo,hi,s));
    assert(!buildRbgCoefficientSpan(captureRbgFixedCoefficient(0,65536,65536*16),lo,hi,s));
    assert(!buildRbgCoefficientSpan(captureRbgFixedCoefficient(0,65536,64),-1025,hi,s));
    assert(s.count==19);
    assert(!rbgCoefficientXRange(0,lo,hi));
    std::printf("PASS %u rolled coefficient spans, %llu exact native-dot lookups, wrap and rejection\n",accepted,cases);
}
