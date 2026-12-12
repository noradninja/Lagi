#include "lagi/vdp2_dirty_audit.h"
#include <cassert>
using namespace lagi::vdp2_dirty;
int main(){
    Mask m{};m.all();assert(m.count()==129 && m.isAll());m.clear();assert(!m.count() && !m.isAll());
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
    ScanPolicy policy{};
    assert(battleScope(4,1,12,true)==1 && battleScope(4,17,0,true)==2);
    assert(!battleScope(3,1,12,true) && !battleScope(4,1,12,false));
    assert(!battleScope(4,1,13,true) && !battleScope(4,17,1,true));
    assert(policy.begin(1,false,false));
    for(unsigned i=0;i<119;++i)assert(!policy.begin(1,true,false));
    assert(policy.begin(1,true,false)); // periodic full scan
    assert(!policy.begin(1,true,false));
    assert(policy.begin(2,true,false)); // different admitted scope
    assert(policy.begin(0,true,false)); // unknown scope
    assert(policy.begin(2,true,false)); // entry
    policy.skipped();assert(policy.begin(2,true,false));
    policy.noteFrame(99);assert(policy.begin(2,true,false));
    policy.noteFrame(100);assert(!policy.begin(2,true,false));
    policy.noteFrame(100);assert(!policy.begin(2,true,false));
    policy.noteFrame(102);assert(policy.begin(2,true,false));
    assert(policy.begin(2,true,true)); // every-stage verification
    policy.mismatch();assert(policy.begin(2,true,false));
    policy.skipped();assert(policy.begin(2,true,false)); // permanent latch
    assert(nextGeneration(0)==1 && nextGeneration(41)==42);
    assert(nextGeneration(0xffffffffu)==1);
    m.clear();m.set(2);assert(shouldCompare(m,2,false));
    assert(!shouldCompare(m,5,false) && shouldCompare(m,5,true));
    m.clear();m.set(7);Observation reverted{};
    for(unsigned i=0;i<blockCount;++i)reverted.observe(m,i,false);
    assert(reverted.conservative==1&&!reverted.uncovered);
}
