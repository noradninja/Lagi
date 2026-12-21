#pragma once
#include <array>
#include <cstdint>

namespace lagi {
// Azel fieldHorizon.cpp uses an eight-pixel overscan and a four-pixel
// gauge. Collect two distinct edge crossings before emitting all corners.
template<class Point, class ScreenY, class ScreenX>
bool clipFieldHorizon(std::array<Point,4>& out, int height, int dy, int dx,
                      ScreenY screenY, ScreenX screenX) {
    struct Hit { int x,y,ox,oy; };
    Hit hits[2]{};
    unsigned count=0;
    auto accept=[&](Hit h) {
        if (count==2 || (count && hits[0].x==h.x && hits[0].y==h.y)) return;
        hits[count++]=h;
    };
    const int top=height+8;
    if (dy) {
        for (int x : {-184,184}) {
            const int y=screenY(x+176);
            if (y>=-top && y<=top) accept({x,y,0,2});
        }
    }
    if (dx && count<2) {
        const int offset=(dx<0)==(dy<0)?-2:2;
        for (int y : {top,-top}) {
            const int x=screenX(height-y);
            if (x>=-184 && x<=184) accept({x,y,offset,0});
        }
    }
    if (count!=2) return false;
    for (unsigned i=0;i<2;++i) {
        const auto& h=hits[i];
        out[i][0]=std::int16_t(h.x+h.ox);
        out[i][1]=std::int16_t(h.y+h.oy);
        out[3-i][0]=std::int16_t(h.x-h.ox);
        out[3-i][1]=std::int16_t(h.y-h.oy);
    }
    return true;
}
} // namespace lagi
