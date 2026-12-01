#include "lagi/garil_gigra_damage_runtime.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){auto i=a-0x06054000;return unsigned(p.at(i))*256+p.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(l(0x06058ca0)==0x10000000 && l(0x06058ca4)==0x80000000);
    assert(l(0x06058cb4)==0x80000 && l(0x06058cb8)==0xfff7ffff && l(0x06058cbc)==0xfffdffff);
    assert(w(0x06058c5e)==0x73ff && w(0x06058e18)==0x3208 && w(0x06058e4c)==0x330c);
    assert(w(0x06058eae)==0xe307 && w(0x06058eb2)==0xe717 && w(0x06058f02)==0xe46d);
    assert(w(0x06058f22)==0xe301 && l(0x06058f74)==0x80000000 && w(0x06058f46)==0xe306);
    using namespace lagi;
    using A=GigraDamageAction;
    GigraDamageState s;
    std::uint32_t t=0x80000|0x20000|0x40;
    assert(gigraAcceptHit(0,t)&&!gigraAcceptHit(0x80000000,t)&&!gigraAcceptHit(0x10000000,t));
    auto e=beginGigraHit(s,t,1,0);
    assert(t==0x40 && e.particle && e.flash && !e.burst && !e.hitNumber && s.burstBudget==0);
    accountGigraHit(s,100);
    assert(s.hp==500 && s.pending==100);
    assert(gigraPendingDamage(s,0,false,0)==A::None);
    assert(gigraPendingDamage(s,0x10000000,true,0)==A::None);
    assert(gigraPendingDamage(s,0,true,0)==A::Clear);
    finishGigraPendingDamage(s,A::Clear);
    assert(s.burstBudget==6 && s.pending==0);
    for(unsigned i=0;i<6;++i){t=0xa0000;e=beginGigraHit(s,t,3,1);assert(e.burst==(i<5)&&e.particle&&!e.flash&&e.hitNumber);}
    t=0xa0000;e=beginGigraHit(s,t,0,0);assert(!e.particle&&!e.flash&&!e.burst&&s.burstBudget==-1);
    accountGigraHit(s,501);
    assert(s.hp==0 && s.pending==501);
    assert(gigraPendingDamage(s,0,true,0)==A::RecreateMeter);
    assert(gigraPendingDamage(s,0,true,1)==A::DisplayAndSignal);
    assert(gigraPendingDamage(s,0x80000000,true,1)==A::DisplayAndSignal);
    s.hp=100;assert(gigraPendingDamage(s,0,true,1)==A::Display);
    s.pending=32760;accountGigraHit(s,20);assert(s.hp==80 && s.pending==-32756);
    assert(gigraPendingDamage(s,0,true,1)==A::None);
    finishGigraPendingDamage(s,A::None);assert(s.pending==-32756);
}
