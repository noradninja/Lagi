#include "lagi/garil_gigralyph_pose_runtime.h"
#include "lagi/garil_gigralyph_initial_targets.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==3);
    std::ifstream f(argv[1],std::ios::binary),m(argv[2],std::ios::binary);
    std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{}),b((std::istreambuf_iterator<char>(m)),{});
    auto byte=[&](std::uint32_t a){return unsigned(p.at(a-0x06054000));};
    auto word=[&](std::uint32_t a){return byte(a)*256+byte(a+1);};
    auto lng=[&](std::uint32_t a){return word(a)*65536+word(a+2);};
    auto mcb=[&](unsigned a){return (std::uint32_t(b.at(a))<<24)|(std::uint32_t(b.at(a+1))<<16)|(std::uint32_t(b.at(a+2))<<8)|b.at(a+3);};
    assert(word(0x06059E2C)==0x2000 && lng(0x06059E38)==0x2d82d8);
    assert(word(0x0605A144)==0x0ccc && word(0x0605A146)==0x3333);
    assert(lng(0x06058968)==0x666666 && lng(0x06058A20)==0x14000);
    assert(word(0x060590E4)==0x3333 && lng(0x060590E8)==0x8000);
    assert(lng(0x06059100)==0x060B0800);
    assert(word(0x06059DA0)==0x4008 && word(0x06059DA2)==0x4008);
    for(unsigned g=0;g<4;++g) {
        for(unsigned q=0;q<4;++q)assert(lagi::gigralyphInitialWeight(g,q,byte)==byte(0x060B0854+16+4*g+q));
        auto s=lagi::gigralyphShadowModel(g,1,word,lng);
        assert(s.hierarchy==0x174+g*4 && s.pose==0x6f4+g*4);
        assert(mcb(s.hierarchy)>0 && mcb(s.hierarchy)<b.size());
        assert(mcb(s.pose)>0 && mcb(s.pose)+36<=b.size());
    }
    assert(word(0x060AFAB4)==0x1c8 && word(0x060AFAB8)==0x748);
    using V=lagi::GigralyphVec;
    std::uint32_t phase=0; unsigned calls=0;
    auto sin=[&](unsigned index){++calls;assert(index<4096);return 0x10000;};
    lagi::GigralyphInitialMotion body;
    lagi::stepGigralyphBody(body,phase,0,V{},V{},sin);
    assert(phase==0 && body.anchor==body.world);
    lagi::stepGigralyphBody(body,phase,1,V{},V{},sin);
    assert(phase==0x2d82d8 && body.anchor[1]==body.world[1]+0x2000);
    phase=0xfffffff;
    lagi::stepGigralyphBody(body,phase,1,V{},V{},sin);
    assert(phase==0x2d82d7);
    V rot{},velocity{};
    lagi::stepGigralyphRotation(rot,velocity,V{0,0x10000,-0x10000},V{});
    assert(rot==velocity && rot[1]==2621 && rot[2]==-2620);
    phase=0;
    auto small=lagi::stepGigraWorld(V{1,-0x20000,3},V{10,0,30},0,phase,sin);
    assert((small==V{11,0x15000,33}) && phase==0x666666);
    V r{0,0x8000000,0},d=r,v{},dv{};
    lagi::stepGigraRotation(r,d,v,dv,r);
    assert((r==V{0,0x8000000,0}) && v==V{} && dv==V{});
    d={0x3000000,0,-0x3000000};
    auto base=V{0,0x8000000,0};
    lagi::stepGigraRotation(r,d,v,dv,base);
    assert(r[0]>0 && r[1]<base[1] && r[2]<0 && d[0]<0x1555555 && d[1]>0x6aaaaab && d[2]>-0x1555555);
    assert(calls==4);
}
