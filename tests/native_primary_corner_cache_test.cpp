#include "lagi/native_primary_corner_cache.h"
#include <cassert>
#include <cstdio>
#include <random>
#include <utility>
int main() {
    static lagi::NativePrimaryCornerCache cache;
    std::int32_t params[5]={0x10000,0x20000,0x30000,0x01000000,0x1000};
    std::int32_t view[12]={65536,0,0,0,0,65536,0,0,0,0,65536,0};
    std::int32_t basis[9]={65536,0,0,0,65536,0,0,0,65536};
    std::uint16_t color[3]={0x400,0x800,0x1000};
    std::mt19937 rng(0x5052494d);
    const auto check=[&](unsigned slot,const float* world) {
        lagi::AdditionalModelLight a{},b{};
        const bool x=cache.evaluate(slot,world,params,view,basis,color,a);
        const bool y=lagi::evaluate_point_at_corner(world,params,color,basis,view,b);
        assert(x==y);
        if(x) {
            assert(a.active==b.active);
            for(unsigned i=0;i<3;++i) {
                assert(a.vector[i]==b.vector[i]);
                assert(a.color[i]==b.color[i]);
            }
        }
    };
    const float point[3]={0.25f,0.5f,0.75f};
    cache.beginFrame(2);check(0,point);check(0,point);
    assert(cache.misses==1 && cache.hits==1);
    cache.beginFrame(2);color[0]=0x1800;check(0,point);
    assert(cache.retainedHits==1 && cache.misses==0);
    for(auto pair:{std::pair{params,5u},std::pair{view,12u},std::pair{basis,9u}}) {
        for(unsigned i=0;i<pair.second;++i) {
            ++pair.first[i];cache.beginFrame(2);check(0,point);
            assert(cache.misses==1 && cache.retainedHits==0);
            --pair.first[i];cache.beginFrame(2);check(0,point);
            assert(cache.misses==1);
        }
    }
    cache.beginFrame(2);check(1,point);assert(cache.misses==1);
    cache.beginFrame(0);cache.beginFrame(2);check(1,point);
    assert(cache.retainedHits==1);
    for(unsigned frame=0;frame<100;++frame) {
        cache.beginFrame(2);
        view[3]=int(frame)*41;
        color[1]=std::uint16_t(frame*13);
        for(unsigned j=0;j<200;++j) {
            float xyz[3];
            for(auto& v:xyz) v=float(int(rng()%32768)-16384)/4096.f;
            check(0,xyz);check(0,xyz);
        }
    }
    std::puts("native primary corner cache PASS");
}
