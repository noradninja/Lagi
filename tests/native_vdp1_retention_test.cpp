#include "lagi/native_vdp1_retention.h"
#include <cassert>
#include <cstdio>
int main(){
    lagi::NativeVdp1Retention r;
    assert(!r.request(0)&&!r.pending(0));
    std::uint64_t previous=0;
    for(unsigned epoch=1;epoch<=32;++epoch){
        for(unsigned frame=1;frame<=201;++frame){
            const auto s=r.request(epoch);assert(s>previous);previous=s;
            assert(!r.request(epoch)&&!r.pending(epoch+1)&&r.pending(epoch)==s);
            assert(!r.complete({epoch+1,s,frame,true}));
            assert(!r.complete({epoch,s-1,frame,true}));
            assert(r.complete({epoch,s,frame,true}));
            assert(!r.pending(epoch)&&!r.complete({epoch,s,frame,false}));
            assert(!r.take(s-1)&&r.take(s)&&!r.take(s));
        }
    }
    auto s=r.request(33);assert(!r.take(s)); // missing publication/receipt
    assert(!r.complete({33,s,1,true}));
    s=r.request(33);assert(r.complete({33,s,1,false})&&!r.take(s));
    s=r.request(33);assert(r.complete({33,s,0,true})&&!r.take(s));
    s=r.request(33);r.cancel(s+1);assert(r.pending(33)==s);r.cancel(s);
    assert(!r.pending(33)&&!r.complete({33,s,1,true}));
    s=r.request(33);r.reset();auto next=r.request(34);assert(next>s&&!r.complete({33,s,1,true}));
    assert(r.complete({34,next,1,true})&&r.take(next));
    std::puts("PASS 6432 morph requests, missing/rejected receipts, stale serials and epoch retirement");
}
