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
    // Original jump table routes types 2/12 to the default animation-owned
    // Update (061A4), with distinct authored quads and scale intervals.
    assert(w(0x06055fc0)==0x5a && w(0x06055fd4)==0x19e);
    assert(l(0x060560e8)==lagi::gigraParticleQuad(2));
    assert(l(0x0605620c)==lagi::gigraParticleQuad(12));
    for(unsigned type : {2u,10u,12u}) {
        const auto c=lagi::gigraParticleConfig(type);
        assert(c.animated && !c.timed && c.gravity==0 && c.scaleRange==0x6666);
        unsigned draws=0;
        auto random=[&](){++draws;return 0x6665u;};
        auto modulo=[](unsigned n,unsigned r){return r%n;};
        const auto init=lagi::initGigraParticle({{1,2,3},{4,5,6},type},random,modulo);
        assert(draws==1 && init.scale==c.scaleBase+0x6665);
        assert(init.motion.lifetime==0 && init.motion.gravity==0);
        auto motion=init.motion;
        lagi::integrateGigraParticle(motion);
        assert((motion.position==lagi::GigralyphVec{5,7,9}));
    }
    assert(l(0x060560d4)==lagi::gigraParticleQuad(0));
    assert(l(0x060560f8)==lagi::gigraParticleQuad(5));
    assert(lagi::gigraParticleConfig(0).animated && !lagi::gigraParticleConfig(0).timed);
    assert(lagi::gigraParticleConfig(5).timed && !lagi::gigraParticleConfig(5).animated && lagi::gigraParticleConfig(5).gravity==0);
    unsigned trailDraw=0;
    const auto trail=lagi::sampleGigralyphProjectileTrail({100,200,300},{10,20,30},{1,2,3},
        [&](){return trailDraw++;},[](unsigned n,unsigned r){return r%n;});
    assert((trail.velocity==lagi::GigralyphVec{11-0x111,22,34-0x111}));
    assert((trail.position==lagi::GigralyphVec{102-0x2000,200,303-0x2000}) && trail.type==5 && trailDraw==4);
    const auto trailInit=lagi::initGigraParticle(trail,[&](){return trailDraw++;},[](unsigned n,unsigned r){return r%n;});
    assert(trailDraw==5 && trailInit.motion.lifetime==74 && trailInit.scale==0x10000);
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
