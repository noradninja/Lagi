#include "neptune/occlusion_audit_grid.h"
#include <cassert>
#include <cstdio>
#include <limits>

using neptune::OcclusionAuditGrid;
using neptune::OcclusionQuad;
static OcclusionQuad rect(double l,double t,double r,double b,double z) {
    OcclusionQuad q{};
    for(unsigned y=0;y<3;++y)for(unsigned x=0;x<3;++x)
        q[y*3+x]={l+(r-l)*x/2.,t+(b-t)*y/2.,z};
    return q;
}
int main() {
    OcclusionAuditGrid grid;
    const auto wall=rect(8,8,112,60,.2);
    const auto far=rect(20,20,100,48,.6);
    grid.clear();grid.buildHierarchy();
    assert(!grid.hidden(far));
    assert(OcclusionAuditGrid::winding(wall)==1);
    assert(!grid.rasterize(wall,-1));
    assert(grid.rasterize(wall,1));grid.buildHierarchy();
    assert(grid.coveredCells()>0 && grid.coveredTiles()>0);
    assert(grid.hidden(far));
    const auto coverage=grid.coverageMap();
    assert(coverage.back()=='\0');
    assert(std::count(coverage.begin(),coverage.end(),'F')==grid.coveredTiles());
    assert(std::count(coverage.begin(),coverage.end(),'p')>0);
    assert(std::count(coverage.begin(),coverage.end(),'.')>0);
    OcclusionAuditGrid::TileMap targets{};
    targets.fill('.');targets.back()='\0';
    OcclusionAuditGrid::markHiddenTiles(far,targets);
    assert(targets.back()=='\0');
    assert(targets[2*OcclusionAuditGrid::tilesX+2]=='X');
    assert(targets[0]=='.');
    assert(!grid.hidden(rect(20,20,100,48,.1)));
    assert(!grid.hidden(rect(20,20,100,48,.2)));
    assert(!grid.hidden(rect(20,20,100,48,.2001)));
    assert(!grid.hidden(rect(7,20,100,48,.6)));
    assert(!grid.hidden(rect(115,20,119,48,.6)));
    assert(!grid.hidden(rect(20,20,100,48,1.1)));
    assert(!grid.hidden(rect(20,20,100,48,-.1)));
    auto invalid=far;invalid[4].x=std::numeric_limits<double>::quiet_NaN();
    assert(!grid.hidden(invalid));assert(OcclusionAuditGrid::winding(invalid)==0);
    auto folded=wall;folded[4].x=120;
    assert(OcclusionAuditGrid::winding(folded)==0);
    assert(!grid.rasterize(folded,1));
    assert(OcclusionAuditGrid::winding(rect(8,8,8,60,.2))==0);
    grid.clear();
    const auto opposite=rect(112,8,8,60,.2);
    assert(OcclusionAuditGrid::winding(opposite)==-1);
    assert(grid.rasterize(opposite,-1));grid.buildHierarchy();
    assert(grid.hidden(far));
    grid.clear();
    // Two separate surfaces cover a region but leave a true gap.
    assert(grid.rasterize(rect(0,0,59,68,.2),1));
    assert(grid.rasterize(rect(61,0,120,68,.2),1));grid.buildHierarchy();
    assert(!grid.hidden(far));
    assert(grid.hidden(rect(10,10,30,30,.6)));
    // Add a closer surface overlapping both sides of the gap.
    assert(grid.rasterize(rect(55,0,65,68,.3),1));grid.buildHierarchy();
    assert(grid.hidden(far));
    assert(!grid.hidden(rect(20,20,100,48,.25)));
    // A far corner of the occluder deliberately weakens the entire depth bound.
    grid.clear();auto tilted=wall;tilted[8].z=.7;
    assert(grid.rasterize(tilted,1));grid.buildHierarchy();
    assert(!grid.hidden(far));assert(grid.hidden(rect(20,20,100,48,.8)));
    // Uncertain budget exhaustion fails open.
    grid.clear();auto full=rect(-10,-10,130,78,.2);
    while(!grid.exhausted())grid.rasterize(full,1);
    assert(grid.tested()==OcclusionAuditGrid::budget);
    grid.buildHierarchy();assert(!grid.hidden(far));
    grid.clear();grid.buildHierarchy();assert(!grid.exhausted());assert(!grid.hidden(far));
    std::puts("native occlusion audit grid PASS");
}
