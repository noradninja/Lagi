#include "lagi/native_vdp1_command_boundary.h"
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
    assert(l(0x06030be0)==0x0604bca4);
    assert(w(0x0603091a)==0x80b2 && w(0x0603091c)==0x80b4 && w(0x0603091e)==0x80b5);
    assert(w(0x06030b42)==0x8442 && w(0x06030b44)==0x6603);
    assert(w(0x06030b68)==0x8444 && w(0x06030b72)==0x8044);
    assert(l(0x06030bec)==0x25d00002);
    assert(w(0x06030b76)==0xe101 && w(0x06030b78)==0xe203);
    assert(w(0x06030b7a)==0x261a && w(0x06030b7c)==0x2321 && w(0x06030b80)==0x8042);
    assert(w(0x06030b82)==0x6463 && w(0x06030b84)==0x4408);
    assert(w(0x06030b8a)==0x334c && w(0x06030b90)==0x2e22 && w(0x06030b98)==0x2522);
    assert(w(0x06030ba4)==0x1e24 && w(0x06030bac)==0x1524);
    // Both bytes control erase and skip; only +4 controls the selector.
    // Planning is pure: a rejected publication must not consume the request.
    for(unsigned bank=0;bank<2;++bank)for(unsigned a=0;a<256;++a)for(unsigned r=0;r<256;++r) {
        auto p=lagi::planVdp1CommandBoundary(bank,a,r);
        assert(p.valid && p.previousCommandList==bank);
        assert(p.nextCommandList==(bank^(a==0?1u:0u)));
        assert(p.control.eraseDuringVblank==(!a&&!r));
        assert(p.control.skipBackgroundPolygon==bool(a||r));
        assert(p.control.swapFramebuffer==!a);
    }
    for(unsigned bank=2;bank<256;++bank)assert(!lagi::planVdp1CommandBoundary(bank,0,0).valid);
    std::puts("PASS original command-selector opcodes, 131072 valid boundary combinations, 254 invalid selectors");
}
