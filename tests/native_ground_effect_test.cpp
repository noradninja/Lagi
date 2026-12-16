#include "lagi/native_ground_effect.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <limits>
int main(){
    using namespace lagi;
    for(int y:{0,994,995,-1}) {
        const float origin=float(y)/65536.0f;
        const auto old=nativeGroundEffectPolicy(true,false,true,0,0,origin);
        assert(old.correction==nativeGroundEffectBaseline&&!old.depthBias);
        const auto next=nativeGroundEffectPolicy(true,true,true,-1.f/65536,1.f/65536,origin);
        assert(next.depthBias&&origin+next.correction==0);
    }
    auto other=nativeGroundEffectPolicy(false,true,true,0,0,0);
    assert(!other.depthBias&&other.correction==0);
    assert(!nativeGroundEffectPolicy(true,true,false,0,0,0).depthBias);
    assert(!nativeGroundEffectPolicy(true,true,true,.1f,0,0).depthBias);
    assert(!nativeGroundEffectPolicy(true,true,true,0,0,.1f).depthBias);
    assert(!nativeGroundEffectPolicy(true,true,true,0,0,std::numeric_limits<float>::quiet_NaN()).depthBias);
    for(int y:{-128,-87,-86,-1,0})
        assert(nativeShadowPlaneOrigin(true,0,0,y)==nativeShadowPlaneLift);
    for(int y:{-129,-1000,1,64,8192})
        assert(nativeShadowPlaneOrigin(true,0,0,y)==y);
    assert(nativeShadowPlaneOrigin(false,0,0,-86)==-86);
    assert(nativeShadowPlaneOrigin(true,-3,0,-86)==-86);
    assert(nativeShadowPlaneOrigin(true,0,3,-86)==-86);
    assert(nativeShadowPlaneOrigin(true,-2,2,-86)==nativeShadowPlaneLift);
    puts("PASS ground effect admission, unchanged baseline and shadow plane policy");
}
