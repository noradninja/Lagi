#include "neptune/coarse_occlusion.h"
#include <cassert>
#include <random>
using namespace neptune;
using namespace neptune::coarse;
int main() {
    float m[16]={1,0,0,0, 0,1,0,0, 0,0,1,.25f, 0,0,0,1};
    OcclusionQuad q{};
    Box b;
    assert(!b.project(m,q));
    b.add(-.25f,-.25f,.5f); b.add(.25f,.25f,.8f);
    assert(b.project(m,q));
    std::mt19937 rng(1234);
    std::uniform_real_distribution<double> d(-.25,.25);
    for(int i=0;i<4096;++i) {
        const double x=d(rng),y=d(rng),z=.65+.6*d(rng),w=1+.25*z;
        const double u=(.5+.5*x/w)*Grid::width,v=(.5-.5*y/w)*Grid::height;
        assert(u>=q[0].x && u<=q[8].x && v>=q[0].y && v<=q[8].y && z/w>=q[0].z);
    }
    for(int n=0;n<256;++n) {
        std::int32_t transform[12];
        for(auto& item:transform)item=std::int32_t(rng()%262145)-131072;
        const auto world=b.world(transform);
        for(int i=0;i<8;++i) {
            float xyz[3]{};
            for(int j=0;j<3;++j) {
                for(int k=0;k<3;++k)
                    xyz[j]+=(i&(1<<k)?b.hi:b.lo)[k]*(transform[j*4+k]/65536.f);
                xyz[j]+=transform[4*j+3]/65536.f;
            }
            assert(world.contains(xyz[0],xyz[1],xyz[2]));
        }
    }
    Grid grid;grid.clear();
    OcclusionQuad cover{};
    for(int i=0;i<9;++i)cover[i]={20.+40*(i%3),8.+26*(i/3),.2};
    assert(grid.rasterize(cover,1,true));grid.buildHierarchy();
    assert(grid.hidden(q));
    for(auto& v:cover)v.z=.7;
    grid.clear();assert(grid.rasterize(cover,1,true));grid.buildHierarchy();
    assert(!grid.hidden(q));
    for(float bad:{-1.f,0.f,2.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {
        auto c=b;c.add(0,0,bad);assert(!c.project(m,q));
    }
    b.add(3,0,.5f);assert(!b.project(m,q));
    m[15]=-1;Box behind;behind.add(0,0,.5f);assert(!behind.project(m,q));
    Selection s;s.offer(.1,0);s.offer(INFINITY,1);assert(!s.size);
    for(int i=1;i<=50;++i)s.offer(i,i);
    s.offer(50,51);
    assert(s.size==12 && s.items[0].polygon==50 && s.items[1].polygon==51 && s.items[11].score==40);
}
