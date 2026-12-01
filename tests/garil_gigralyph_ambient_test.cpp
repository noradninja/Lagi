#include "lagi/garil_gigralyph_ambient.h"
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
    assert(w(0x0605a2c6)==0x3000 && w(0x0605a2c8)==0xf000);
    assert(w(0x0605a328)==0x880d && w(0x0605a498)==0x5000 && l(0x0605a7b8)==0xf000);
    assert(l(0x060560e4)==0x060b014c && l(0x06056204)==0x060b03d0 && l(0x06056218)==0x060b06a8);
    assert(l(0x06056210)==0x0605628c && w(0x060561fa)==0xff50 && w(0x060561fc)==0x3333);
    assert(w(0x06056080)==0x1e8e && w(0x0605609c)==0x1e8e && w(0x060560b8)==0x1e8e);
    for(unsigned type:{1u,6u,7u,8u,11u,13u}) {
        const auto cfg=lagi::gigraParticleConfig(type);
        assert(cfg.quad);
        unsigned frames=0;for(auto ea=cfg.quad;;ea+=28){assert(++frames<=100);if(b(ea)==1)break;assert(b(ea)==0);}
        assert((frames>1)==(type==1||type==11||type==13));
    }
    using V=lagi::GigralyphVec;
    std::array<V,4> positions{{{1,-1,3},{2,0x5001,4},{3,0x10000,5},{4,0x5000,6}}};
    unsigned calls=0;
    auto random=[&](){++calls;return 0u;};
    auto mod=[](unsigned n,unsigned r){assert(n);return r%n;};
    std::vector<unsigned> types;
    auto spawn=[&](const lagi::GigraParticleSeed& seed){types.push_back(seed.type);assert(seed.velocity==V{});auto init=lagi::initGigraParticle(seed,random,mod);assert(init.scale==lagi::gigraParticleConfig(seed.type).scaleBase);return true;};
    auto count=[](unsigned){return 1u;};
    auto pos=[&](unsigned group,unsigned point){assert(!point);return positions[group];};
    assert(lagi::stepGigralyphAmbient(0,0,count,pos,random,mod,spawn)&&calls==0&&types.empty());
    assert(lagi::stepGigralyphAmbient(1,0,count,pos,random,mod,spawn));
    assert((types==std::vector<unsigned>{1,13,13}) && calls==8+3+2*5);
    calls=0;types.clear();assert(lagi::stepGigralyphAmbient(1,13,count,pos,random,mod,spawn));
    assert((types==std::vector<unsigned>{13,13})&&calls==4+2*5);
    calls=0;types.clear();assert(lagi::stepGigralyphAmbient(2,0,count,pos,random,mod,spawn));
    assert((types==std::vector<unsigned>{11,13})&&calls==8+3+5);
    // Death effects: below/on-plane selections consume selection RNG only.
    // Positive groups consume six seed draws, then the factory scale draw.
    calls=0;types.clear();
    assert(lagi::emitGigralyphDeath(count,pos,random,mod,[&](const lagi::GigraParticleSeed& seed){
        assert(seed.type==12 && (seed.velocity==V{-0x1000,-0x1000,-0x1000}));
        types.push_back(seed.type);lagi::initGigraParticle(seed,random,mod);return true;
    }));
    assert(types.size()==3 && calls==4+3*7);
    unsigned sequence=0;
    auto orderedRandom=[&](){return sequence++;};
    assert(lagi::emitGigralyphDeath(count,[](unsigned g,unsigned){return V{100,g==0?100:0,300};},
        orderedRandom,mod,[&](const lagi::GigraParticleSeed& seed){
            assert((seed.velocity==V{1-0x1000,2-0x1000,3-0x1000}));
            assert((seed.position==V{105-0x1000,104-0x1000,306-0x1000}));
            lagi::initGigraParticle(seed,orderedRandom,mod);return true;
        }));
    assert(sequence==11);
    assert(w(0x06061468)==0x2fe6); // original callback entry
    auto flat=lagi::initGigraParticle({{0,100,0},{0,1,0},8},random,mod);
    assert(!lagi::stepGigraParticle(flat.motion)&&flat.motion.position[1]==57);
    auto heavy=lagi::initGigraParticle({{0,1000,0},{0,0,0},13},random,mod);
    assert(!lagi::stepGigraParticle(heavy.motion)&&heavy.motion.position[1]==824&&heavy.motion.lifetime==69);
}
