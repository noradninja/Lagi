#include "lagi/native_vdp1_field_banks.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){const auto i=a-0x06006000;return unsigned(b.at(i))*256+b.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    // Original PTMR=2, EWDR=0, EWLR=0, EWRR=58E0. The visible
    // 352x224 viewport is supplemented by a transparent bottom polygon.
    assert(l(0x06030a6c)==0x25d00004 && l(0x06030a70)==0x25d00006);
    assert(l(0x06030a74)==0x25d00008 && w(0x060308d6)==0xe202 && w(0x060308de)==0xec00);
    assert(w(0x06030900)==0x2121 && w(0x06030902)==0x7106 && w(0x06030904)==0x20c1);
    assert(w(0x0603090a)==0x23c1 && w(0x0603090e)==0x2121 && w(0x06030a44)==0x58e0);
    assert(w(0x06030a46)==0x0160 && w(0x060309ac)==0x7080 && w(0x060309b2)==0x70d0);
    assert(w(0x060309a6)==0xe56f && w(0x060309ae)==0xe449 && w(0x06030a60)==0x00af);
    assert(w(0x060309ba)==0x81e7 && w(0x060309c2)==0x2e21 && w(0x060309c6)==0x60c3);
    assert(w(0x060309c8)==0x81e3 && w(0x06030a5e)==0xff50 && w(0x060309e0)==0xe070);
    assert(w(0x060309cc)==0x81e6 && w(0x060309d0)==0x81e7 && w(0x060309d4)==0x81e8);
    assert(w(0x060309d8)==0x81e9 && w(0x060309de)==0x81ea && w(0x060309e2)==0x81eb);
    assert(w(0x060309e6)==0x81ec && w(0x060309ea)==0x81ed);
    assert((0x58e0u>>9)*8-1==351 && (0x58e0u&511)==224);
    assert(176-176==0 && 176+175==351 && 111+73==184 && 111+112==223);
    // Erase gate before manual change, plus the explicit one-shot clear.
    assert(l(0x06030d2c)==0x25d00000 && w(0x06030c06)==0xcb08);
    assert(l(0x06030bec)==0x25d00002 && w(0x06030b78)==0xe203 && w(0x06030b7c)==0x2321);
    assert(l(0x06012fc8)==0x06030bf4 && l(0x06012fd8)==0x06030b38);
    using namespace lagi;
    for(unsigned draw=0;draw<2;++draw)for(unsigned a=0;a<256;++a)for(unsigned r=0;r<256;++r) {
        const auto p=planVdp1FieldBanks(draw,a,r);
        const bool change=a==0,erase=a==0&&r==0;
        assert(p.valid && p.previousDraw==draw && p.previousDisplay==(draw^1));
        assert(p.draw==(change?(draw^1):draw) && p.display==(p.draw^1));
        assert(p.erase==(erase?(draw^1):noVdp1FieldBank));
        assert(p.clearPolygon==erase);
        if(erase)assert(p.erase==p.draw && p.erase!=p.display);
    }
    assert(!planVdp1FieldBanks(2,0,0).valid);
    auto normal=planVdp1FieldBanks(0,0,0);
    auto retained=planVdp1FieldBanks(normal.draw,0,1);
    auto held=planVdp1FieldBanks(retained.draw,1,1);
    auto resumed=planVdp1FieldBanks(held.draw,0,0);
    assert(normal.draw==1&&normal.erase==1&&normal.display==0);
    assert(retained.draw==0&&retained.erase==noVdp1FieldBank&&retained.display==1);
    assert(held.draw==0&&held.display==1&&held.erase==noVdp1FieldBank);
    assert(resumed.draw==1&&resumed.erase==1&&resumed.display==0);
    std::puts("PASS Disc 1 erase initialization, 131072 prospective field-bank plans, erase/change/hold sequence");
}
