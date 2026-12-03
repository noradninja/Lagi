#include "lagi/native_vdp1_frame_control.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>

int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){const auto i=a-0x06006000;return unsigned(b.at(i))*256+b.at(i+1);};
    // TVMR erase OR gate, CMDCTRL skip/restore, independent FBCR swap gate.
    assert(w(0x06030bf6)==0x8445 && w(0x06030bfa)==0x8444);
    assert(w(0x06030bfc)==0x230b && w(0x06030c00)==0x8b03);
    assert(w(0x06030c06)==0xcb08 && w(0x06030c08)==0x2301);
    assert(w(0x06030b46)==0x8445 && w(0x06030b4a)==0x8444);
    assert(w(0x06030b4c)==0x230b && w(0x06030b50)==0x8d07);
    assert(w(0x06030b58)==0x8045 && w(0x06030b5c)==0x2321);
    assert(w(0x06030b62)==0xe304 && w(0x06030b66)==0x2131);
    assert(w(0x06030b68)==0x8444 && w(0x06030b72)==0x8044);
    assert(w(0x06030b7a)==0x261a && w(0x06030b7c)==0x2321);
    assert(w(0x06030b80)==0x8042 && w(0x06030bba)==0x4004);
    for(unsigned a=0;a<256;++a)for(unsigned r=0;r<256;++r) {
        auto c=lagi::decodeVdp1FrameControl(static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(r));
        assert(c.eraseDuringVblank==(!a && !r));
        assert(c.skipBackgroundPolygon==bool(a || r));
        assert(c.swapFramebuffer==!a);
    }
    using History=lagi::NativeVdp1History;
    History h;History::Ticket t,u,old;
    assert(!h.begin(0,1,0,true,t));
    assert(!h.begin(1,0,0,true,t));
    assert(!h.begin(1,1,2,true,t));
    assert(h.begin(1,1,0,true,t) && !t.preserve);
    assert(!h.begin(1,2,1,true,u));
    old=t;assert(h.finish(t,true));
    assert(!h.finish(old,true));
    assert(!h.begin(1,1,0,true,u));
    assert(h.begin(1,2,1,true,t) && !t.preserve);
    assert(h.finish(t,true));
    assert(h.begin(1,3,0,true,t) && t.preserve);
    old=t;assert(h.finish(t,false));
    assert(h.begin(1,3,0,true,t) && !t.preserve);
    assert(!h.finish(old,true));
    u=t;u.bank=1;assert(!h.finish(u,true));
    assert(h.finish(t,true));
    assert(h.begin(1,4,1,false,t) && !t.preserve);
    assert(h.finish(t,true));
    // Same-bank selection is explicit; no forced host display-buffer XOR.
    assert(h.begin(1,5,1,true,t) && t.preserve);
    assert(h.finish(t,true));
    assert(h.begin(1,7,0,true,t) && !t.preserve);
    assert(h.finish(t,true));
    assert(h.begin(1,8,1,true,t) && !t.preserve);
    assert(h.finish(t,true));
    assert(h.begin(2,9,0,true,t) && !t.preserve);
    assert(h.finish(t,true));
    assert(h.begin(2,10,0,true,t) && t.preserve);
    old=t;h.reset();assert(!h.finish(old,true));
    assert(h.begin(2,10,0,true,t) && !t.preserve);
    assert(!h.finish(old,true));assert(h.finish(t,true));
}
