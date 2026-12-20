#define LAGI_NATIVE_FRAME_CORNER_CACHE 1
#define LAGI_NATIVE_POINT_IDENTITY_EVAL 1
#define LAGI_NATIVE_TEMPORAL_POINT 1
#include "lagi/native_frame_corner_cache.h"
#include <cassert>
#include <cstdio>
#include <random>

int main() {
    static lagi::NativeFrameCornerCache cache;
    std::int32_t params[5]={65536,131072,196608,0x1000000,4096};
    std::int32_t view[12]={65536,0,0,0,0,65536,0,0,0,0,65536,0};
    std::int32_t basis[9]={65536,0,0,0,65536,0,0,0,65536};
    std::uint16_t color[3]={1024,2048,4096};
    float xyz[3]={0,0,0};
    unsigned accepted=0,rejected=0;
    auto compare=[&](unsigned slot){
        lagi::AdditionalModelLight a{},b{};
        const bool x=cache.evaluate(slot,xyz,params,view,basis,color,a);
        const bool y=lagi::evaluate_point_at_corner(xyz,params,color,basis,view,b);
        assert(x==y && a.active==b.active);
        if(x) {
            ++accepted;
            for(unsigned k=0;k<3;++k)
                assert(a.vector[k]==b.vector[k] && a.color[k]==b.color[k]);
        } else ++rejected;
    };
    auto frame=[&](unsigned expect,unsigned slot=0){
        cache.beginFrame(2);
        compare(slot);compare(slot);
        assert(cache.previousHits==expect && cache.misses==1 && cache.hits==1);
    };
    frame(0);
    assert(accepted==2);
    for(auto& channel:color){++channel;frame(1);}
    for(auto& v:view){++v;frame(0);frame(1);}
    for(auto& v:basis){++v;frame(1);frame(1);}
    for(auto& v:params){++v;frame(1);frame(1);}
    xyz[0]=-0.f;frame(0);
    xyz[0]=200.f;frame(0);frame(1);
    assert(rejected>=4);
    cache.beginFrame(0);
    frame(0);frame(0,1);frame(1,1);
    // Many more unique points than buckets. Exercise overwrites and
    // alternating rejected/accepted inputs with changing RGB.
    std::mt19937 rng(2219);
    unsigned reused=0;
    for(unsigned n=0;n<16;++n){
        cache.beginFrame(2);
        if(n%4==0)view[3]+=125;
        params[3]=int(1000+rng()%0x00ffffff);
        basis[1]=int(rng()%1000);
        color[1]=std::uint16_t(rng());
        for(unsigned j=0;j<16384;++j) {
            xyz[0]=float(j%256)/32.f;
            xyz[1]=float(j/256)/8.f;
            xyz[2]=(j%3)?0.5f:200.f;
            compare(j%2);
        }
        if(n%4==0)assert(!cache.previousHits);
        reused+=cache.previousHits;
    }
    assert(reused);
    std::printf("Temporal PASS accepted=%u rejected=%u reused=%u\n",accepted,rejected,reused);
}
