#include "lagi/vdp2_dirty_audit.h"
#include <cassert>
using namespace lagi::vdp2_dirty;
int main(){
    Mask m{};m.all();assert(m.count()==129);m.clear();assert(!m.count());
    m.wrapped(0,128,4095,2);assert(m.count()==2&&m.has(0)&&m.has(1));
    m.clear();m.wrapped(0,128,0x7ffff,4);assert(m.count()==2&&m.has(127)&&m.has(0));
    m.clear();m.wrapped(128,1,4095,2);assert(m.count()==1&&m.has(128));
    m.clear();m.wrapped(0,128,0,0);assert(!m.count());
    m.intersection(0x200fff,2,0x200000,0,128);assert(m.count()==2);
    m.clear();m.intersection(0x100000,16,0x200000,0,128);assert(!m.count());
    m.intersection(0x27ffff,2,0x200000,0,128);assert(m.count()==129);
    m.clear();m.intersection((std::numeric_limits<std::uintptr_t>::max)(),2,0x200000,0,128);assert(m.count()==129);
    m.clear();m.set(2);m.set(4);Observation o{};
    for(unsigned i=0;i<blockCount;++i)o.observe(m,i,i==2||i==5);
    assert(o.touched==2&&o.changed==2&&o.uncovered==1&&o.conservative==1&&o.misses.has(5));
    // Differential check against actual wrapped scalar byte addresses.
    auto check=[](std::uint32_t offset){
        Mask expected{}, fast{};
        for(unsigned n=0;n<4;++n)expected.set(((offset+n)&0x7ffffu)>>12);
        fast.vramScalar<4>(offset);
        for(unsigned i=0;i<3;++i)assert(expected.words[i]==fast.words[i]);
        expected.clear();fast.clear();
        for(unsigned n=0;n<2;++n)expected.set(((offset+n)&0x7ffffu)>>12);
        fast.vramScalar<2>(offset);
        for(unsigned i=0;i<3;++i)assert(expected.words[i]==fast.words[i]);
        expected.clear();fast.clear();
        expected.set((offset&0x7ffffu)>>12);fast.vramScalar<1>(offset);
        for(unsigned i=0;i<3;++i)assert(expected.words[i]==fast.words[i]);
    };
    for(std::uint32_t offset=0;offset<0x80000u;++offset){
        check(offset);check(0x25e00000u+offset);
    }
    for(std::uint32_t offset=0xfffffff0u;offset!=0;++offset)check(offset);
    std::uint32_t random=0x12345678u;
    for(unsigned i=0;i<65536;++i){random=random*1664525u+1013904223u;check(random);}
    m.clear();m.set(7);Observation reverted{};
    for(unsigned i=0;i<blockCount;++i)reverted.observe(m,i,false);
    assert(reverted.conservative==1&&!reverted.uncovered);
}
