#include "lagi/a7_encounters.h"
#include <cassert>
using namespace lagi::a7;
int main() {
    static_assert(centerLift(0x06059d14)==0xf000 && centerLift(0x0605b566)==0);
    static_assert(weights(18,0)[2]==12 && weights(18,2)[0]==12);
    static_assert(weights(14,0)[0]==20 && weights(16,1)[2]==20 && weights(12,0)[2]==10);
    int y=0;
    for(int i=0;i<22;++i)y=depth(y,true);
    assert(y==diveBottom);
    for(int i=0;i<22;++i)y=depth(y,false);
    assert(!y && !depth(0,false));
    assert(liveIndex(0,0)==-1 && liveIndex(5,3)==0);
    SkimmerTurns skimmers;
    for(int i=0;i<5;++i)assert(skimmers.step(63,0,0).name==Wait);
    assert(skimmers.step(63,0,0).name==Dive);
    assert(skimmers.step(62,0,0).shooters==2);
    assert(skimmers.step(62,0,1).name==Sphere);
    assert(skimmers.step(62,0,3).name==Dive);
    assert(skimmers.step(32,0,2).name==Ray);
    for(unsigned live=1;live<256;++live)
        for(int q=0;q<4;++q)
            for(unsigned t=0;t<8;++t)
                for(int slot:{12,14,16,18,24}) {
                    const auto a=plan(slot==24?16:slot,slot==24,live,t,q,t,true,t%5);
                    assert(!(a.shooters&~live));
                    assert(!a.shift || !a.shooters);
                    if(slot==18) {
                        SkimmerTurns state;
                        for(int i=0;i<14;++i) {
                            const auto step=state.step(live,t,q);
                            assert(!(step.shooters&~live));
                            if(step.name==Dive)assert(live&(live-1));
                        }
                    }
                    if(slot==24 && !q)assert(a.shooters);
                }
    assert(plan(14,false,7,0,2,0,true,0).name==Beam);
    assert(plan(16,false,31,1,0,0,false,0).shooters==31);
    assert(plan(16,true,255,3,0,0,false,0).shooters==240);
}
