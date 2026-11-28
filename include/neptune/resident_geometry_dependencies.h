#pragma once
#include "neptune/subdivision_streams.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace neptune {
// Exact input bits for one canonical midpoint grid. Material identity and
// palette are not baked; resolved texture dimensions and Saturn flip are.
struct ResidentQuadDependency {
    std::array<float,12> xyz{};
    unsigned width=0,height=0,flip=0;
    bool operator==(const ResidentQuadDependency& b) const noexcept {
        return width==b.width && height==b.height && flip==b.flip &&
            std::memcmp(xyz.data(),b.xyz.data(),sizeof(float)*xyz.size())==0;
    }
};
using ResidentGeometryDependencies=std::vector<ResidentQuadDependency>;

// Materialize only XYZ from the canonical CPU-side inputs. UV and the
// independent shade stream must remain untouched on fallback.
template<class Fill>
void restoreSubdivisionXYZ(SubdivisionGeometryVertex* destination,
    const std::array<float,12>& corners,Fill fill)
{
    float x[9],y[9],z[9];
    fill(corners[0],corners[3],corners[6],corners[9],x);
    fill(corners[1],corners[4],corners[7],corners[10],y);
    fill(corners[2],corners[5],corners[8],corners[11],z);
    for(unsigned i=0;i<9;++i) {
        destination[i].x=x[i];destination[i].y=y[i];destination[i].z=z[i];
    }
}

// Independently reconstruct the bytes when certifying a resident allocation.
// Use the renderer's canonical midpoint function, not approximate arithmetic.
template<class Fill>
bool verifyResidentDependencies(const ResidentGeometryDependencies& deps,
    const SubdivisionGeometryVertex* resident,std::size_t bytes,Fill fill)
{
    if(!resident || deps.empty() ||
        bytes/sizeof(SubdivisionGeometryVertex)/9u!=deps.size() ||
        bytes%(9u*sizeof(SubdivisionGeometryVertex))) return false;
    for(std::size_t p=0;p<deps.size();++p) {
        const auto& d=deps[p];
        if(!d.width || !d.height || d.flip>3u) return false;
        float x[9],y[9],z[9],u[9],v[9];
        fill(d.xyz[0],d.xyz[3],d.xyz[6],d.xyz[9],x);
        fill(d.xyz[1],d.xyz[4],d.xyz[7],d.xyz[10],y);
        fill(d.xyz[2],d.xyz[5],d.xyz[8],d.xyz[11],z);
        const float u0=0.5f/static_cast<float>(d.width);
        const float v0=0.5f/static_cast<float>(d.height);
        const float u1=(static_cast<float>(d.width)-0.5f)/static_cast<float>(d.width);
        const float v1=(static_cast<float>(d.height)-0.5f)/static_cast<float>(d.height);
        const float uv[4][2]={{u0,v0},{u1,v0},{u1,v1},{u0,v1}};
        static constexpr unsigned order[4][4]={{0,1,2,3},{1,0,3,2},{3,2,1,0},{2,3,0,1}};
        const auto& o=order[d.flip];
        fill(uv[o[0]][0],uv[o[1]][0],uv[o[2]][0],uv[o[3]][0],u);
        fill(uv[o[0]][1],uv[o[1]][1],uv[o[2]][1],uv[o[3]][1],v);
        for(unsigned i=0;i<9;++i) {
            const SubdivisionGeometryVertex expected{x[i],y[i],z[i],u[i],v[i]};
            if(std::memcmp(&expected,resident+p*9u+i,sizeof(expected)))return false;
        }
    }
    return true;
}
} // namespace neptune
