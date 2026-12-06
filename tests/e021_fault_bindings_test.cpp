#include "lagi/e021_child_fault.h"
#include <cassert>
#include <map>
#include <array>
using s32=std::int32_t;
struct sKernelScriptFunctions{
    template<class T>struct Named{T func;const char* name;};
    std::map<unsigned,Named<s32(*)(s32)>> m_oneArg;
    std::map<unsigned,Named<s32(*)(s32,s32)>> m_twoArg;
};
static unsigned calls{};
static s32 e021SetupCameraLight(s32 a,s32 b){++calls;return a+b;}
static s32 e021CameraFadeIn(s32 a){++calls;return a;}
static s32 e021CameraFadeOut(s32 a){++calls;return a;}
static s32 e021StartPaletteSequence(s32 a){++calls;return a;}
static s32 e021StartTimedEffects(s32 a){++calls;return a;}
static s32 e021StartMorph(s32 a){++calls;return a;}
static s32 unrelated(s32 a){return a;}
#include "../src/integration/lagi_e021_fault_bindings.inc"
int main(){
    using namespace lagi;
    sKernelScriptFunctions f;
    f.m_twoArg[0x0605c4a0]={&e021SetupCameraLight,"light"};
    f.m_oneArg[0x0605c708]={&e021CameraFadeIn,"fade in"};
    f.m_oneArg[0x0605c780]={&e021CameraFadeOut,"fade out"};
    f.m_oneArg[0x0605796e]={&e021StartPaletteSequence,"palette"};
    f.m_oneArg[0x060581dc]={&e021StartTimedEffects,"effects"};
    f.m_oneArg[0x06059258]={&e021StartMorph,"morph"};
    f.m_oneArg[1]={&unrelated,"unrelated"};
    e021InstallFaultGuards(f);
    assert(f.m_oneArg.at(1).func==&unrelated&&f.m_twoArg.at(0x0605c4a0).func(1,1)==-1&&!calls);
    int owner;
    for(auto a:std::array<unsigned,5>{0x0605c708,0x0605c780,0x0605796e,0x060581dc,0x06059258}){
        auto token=e021NativePlayback.begin(&owner);assert(token.owner);
        auto call=f.m_oneArg.at(a).func;assert(call(0)==0&&!e021NativePlayback.hasChildFault(token));
        assert(call(-1)==-1&&e021NativePlayback.hasChildFault(token)&&e021NativePlayback.phase()==E021ScenePhase::failed);
        assert(e021NativePlayback.retire(token));
    }
    auto token=e021NativePlayback.begin(&owner);auto call=f.m_twoArg.at(0x0605c4a0).func;
    assert(call(1,1)==2&&call(-1,0)==-1&&e021NativePlayback.hasChildFault(token));
    assert(e021NativePlayback.retire(token)&&calls==12);
}
