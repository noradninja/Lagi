#include "lagi/garil_multi_member_attack.h"
#include <cassert>
using namespace lagi;
int main(){
    for(bool doHit : {false,true}) {
        GarilMultiMemberMotion m{};m.flags=0x4004;GarilMultiMemberAttack a{};
        const GarilMultiVector world{1,2,3},dragon{4,5,6},aim{7,8,9};
        unsigned rngCalls=0,lookCalls=0,contactCalls=0,animCalls=0,focusCalls=0;
        auto rng=[&](){constexpr unsigned words[]{0,128,255};return words[rngCalls++%3];};
        auto look=[&](const GarilMultiVector& d){ if(lookCalls++==0){assert((d==GarilMultiVector{6,6,6}));return std::array<std::int32_t,2>{0,0};}assert((d==GarilMultiVector{-6,-6,-6}));return std::array<std::int32_t,2>{0x10000,0x20000};};
        auto contact=[&](const GarilMultiVector& w,int r,const GarilMultiVector& d,int r2){++contactCalls;assert(w==world&&d==dragon&&r==0x2000&&r2==0x3000);return doHit;};
        auto animate=[&](){++animCalls;};auto focus=[&](const GarilMultiVector& w){assert(w==world);++focusCalls;};
        auto cos=[](unsigned x){assert(x==0);return 65536;};auto sin=[](unsigned x){assert(x==0);return 0;};
        auto step=[&](bool ready){return garilMultiStepMemberAttack(m,a,world,dragon,aim,ready,rng,cos,sin,look,contact,animate,focus);};
        auto e=step(false); assert(a.phase==0&&!e.startSound&&rngCalls==0&&lookCalls==0&&animCalls==1&&focusCalls==1);
        e=step(true);assert(a.phase==1&&e.startSound&&!e.hit&&rngCalls==0&&lookCalls==1&&m.velocity[2]==-0x3B42);
        const unsigned updates=doHit?1:41;
        for(unsigned i=0;i<updates;++i){e=step(true);assert(e.hit==doHit);assert(a.phase==(i+1==updates?2:1));}
        assert((m.velocity==GarilMultiVector{-128,127,-0x3B42}));
        assert((m.local==GarilMultiVector{-128*int(updates),127*int(updates),-0x3B42*int(updates)}));
        assert(m.rotation[0]==0x10000&&m.rotation[1]==0x20000);
        e=step(true);assert(e.returnIdle&&a.phase==0&&m.flags==0x4000);
        assert(contactCalls==updates&&rngCalls==updates*3&&animCalls==updates+3&&focusCalls==animCalls);
    }
}
