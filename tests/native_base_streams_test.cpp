#include "lagi/native_base_streams.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>
struct Vertex { int x,y,z,color; };
int main(){
    lagi::NativeBaseStreams s;
    for(unsigned mask=0;mask<32;++mask)
        assert(s.eligible(mask&1,mask&2,mask&4,mask&8,mask&16)==(mask==31));
    Vertex a[3]={{1,2,3,4},{5,6,7,8},{9,10,11,12}},b[3]{};
    assert(s.prepare(false,2)==2);
    s.prepare(true,2);
    assert(s.deferred() && s.prepare(true,2)==0);
    assert(!s.restore(b,a,3,2) && s.deferred());
    a[0].color=44; // fallback must use current publication
    assert(s.restore(b,a,3,3) && !s.deferred());
    assert(!std::memcmp(a,b,sizeof a));
    a[1].x=50;
    assert(s.restore(b,a,3,3) && b[1].x==5);
    s.prepare(true,0);
    assert(s.prepare(false,3)==0 && !s.deferred());
    std::vector<std::uint16_t> indices(65537,65535);
    auto check=[&](unsigned count){
        assert(s.identity(indices.data(),count,65535));
        for(unsigned i=0;i<count;++i)assert(indices[i]==i);
        assert(indices[65535]==65535);
    };
    check(18);check(6);check(12);check(65535);
    assert(!s.identity(indices.data(),65536,65536));
    assert(!s.identity(indices.data(),15,14));
    s.scratchIndices(); std::fill_n(indices.begin(),24,std::uint16_t{99}); // wire
    check(12);check(24);
    s.scratchIndices();indices[0]=8;indices[23]=3; // flat, both ends
    check(24);
    s.prepare(true,6);s.reset();
    assert(!s.deferred());
    std::fill(indices.begin(),indices.end(),std::uint16_t{65535});check(65535);
    std::puts("PASS deferred base restore, prefix invalidation, index scratch and growth");
}
