#include "lagi/native_gigralyph_meter_transition.h"
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
struct Meter { short* hp{}; short saved{}; unsigned flags{}; bool linked=true; };
int main(int argc,char** argv) {
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){auto i=a-0x06054000;return unsigned(b.at(i))*256+b.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    // Authored form-2 commit invokes the meter factory twice and stores
    // the returned handles directly, with no old-handle-null gate.
    assert(w(0x0605f7b6)==0xe719 && w(0x0605f7da)==0x420b);
    assert(w(0x0605f7de)==0xe71a && w(0x0605f7e8)==0x1e04);
    assert(w(0x0605f7ee)==0x420b && w(0x0605f7f8)==0x2102);
    assert(l(0x0605f868)==0x0606b764);
    int calls=0;bool fail=false;
    short sharedHP=0;
    auto live=[](Meter* m){return m->linked;};
    auto detach=[&](Meter*& m,unsigned flags){++calls;assert(flags==8);if(fail)return false;
        m->saved=*m->hp;m->hp=&m->saved;m->flags|=flags;m=nullptr;return true;};
    Meter* handle=nullptr;
    assert(lagi::retireSupersededGigralyphMeter(handle,live,detach)&&!calls);
    for(unsigned flags=0;flags<256;++flags) {
        Meter old{&sharedHP,0,flags};handle=&old;sharedHP=123;
        assert(lagi::retireSupersededGigralyphMeter(handle,live,detach)&&!handle);
        sharedHP=2500;
        assert(*old.hp==123 && old.flags==(flags|8));
    }
    Meter stale{nullptr,0,0,false};handle=&stale;
    assert(lagi::retireSupersededGigralyphMeter(handle,live,detach)&&!handle&&calls==256);
    Meter old{&sharedHP,0,0};handle=&old;fail=true;
    assert(!lagi::retireSupersededGigralyphMeter(handle,live,detach)&&handle==&old);
    assert(old.hp==&sharedHP&&!old.flags&&calls==257);
}
