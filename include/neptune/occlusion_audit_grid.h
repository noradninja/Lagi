#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>
#include "neptune/subdivision_topology.h"

namespace neptune {
// Diagnostic only: normalized GPU depth and NDC mapped to an audit grid.
// No claim of equivalence to GPU clipping, subpixel coverage or winding.
struct OcclusionPoint { double x=0,y=0,z=0; };
using OcclusionQuad=std::array<OcclusionPoint,9>;

class OcclusionAuditGrid {
public:
    static constexpr int width=120,height=68,tileSize=8;
    static constexpr int tilesX=(width+tileSize-1)/tileSize;
    static constexpr int tilesY=(height+tileSize-1)/tileSize;
    static constexpr double guard=0.25,depthGuard=0.0001;
    static constexpr unsigned budget=2000000;
private:
    std::array<float,width*height> depth_{};
    std::array<float,tilesX*tilesY> tiles_{};
    unsigned tested_=0;
    bool exhausted_=false;
    static double edge(const OcclusionPoint& a,const OcclusionPoint& b,double x,double y) {
        return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
    }
    static bool valid(const OcclusionPoint& p) {
        return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&
            std::abs(p.x)<1.e6&&std::abs(p.y)<1.e6&&p.z>=0&&p.z<=1;
    }
    static int lower(double x,int limit) {
        return int(std::floor(std::clamp(x,0.,double(limit))));
    }
    static int upper(double x,int limit) {
        return int(std::ceil(std::clamp(x,0.,double(limit))));
    }
    bool spend() {
        if(tested_>=budget) {exhausted_=true;return false;}
        ++tested_;return true;
    }
public:
    void clear() {
        depth_.fill(std::numeric_limits<float>::infinity());
        tiles_.fill(std::numeric_limits<float>::infinity());
        tested_=0;exhausted_=false;
    }
    // Retain complete depth/coverage, but start a new query budget.
    void restartQueries() {tested_=0;exhausted_=false;}
    unsigned tested() const {return tested_;}
    bool exhausted() const {return exhausted_;}
    bool sameCoverage(const OcclusionAuditGrid& other) const {
        return depth_==other.depth_ && tiles_==other.tiles_;
    }
    unsigned coveredCells() const {
        unsigned n=0;for(auto z:depth_)n+=std::isfinite(z);return n;
    }
    unsigned coveredTiles() const {
        unsigned n=0;for(auto z:tiles_)n+=std::isfinite(z);return n;
    }
    // Accept only convex projected boundaries and consistently oriented
    // actual subdivision triangles. Reject degenerate/folded projections.
    static int winding(const OcclusionQuad& q) {
        for(const auto& p:q)if(!valid(p))return 0;
        constexpr unsigned boundary[]={0,2,8,6};
        const auto a=edge(q[0],q[2],q[8].x,q[8].y);
        if(std::abs(a)<1.e-8)return 0;
        const int sign=a>0?1:-1;
        for(unsigned i=0;i<4;++i) {
            const auto& p=q[boundary[i]];
            const auto& n=q[boundary[(i+1)%4]];
            const auto& t=q[boundary[(i+2)%4]];
            if(sign*edge(p,n,t.x,t.y)<=1.e-8)return 0;
            // All actual grid points must lie inside the convex hull.
            for(const auto& v:q)
                if(sign*edge(p,n,v.x,v.y)<-1.e-7)return 0;
        }
        for(unsigned i=0;i<kSubdivisionIndicesPerQuad;i+=3) {
            const auto& p=q[kSubdivisionGridTriangles[i]];
            const auto& n=q[kSubdivisionGridTriangles[i+1]];
            const auto& t=q[kSubdivisionGridTriangles[i+2]];
            if(sign*edge(p,n,t.x,t.y)<=1.e-8)return 0;
        }
        return sign;
    }
    // A cell is covered only if its entire expanded rectangle fits in a
    // single convex occluder. No center-sample or mixed partial coverage.
    // Use the farthest vertex depth of the entire grid, rounded outward.
    bool rasterize(const OcclusionQuad& q,int sign,bool tiled=false) {
        if(!sign || winding(q)!=sign)return false;
        constexpr unsigned boundary[]={0,2,8,6};
        double lx=q[0].x,hx=lx,ly=q[0].y,hy=ly,z=0;
        for(const auto& p:q) {
            lx=std::min(lx,p.x);hx=std::max(hx,p.x);
            ly=std::min(ly,p.y);hy=std::max(hy,p.y);z=std::max(z,p.z);
        }
        const float far=std::nextafter(float(z+depthGuard),
            std::numeric_limits<float>::infinity());
        bool wrote=false;
        if(tiled) {
            // For each edge, its signed value is affine over cell origins.
            // The extrema over a block are attained at opposite corners.
            // Use the same expanded-cell rule as the reference; uncertain
            // blocks fall through to that exact cell test. Extra slack
            // keeps near-edge rounding from being promoted to coverage.
            const int x0=lower(lx,width),x1=upper(hx,width);
            const int y0=lower(ly,height),y1=upper(hy,height);
            for(int by=y0;by<y1;by+=tileSize)
                for(int bx=x0;bx<x1;bx+=tileSize) {
                    const int ex=std::min(bx+tileSize,x1)-1;
                    const int ey=std::min(by+tileSize,y1)-1;
                    bool full=true,outside=false;
                    for(unsigned i=0;i<4;++i) {
                        const auto& a=q[boundary[i]];
                        const auto& b=q[boundary[(i+1)%4]];
                        const double dx=sign*(b.x-a.x),dy=sign*(b.y-a.y);
                        const double ox=dy>0?1+guard:-guard;
                        const double oy=dx>0?-guard:1+guard;
                        const double lo=sign*edge(a,b,(dy>0?ex:bx)+ox,
                            (dx>0?by:ey)+oy);
                        const double hi=sign*edge(a,b,(dy>0?bx:ex)+ox,
                            (dx>0?ey:by)+oy);
                        constexpr double slack=1.e-3;
                        if(hi<1.e-7-slack){outside=true;break;}
                        full&=lo>1.e-7+slack;
                    }
                    if(!spend())return wrote;
                    if(outside)continue;
                    for(int y=by;y<=ey;++y)for(int x=bx;x<=ex;++x) {
                        bool inside=full;
                        if(!full) {
                            if(!spend())return wrote;
                            inside=true;
                            for(unsigned i=0;i<4&&inside;++i) {
                                const auto& a=q[boundary[i]];
                                const auto& b=q[boundary[(i+1)%4]];
                                const double dx=sign*(b.x-a.x),dy=sign*(b.y-a.y);
                                inside=sign*edge(a,b,dy>0?x+1+guard:x-guard,
                                    dx>0?y-guard:y+1+guard)>1.e-7;
                            }
                        }
                        if(inside) {
                            auto& d=depth_[y*width+x];d=std::min(d,far);wrote=true;
                        }
                    }
                }
            return wrote;
        }
        for(int y=lower(ly,height);y<upper(hy,height);++y)
            for(int x=lower(lx,width);x<upper(hx,width);++x) {
                if(!spend())return wrote;
                bool inside=true;
                for(unsigned i=0;i<4&&inside;++i) {
                    const auto& a=q[boundary[i]];
                    const auto& b=q[boundary[(i+1)%4]];
                    // Minimum signed edge value over expanded rectangle.
                    const double dx=sign*(b.x-a.x),dy=sign*(b.y-a.y);
                    const double sx=dy>0?x+1+guard:x-guard;
                    const double sy=dx>0?y-guard:y+1+guard;
                    inside=sign*edge(a,b,sx,sy)>1.e-7;
                }
                if(inside) {
                    auto& d=depth_[y*width+x];d=std::min(d,far);wrote=true;
                }
            }
        return wrote;
    }
    void buildHierarchy() {
        for(int ty=0;ty<tilesY;++ty)for(int tx=0;tx<tilesX;++tx) {
            float far=0;
            for(int y=ty*tileSize;y<std::min(height,(ty+1)*tileSize);++y)
                for(int x=tx*tileSize;x<std::min(width,(tx+1)*tileSize);++x)
                    far=std::max(far,depth_[y*width+x]);
            tiles_[ty*tilesX+tx]=far;
        }
    }
    static constexpr std::size_t tileMapSize=tilesX*tilesY;
    using TileMap=std::array<char,tileMapSize+1>;
    // Compact row-major diagnostic map; no GPU readback or new render mode.
    // '.' uncovered, 'p' partial, 'F' all cells covered.
    TileMap coverageMap() const {
        TileMap out{};
        for(int ty=0;ty<tilesY;++ty)for(int tx=0;tx<tilesX;++tx) {
            unsigned covered=0,total=0;
            for(int y=ty*tileSize;y<std::min(height,(ty+1)*tileSize);++y)
                for(int x=tx*tileSize;x<std::min(width,(tx+1)*tileSize);++x) {
                    ++total;
                    covered+=unsigned(std::isfinite(depth_[y*width+x]));
                }
            out[ty*tilesX+tx]=!covered?'.':covered==total?'F':'p';
        }
        return out;
    }
    // Called only for a successful hidden() query. Record its enclosing
    // tile rectangle, not an exact pixel mask.
    static void markHiddenTiles(const OcclusionQuad& q,TileMap& out) {
        double lx=q[0].x,hx=lx,ly=q[0].y,hy=ly;
        for(const auto& p:q) {
            if(!valid(p))return;
            lx=std::min(lx,p.x);hx=std::max(hx,p.x);
            ly=std::min(ly,p.y);hy=std::max(hy,p.y);
        }
        const int x0=lower(lx-guard,width),x1=upper(hx+guard,width);
        const int y0=lower(ly-guard,height),y1=upper(hy+guard,height);
        if(x0>=x1||y0>=y1)return;
        for(int ty=y0/tileSize;ty<=(y1-1)/tileSize;++ty)
            for(int tx=x0/tileSize;tx<=(x1-1)/tileSize;++tx)
                out[ty*tilesX+tx]='X';
    }
    // Enclose all nine vertices and round the candidate rectangle outward.
    // Uncovered cells, ties, invalid depth, or exhausted work budget retain.
    bool hidden(const OcclusionQuad& q) {
        if(exhausted_)return false;
        double lx=q[0].x,hx=lx,ly=q[0].y,hy=ly,z=1;
        for(const auto& p:q) {
            if(!valid(p))return false;
            lx=std::min(lx,p.x);hx=std::max(hx,p.x);
            ly=std::min(ly,p.y);hy=std::max(hy,p.y);z=std::min(z,p.z);
        }
        const double near=z-depthGuard;
        const int x0=lower(lx-guard,width),x1=upper(hx+guard,width);
        const int y0=lower(ly-guard,height),y1=upper(hy+guard,height);
        if(x0>=x1||y0>=y1)return false;
        for(int ty=y0/tileSize;ty<=(y1-1)/tileSize;++ty)
            for(int tx=x0/tileSize;tx<=(x1-1)/tileSize;++tx) {
                if(!spend())return false;
                if(tiles_[ty*tilesX+tx]<near)continue;
                for(int y=std::max(y0,ty*tileSize);y<std::min(y1,(ty+1)*tileSize);++y)
                    for(int x=std::max(x0,tx*tileSize);x<std::min(x1,(tx+1)*tileSize);++x) {
                        if(!spend()||!(depth_[y*width+x]<near))return false;
                    }
            }
        return true;
    }
};
} // namespace neptune
