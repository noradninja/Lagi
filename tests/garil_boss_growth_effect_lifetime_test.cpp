#include "lagi/garil_boss_growth_effect_lifetime.h"
#include <cassert>
#include <initializer_list>
using Lifetime=lagi::BossGrowthEffectLifetime;
int main(){
    for(unsigned cancelled=0;cancelled<63;++cancelled){
        for(bool alreadyUnlinked:{false,true}){
            Lifetime l;assert(l.start());assert(!l.start());
            for(unsigned tick=0;tick<cancelled;++tick){assert(l.observe(true,false));assert(!l.replacementAllowed());}
            assert(!l.observe(!alreadyUnlinked,true));assert(!l.complete());assert(!l.replacementAllowed());
            assert(!l.observe(false,false));assert(l.state==Lifetime::State::Fault);
        }
    }
    for(unsigned delayedUnlink=0;delayedUnlink<64;++delayedUnlink){
        Lifetime l;assert(l.start());
        for(unsigned tick=0;tick<63;++tick){assert(l.observe(true,false));assert(!l.replacementAllowed());}
        assert(l.complete());assert(!l.complete());
        for(unsigned tick=0;tick<delayedUnlink;++tick){assert(l.observe(true,true));assert(!l.replacementAllowed());}
        assert(l.observe(false,false));assert(l.replacementAllowed());assert(l.observe(false,false));assert(l.replacementAllowed());
    }
    Lifetime l;assert(!l.complete());assert(!l.replacementAllowed());
}
