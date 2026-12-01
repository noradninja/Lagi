#include "lagi/garil_gigra_waypoints.h"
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
    assert(w(0x0605943c)==0x2666 && w(0x06059444)==150 && w(0x060594c6)==0xe21e);
    assert(w(0x060594d6)==0x9061 && w(0x0605959c)==0x140);
    assert(w(0x060593fe)==0x7051 && w(0x06059410)==0x7051);
    assert(l(0x06059340)==0x060B080C && l(0x060595ac)==0x060B0848);
    using namespace lagi;
    using V=GigralyphVec;
    GigraWaypointState s;V local{0,0x17000,0};std::uint8_t route=0;
    unsigned calls=0;auto pick=[&](unsigned n){assert(n==5);++calls;return 1u;};
    auto cos=[](unsigned index){assert(index<=2048);return index==0?0x10000:0;};
    auto tick=[&](unsigned form,unsigned command){stepGigraWaypoint(s,local,form,command,route,l,pick,cos);};
    tick(0,0);assert(s.normalPhase==1 && calls==1 && s.index==1);
    assert((s.curve.target==V{formationMultiply(0x2666,0x19000),formationMultiply(0x2666,0xa000),formationMultiply(0x2666,-0xa000)}));
    const auto start=local;tick(0,0);assert(local==start);
    for(unsigned i=1;i<151;++i){tick(0,0);assert(s.normalPhase==1);}
    tick(0,0);assert(s.normalPhase==0 && local==s.curve.target && calls==1);
    tick(0,2);assert(s.normalPhase==2 && s.specialPhase==1 && s.index==4 && calls==1);
    assert((s.curve.target==V{0,0x19000,-0xa000}));
    tick(0,2);assert(s.specialPhase==2 && s.normalPhase==2);
    tick(0,0);assert(s.normalPhase==1 && calls==2);
    s={};route=2;tick(1,0);assert(s.specialPhase==1 && calls==2);
    assert((s.curve.target==V{0,-0xa000,-0x14000}));
    for(unsigned i=0;i<152;++i)tick(1,0);
    assert(route==0 && s.specialPhase==0 && local==s.curve.target);
    GigraWaypointCurve odd;odd.begin(V{},V{-1,1,-3},30);
    assert((odd.half==V{-1,0,-2}));
    for(unsigned i=0;i<31;++i)assert(!odd.step(cos));
    assert(odd.step(cos) && odd.current==odd.target);
}
