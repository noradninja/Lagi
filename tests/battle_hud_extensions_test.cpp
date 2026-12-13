#include "lagi_battle_hud_art.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

struct Command {
    std::uint16_t cmdCtrl=0x1000,cmdPmod=0x88,cmdColr=0,cmdSrca=0,cmdSize=0;
    std::int16_t xa=0,ya=0;
};
int main(int argc,char** argv) {
    if(argc!=2)return 2;
    std::ifstream in(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> cgb((std::istreambuf_iterator<char>(in)),{});
    assert(!cgb.empty());
    assert(!lagi::battle_hud_art::select(0) && !lagi::battle_hud_art::select(3));
    for(unsigned kind:{1u,2u}) {
        const auto& e=*lagi::battle_hud_art::select(kind);
        const unsigned offset=e.relativeSource*8u;
        assert(offset+e.originalBytes()<=cgb.size());
        assert(e.matchesOriginal(cgb.data()+offset));
        auto changed=cgb;
        changed[offset+e.originalBytes()-1]^=1;
        assert(!e.matchesOriginal(changed.data()+offset));
        Command c;
        c.cmdSrca=0x4000+e.relativeSource;c.cmdColr=0x4000+0x2ED0;
        c.cmdSize=e.originalSize;c.xa=-176;c.ya=-110;
        assert(e.accepts(c));
        auto wrong=c;wrong.cmdColr++;assert(!e.accepts(wrong));
        wrong=c;wrong.cmdPmod=0x80;assert(!e.accepts(wrong));
        wrong=c;wrong.cmdSize=0x77F;assert(!e.accepts(wrong));
        auto placed=c;e.place(placed);
        assert(placed.xa==-240 && placed.ya==-110+e.dy);
        assert(placed.cmdSize==e.size && placed.cmdColr==c.cmdColr &&
               placed.cmdSrca==c.cmdSrca && placed.cmdPmod==c.cmdPmod);
        assert(placed.xa-e.dx==c.xa && placed.ya-e.dy==c.ya);
        assert(placed.xa < -176.0*(16.0/9.0)/(4.0/3.0));
    }
    std::puts("PASS approved HUD art, exact disc source pixels, descriptor guards and placement");
}
