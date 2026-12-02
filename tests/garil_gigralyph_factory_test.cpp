#include "lagi/garil_gigralyph_factory.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
    auto word=[&](unsigned a){auto i=a-0x06054000;return unsigned(p.at(i))*256+p.at(i+1);};
    auto lng=[&](unsigned a){return word(a)*65536u+word(a+2);};
    assert(word(0x06054082)==0x1f51 && word(0x06054084)==0x2f60);
    assert(word(0x060540aa)==0xe064 && word(0x060540ac)==0x0e36);
    assert(word(0x060540b2)==0xe018 && word(0x060540b4)==0x0e24);
    assert(lng(0x060AEECC)==0x060629fc); // independent arena factory
    assert(lagi::gigralyphFactoryArgumentsValid(0,0,lng));
    assert(!lagi::gigralyphFactoryArgumentsValid(0,1,lng)); // mask is not index
    assert(!lagi::gigralyphFactoryArgumentsValid(1,0,lng));
    assert(!lagi::gigralyphFactoryArgumentsValid(0xffffffff,0,lng));
    for(unsigned corrupt:{0x060AEEC4u,0x060AEDC8u,0x060AEDCCu,0x060AEDD0u,0x060AEDD4u})
        assert(!lagi::gigralyphFactoryArgumentsValid(0,0,[&](unsigned ea){return lng(ea)^(ea==corrupt?1u:0u);}));
}
