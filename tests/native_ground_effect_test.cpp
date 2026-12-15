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
    puts("PASS ground effect admission and unchanged baseline");
}
