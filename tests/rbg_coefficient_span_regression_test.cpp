#include "lagi/rbg_coefficient_span.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

// Independent modulo-2^32 arithmetic oracle. The prepared atlas shader
// floors an exactly representable relative origin plus the dot increment.
// Check both fused and separate evaluations and the complete projected
// native raster, including negative X and the guard dots.
int main() {
    using namespace lagi;
    std::uint64_t samples=0;
    unsigned accepted=0,rejected=0;
    for(float inverse:{0.75f,1.f,1.324f,1.5f,2.f,3.f}) {
        int lo=0,hi=0;
        assert(rbgCoefficientXRange(inverse,lo,hi));
        for(std::uint32_t start:{0u,64u,0x1234ffc0u,0x7fffffc0u,0xffffffc0u})
        for(int dy:{-65536,-64,0,64,65472,65536})
        for(int dx:{-32768,-64,64,32768,16*65536}) {
            const auto c=captureRbgFixedCoefficient(start,std::uint32_t(dy),std::uint32_t(dx));
            RbgCoefficientSpan span;
            if(!buildRbgCoefficientSpan(c,lo,hi,span)) {++rejected;continue;}
            ++accepted;
            for(unsigned y=0;y<224;++y)for(int x=lo;x<=hi;++x) {
                const auto rawIndex=std::uint32_t(std::uint64_t(start&~63u)+
                    std::uint64_t(std::uint32_t(dy))*y+
                    std::uint64_t(std::uint32_t(dx))*std::uint32_t(x))>>16;
                volatile float product=span.step*float(x);
                const int separate=int(std::floor(span.origin[y]+product));
                const int fused=int(std::floor(std::fma(span.step,float(x),span.origin[y])));
                assert(separate==fused && separate>=0 && unsigned(separate)<span.count);
                assert(std::uint16_t(span.first+separate)==rawIndex);
                assert(rbgFixedCoefficientIndex(c,y,x)==rawIndex);
                ++samples;
            }
        }
    }
    int lo=0,hi=0;
    assert(!rbgCoefficientXRange(std::numeric_limits<float>::infinity(),lo,hi));
    assert(!rbgCoefficientXRange(0,lo,hi));
    assert(!rbgCoefficientXRange(3.01f,lo,hi));
    assert(rbgCoefficientXRange(1.324f,lo,hi));
    RbgCoefficientSpan span;
    span.count=17;
    assert(!buildRbgCoefficientSpan(captureRbgFixedCoefficient(0,65536,16*65536),lo,hi,span));
    assert(span.count==17); // failed preparation cannot publish partial data
    assert(!buildRbgCoefficientSpan(captureRbgFixedCoefficient(0,65536,0),lo,hi,span));
    assert(span.count==17);
    assert(!buildRbgCoefficientSpan(RbgFixedCoefficient{},lo,hi,span));
    assert(span.count==17);
    assert(accepted>0 && rejected>0);
    std::printf("PASS %llu full-raster address checks, %u accepted and %u rejected spans\n",static_cast<unsigned long long>(samples),accepted,rejected);
}
