#include "lagi/native_rbg_resolve_reuse.h"
#include <cassert>
#include <cstdio>
struct State {float transform[2];unsigned ctrl;};
int main(){
    lagi::NativeRbgResolveReuse<State,3> cache;
    State s{{1.f,2.f},2};
    std::uint32_t gen[3]={1,2,3};
    std::array<int,3> offset{0,0,0};
    assert(!cache.matches(s,gen,offset));
    cache.stage(s,gen,offset);assert(!cache.matches(s,gen,offset));
    cache.retire(false);assert(!cache.matches(s,gen,offset));
    cache.stage(s,gen,offset);cache.retire(true);assert(cache.matches(s,gen,offset));
    ++gen[1];assert(!cache.matches(s,gen,offset));--gen[1];
    s.transform[0]=3.f;assert(!cache.matches(s,gen,offset));s.transform[0]=1.f;
    ++offset[1];assert(!cache.matches(s,gen,offset));--offset[1];
    assert(cache.matches(s,gen,offset));
    cache.invalidate();assert(!cache.matches(s,gen,offset));
    cache.stage(s,gen,offset);cache.invalidate();cache.retire(true);
    assert(!cache.matches(s,gen,offset));
    std::puts("RBG resolve reuse certificate PASS");
}
