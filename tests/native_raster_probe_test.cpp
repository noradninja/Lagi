#include "neptune/occlusion_audit_grid.h"
#include "neptune/raster_probe_cases.h"
#include <cassert>
using namespace raster_probe;

int main() {
    for(int ccw:{1,-1}) {
        auto read=[&](int px,int py) {
            unsigned color=0;
            float depth=1;
            for(auto d:draws) {
                int sign=d.flip?-1:1;
                if((d.cull==Cull::CCW && sign!=ccw)||(d.cull==Cull::CW && sign==ccw))continue;
                if(px+.5f<x(d,d.flip?2:0)||px+.5f>=x(d,d.flip?0:2)||
                   py+.5f<y(d,0)||py+.5f>=y(d,8))continue;
                if(d.z>depth || (d.test==Test::LT && d.z==depth))continue;
                color=d.color;
                if(d.write)depth=d.z;
            }
            return color;
        };
        for(auto d:draws) {
            neptune::OcclusionQuad q{};
            for(int i=0;i<9;++i)q[i]={x(d,i)/8.,y(d,i)/8.,d.z};
            assert(neptune::OcclusionAuditGrid::winding(q)==(d.flip?-1:1));
        }
        const auto r=inspect(read);
        assert(r.ok() && r.survivor(4)==ccw && r.survivor(2)==-ccw);
        for(int cell=0;cell<count;++cell) {
            assert(!inspect([&](int a,int b) {
                return a==left(cell)+8 && b==top+8 ? 0u : read(a,b);
            }).ok());
        }
        assert(!inspect([](int,int){return background;}).ok());
        assert(!inspect([](int,int){return first;}).ok());
    }
}
