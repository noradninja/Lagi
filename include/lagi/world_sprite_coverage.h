#pragma once
#include <array>
#include <cmath>

namespace lagi {
// Screen-clipped area of the two submitted triangles. This is a geometry
// estimate before depth tests, texture transparency, mesh or sample rules.
struct SpriteCoveragePoint {double x,y;};
inline double clippedSpriteTriangleArea(SpriteCoveragePoint a,SpriteCoveragePoint b,
    SpriteCoveragePoint c) {
    std::array<SpriteCoveragePoint,8> poly{},next{};
    poly[0]=a;poly[1]=b;poly[2]=c;
    unsigned count=3;
    for(unsigned edge=0;edge<4&&count;++edge) {
        const auto distance=[edge](SpriteCoveragePoint p){
            switch(edge){case 0:return p.x+1;case 1:return 1-p.x;
                case 2:return p.y+1;default:return 1-p.y;}
        };
        unsigned n=0;
        auto p=poly[count-1];double dp=distance(p);
        for(unsigned j=0;j<count;++j) {
            const auto q=poly[j];const double dq=distance(q);
            if((dp>=0)!=(dq>=0)) {
                const double t=dp/(dp-dq);
                next[n++]={p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t};
            }
            if(dq>=0)next[n++]=q;
            p=q;dp=dq;
        }
        poly=next;count=n;
    }
    if(count<3)return 0;
    double cross=0;
    for(unsigned i=0;i<count;++i) {
        const auto p=poly[i],q=poly[(i+1)%count];
        cross+=p.x*q.y-p.y*q.x;
    }
    return std::abs(cross)*0.5;
}
inline double worldSpriteCoveragePixels(const float (&pos)[4][2],unsigned width,unsigned height) {
    SpriteCoveragePoint p[4]{};
    for(unsigned i=0;i<4;++i) {
        if(!std::isfinite(pos[i][0])||!std::isfinite(pos[i][1]))return 0;
        p[i]={pos[i][0],pos[i][1]};
    }
    return (clippedSpriteTriangleArea(p[0],p[1],p[2])+
            clippedSpriteTriangleArea(p[0],p[2],p[3]))*double(width)*double(height)/4;
}
} // namespace lagi
