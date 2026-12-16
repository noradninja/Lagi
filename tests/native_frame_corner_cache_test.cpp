#include "lagi/native_frame_corner_cache.h"
#include <cassert>
#include <random>
#include <cstdio>
int main() {
    static lagi::NativeFrameCornerCache cache;
    std::int32_t params[5]={65536,131072,196608,0x1000000,4096};
    std::int32_t view[12]={65536,0,0,0,0,65536,0,0,0,0,65536,0};
    std::int32_t basis[9]={65536,0,0,0,65536,0,0,0,65536};
    std::uint16_t color[3]={1024,2048,4096};
    std::mt19937 rng(0x5052494d);
    for(unsigned frame=0;frame<100;++frame) {
        cache.beginFrame(2);
        view[3]=frame*41; color[0]=frame*13;
        for(unsigned j=0;j<200;++j) {
            float xyz[3];
            for(auto& v:xyz)v=float(int(rng()%32768)-16384)/4096.f;
            for(unsigned repeat=0;repeat<2;++repeat) {
                lagi::AdditionalModelLight a{},b{};
                bool x=cache.evaluate(j%2,xyz,params,view,basis,color,a);
                bool y=lagi::evaluate_point_at_corner(xyz,params,color,basis,view,b);
                assert(x==y);
                if(x)for(unsigned k=0;k<3;++k) {
                    assert(a.vector[k]==b.vector[k]);
                    assert(a.color[k]==b.color[k]);
                }
            }
        }
        assert(cache.hits>=200);
    }
    std::puts("frame corner cache PASS");
}
