#include "lagi/vdp1_local_origin.h"
#include <cassert>
#include <cstdio>

struct Command {
    std::uint16_t cmdCtrl = 0, cmdSize = 0x020A;
    std::int16_t xa=-8, ya=-5, xb=12, yb=13, xc=20, yc=21, xd=30, yd=31;
    bool leftEdgeAnchored=false;
    std::int16_t leftEdgeOrigin=-176;
};
int main() {
    for (unsigned type=0;type<16;++type) {
        Command c; c.cmdCtrl=static_cast<std::uint16_t>(type);
        lagi::Vdp1LocalOrigin{}.normalize(c);
        assert(c.xa==-8 && c.ya==-5 && c.xb==12 && c.yb==13);
        assert(c.xc==20 && c.yc==21 && c.xd==30 && c.yd==31);
        lagi::Vdp1LocalOrigin{120,100}.normalize(c);
        assert(c.cmdSize==0x020A);
        assert(c.xa==(type<=6?-64:-8) && c.ya==(type<=6?-17:-5));
        assert(c.xb==((type>=2&&type<=6)?-44:12));
        assert(c.yb==((type>=2&&type<=6)?1:13));
        assert(c.xc==((type>=1&&type<=5)?-36:20));
        assert(c.yc==((type>=1&&type<=5)?9:21));
        assert(c.xd==((type>=2&&type<=5)?-26:30));
        assert(c.yd==((type>=2&&type<=5)?19:31));
    }
    Command zoom; zoom.cmdCtrl=0x0501;
    lagi::Vdp1LocalOrigin{120,112}.normalize(zoom);
    assert(zoom.xa==-64 && zoom.xb==12 && zoom.xc==20);
    Command cursor; cursor.leftEdgeAnchored=true;
    lagi::Vdp1LocalOrigin{120,112}.normalize(cursor);
    assert(cursor.xa+8+176==120 && cursor.ya+5+112==112);
    assert(cursor.leftEdgeOrigin==-232 && cursor.xa-cursor.leftEdgeOrigin==168);
    puts("PASS VDP1 local origin: centered no-op, displaced cursor, coordinate roles, anchored translation");
}
