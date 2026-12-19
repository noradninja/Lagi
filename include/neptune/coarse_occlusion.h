#pragma once
#include "neptune/occlusion_audit_grid.h"

namespace neptune::coarse {
using Grid=OcclusionAuditGrid;
struct Box {
    float lo[3]{},hi[3]{};
    bool initialized=false,valid=true;
    void add(float x,float y,float z) {
        const float v[]={x,y,z};
        for(int k=0;k<3;++k) {
            if(!std::isfinite(v[k])) {valid=false;return;}
            if(!initialized)lo[k]=hi[k]=v[k];
            else {lo[k]=std::min(lo[k],v[k]);hi[k]=std::max(hi[k],v[k]);}
        }
        initialized=true;
    }
    // A positive denominator over the entire box puts every projected
    // interior point inside the hull of its eight projected corners.
    // Use the nearest depth for the entire enclosing rectangle.
    bool project(const float* m,OcclusionQuad& out) const {
        if(!initialized || !valid)return false;
        double lx=Grid::width,hx=0,ly=Grid::height,hy=0,nearZ=1;
        for(int i=0;i<8;++i) {
            const double x=(i&1?hi:lo)[0],y=(i&2?hi:lo)[1],z=(i&4?hi:lo)[2];
            const auto clip=[&](int k){return x*m[k]+y*m[k+4]+z*m[k+8]+m[k+12];};
            const double w=clip(3),cz=clip(2);
            if(!std::isfinite(w)||w<=1.e-5||!(cz>0 && cz<w))return false;
            const double u=(.5+.5*clip(0)/w)*Grid::width;
            const double v=(.5-.5*clip(1)/w)*Grid::height;
            if(!(u>0 && u<Grid::width && v>0 && v<Grid::height))return false;
            lx=std::min(lx,u);hx=std::max(hx,u);
            ly=std::min(ly,v);hy=std::max(hy,v);
            nearZ=std::min(nearZ,cz/w);
        }
        // hidden() consumes only extrema. Retain the grid's outward guard.
        out.fill({lx,ly,nearZ});
        out[8]={hx,hy,nearZ};
        return true;
    }
};

// Fixed storage, stable tie break in source order. No per-scene heuristics.
struct Selection {
    static constexpr unsigned limit=12;
    struct Item { double score; std::size_t polygon; };
    std::array<Item,limit> items{};
    unsigned size=0;
    void offer(double score,std::size_t p) {
        if(!std::isfinite(score)||score<1)return;
        unsigned at=size;
        while(at && items[at-1].score<score)--at;
        if(at>=limit)return;
        if(size<limit)++size;
        for(unsigned i=size-1;i>at;--i)items[i]=items[i-1];
        items[at]={score,p};
    }
};
} // namespace neptune::coarse
