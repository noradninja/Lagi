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
#if LAGI_NATIVE_POINT_VIEW_REUSE && LAGI_NATIVE_POINT_IDENTITY_EVAL
    // Same world point across slots, but independently changing light
    // params, basis and color. A differing view must not hit the common
    // view-position cache even when its world point has identical bits.
    std::int32_t params2[5]={65536,131072,196608,0x1000000,4096};
    std::int32_t view2[12]={65536,0,0,0,0,65536,0,0,0,0,65536,0};
    std::int32_t basis2[9]={65536,0,0,0,65536,0,0,0,65536};
    std::uint16_t color2[3]={100,200,300};
    for(unsigned frame=0;frame<64;++frame) {
        cache.beginFrame(3);
        view[3]=int(frame*81);
        std::copy_n(view,12,view2);
        view2[3]+=65536;
        params2[0]=params[0]+int(frame*13);
        basis2[0]=65536-int(frame*17);
        color2[0]=std::uint16_t(100+frame);
        for(unsigned j=0;j<64;++j) {
            float xyz[3]={float(j)/32.f,0.25f,0.5f};
            for(unsigned slot=0;slot<3;++slot) {
                const auto* pv=slot==2?view2:view;
                const auto* pp=slot?params2:params;
                const auto* pb=slot?basis2:basis;
                const auto* pc=slot?color2:color;
                lagi::AdditionalModelLight a{},b{};
                const bool x=cache.evaluate(slot,xyz,pp,pv,pb,pc,a);
                const bool y=lagi::evaluate_point_at_corner(xyz,pp,pc,pb,pv,b);
                assert(x==y);
                if(x)for(unsigned k=0;k<3;++k) {
                    assert(a.vector[k]==b.vector[k]);
                    assert(a.color[k]==b.color[k]);
                }
            }
        }
        assert(cache.viewHits>=64);
        assert(cache.viewMisses>=64);
        assert(cache.viewBypasses>=64);
        assert(cache.viewHits+cache.viewMisses+cache.viewBypasses==cache.misses);
    }
#endif
    std::puts("frame corner cache PASS");
}
