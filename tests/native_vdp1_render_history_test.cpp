#include "lagi/native_vdp1_render_history.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace lagi;
    NativeVdp1RenderHistory h;
    NativeVdp1RenderHistory::Ticket t,u,old;
    assert(!h.begin(0,1,3,0,0,t));
    assert(!h.begin(1,0,3,0,0,t));
    assert(!h.begin(1,1,3,0,1,t)); // cannot retain an empty bank
    assert(h.begin(1,1,3,0,0,t)&&t.roles.draw==0&&!t.color.preserve);
    assert(!h.begin(1,2,3,0,0,u));old=t;assert(h.finish(t,true));
    assert(!h.finish(old,true)&&!h.begin(1,1,3,0,0,u));
    assert(h.begin(1,2,3,0,0,t)&&t.roles.draw==1&&!t.color.preserve);assert(h.finish(t,true));
    assert(h.begin(1,3,3,0,1,t)&&t.roles.draw==0&&t.color.preserve);assert(h.finish(t,true));
    assert(h.begin(1,4,3,1,1,t)&&t.roles.draw==0&&t.roles.display==1&&t.color.preserve);
    old=t;assert(h.finish(t,false));assert(!h.finish(old,true));
    assert(!h.begin(1,4,3,0,1,t)); // failed store invalidates both histories
    assert(h.begin(1,4,3,0,0,t)&&t.roles.draw==0);assert(h.finish(t,true));
    assert(h.begin(1,5,3,0,0,t)&&t.roles.draw==1);assert(h.finish(t,true));
    assert(!h.begin(1,7,3,0,1,t)); // publication gap
    assert(h.begin(1,7,3,0,0,t));assert(h.finish(t,true));
    assert(!h.begin(1,8,0,1,0,t)); // changed metadata layout
    assert(h.begin(1,8,0,0,0,t));assert(h.finish(t,true));
    assert(!h.begin(2,9,0,1,0,t)); // changed overlay
    assert(h.begin(2,9,0,0,0,t));old=t;h.reset();assert(!h.finish(old,true));
    assert(h.begin(2,9,0,0,0,t));assert(!h.finish(old,true));assert(h.finish(t,true));
    unsigned cases=0;
    for(unsigned a=0;a<256;++a)for(unsigned r=0;r<256;++r){
        h.reset();assert(h.begin(1,1,3,0,0,t));assert(h.finish(t,true));
        assert(h.begin(1,2,3,0,0,t));assert(h.finish(t,true));
        assert(h.begin(1,3,3,a,r,t));
        assert(t.roles.draw==(a?1u:0u)&&t.color.bank==t.roles.draw);
        assert(t.color.preserve==bool(a||r));assert(h.finish(t,true));
        ++cases;
    }
    std::printf("PASS %u warm-bank flag combinations, gap/layout/overlay invalidation, failure and stale tickets\n",cases);
}
