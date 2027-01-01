#include "lagi/change_art.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace lagi::change;
Bytes readAsset(const char* name) {
    std::ifstream f(name,std::ios::binary);
    assert(f);
    return Bytes(std::istreambuf_iterator<char>(f),{});
}
int main(int argc,char**) {
    auto prg=readAsset("CHANGE.PRG"), bgMap=readAsset("CHANGE2.PNB"),
        bg=readAsset("CHANGE2.SCB"), map=readAsset("CHANGE.PNB"), text=readAsset("CHANGE.SCB");
    Frame pixels;
    assert(!decode(prg,bgMap,bg,map,{},4,pixels));
    assert(!decode(prg,bgMap,bg,map,text,7,pixels));
    for (unsigned page : {4u,1u}) {
        assert(decode(prg,bgMap,bg,map,text,page,pixels));
        unsigned whites=0;
        for (auto color : pixels) whites+=color==0xffffffffu;
        assert(whites>1000);
        if (argc>1)
            std::ofstream(page==4?"completion.rgba":"swap.rgba",std::ios::binary)
                .write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*4);
    }
}
