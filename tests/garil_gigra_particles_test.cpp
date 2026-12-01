#include "lagi/garil_gigra_particles.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
    auto b=[&](unsigned a){return unsigned(p.at(a-0x06054000));};
    auto w=[&](unsigned a){return b(a)*256+b(a+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(w(0x060599b4)==0xe000 && w(0x060599b6)==0x3fff && w(0x060599b8)==0xfd56 && w(0x060599ba)==0x555);
    assert(w(0x06059996)==0xe21e && w(0x0605977a)==0x2aa && w(0x0605977c)==0xfeab);
    assert(l(0x060560fc)==0x060aff38 && l(0x06056100)==0x060aff54 && l(0x06056104)==0x060aff70);
    assert(w(0x06055f42)==0xe8d4 && w(0x06055f46)==0xea28 && w(0x06056076)==0x7046);
    for(unsigned i=6;i<=8;++i)assert(b(lagi::gigraParticleQuad(i))==1);
    assert(l(0x06058cac)==0x222222 && w(0x06058c98)==0x1000);
    using V=lagi::GigralyphVec;
    unsigned calls=0;
    auto rng=[&](){++calls;return 0u;};
    auto mod=[](unsigned n,unsigned r){return r%n;};
    auto a=lagi::sampleGigraParticle(V{100,200,300},V{10,20,30},false,false,rng,mod);
    assert((a.position==V{100-0x2000,200,300-0x2000}));
    assert((a.velocity==V{10-0x155,20,30-0x155}) && a.type==6 && calls==5);
    auto b0=lagi::sampleGigraParticle(V{},V{},true,false,rng,mod);
    assert((b0.velocity==V{-0x2aa,0,-0x2aa}) && calls==10);
    for(unsigned i=0;i<30;++i) {
        auto s=lagi::sampleGigraParticle(V{},V{},false,true,rng,mod);
        assert((s.velocity==V{-0x2aa,-0x2aa,-0x2aa}) && s.type==6);
        assert(70+mod(40,rng())==70); // lifetime call immediately after seed
    }
    assert(calls==220);
    lagi::GigraParticleMotion motion{V{0,1000000,0},V{1,100,3},70};
    assert(!lagi::stepGigraParticle(motion) && motion.lifetime==69 && motion.position[1]==1000056);
    for(unsigned i=1;i<71;++i)assert(!lagi::stepGigraParticle(motion));
    assert(lagi::stepGigraParticle(motion));
    motion={V{},V{},100};assert(lagi::stepGigraParticle(motion));
    assert(lagi::gigraImpactAngle(0x1000)==0x222222 && lagi::gigraImpactAngle(-0x1000)==-0x222222);
    assert(lagi::gigraImpactAngle(0)==0x7fffffff && lagi::gigraImpactAngle(1)==0x7fffffff);
}
