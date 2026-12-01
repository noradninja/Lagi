#include "lagi/garil_gigralyph_initial_motion.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==4);
    auto load=[](const char* path){std::ifstream f(path,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};
    const auto prg=load(argv[1]),common=load(argv[2]),bundle=load(argv[3]);
    auto word=[](const auto& b,unsigned p){return unsigned(b.at(p))*256+b.at(p+1);};
    auto lng=[&](const auto& b,unsigned p){return word(b,p)*65536u+word(b,p+2);};
    auto w=[&](unsigned ea){return word(prg,ea-0x06054000);};
    auto l=[&](unsigned ea){return lng(prg,ea-0x06054000);};
    assert(l(0x0605B058)==0xffc00000 && w(0x0605B03C)==0xd8 && w(0x0605B03E)==0x29c);
    assert(w(0x0605AFBE)==0x70f8 && l(0x0605B05C)==0x06059DEC);
    assert(w(0x06059FBE)==0x28f && w(0x06059FC0)==0x3333);
    assert(l(0x06058764)==0x17000 && l(0x0605876C)==0x08000000 && w(0x06058754)==600);
    auto root=lng(bundle,0x584);
    assert(lng(bundle,root)==0 && lng(bundle,root+4)==0 && lng(bundle,root+8)==0);
    assert(word(common,0x185a)==0 && word(common,0x185c)==1000 && word(common,0x1854)==800);
    assert(l(0x0605B064)==0x060B08A4 && l(0x06059A9C)==0x060AFDDC);
    const std::array<unsigned,4> speed{0x32000,0x50000,0x46000,0x50000},altitude{0x46000,0x50000,0x23000,0x50000};
    for(unsigned q=0;q<4;++q){assert(l(0x060B08B4+4*q)==speed[q]);assert(l(0x060AFDDC+4*q)==altitude[q]);}
    using V=lagi::GigralyphVec;
    const V center{0x1234,0x5678,0x9abc};
    lagi::GigralyphInitialMotion large;
    lagi::stepGigralyphInitialMotion(large,center,V{});
    assert((large.velocity==V{0,33537,-33536}));
    assert((large.local==V{0,-0x400000+33537,-33536}));
    assert((large.world==V{center[0],center[1]+large.local[1],center[2]+large.local[2]}));
    assert(large.anchor==large.world);
    const auto small=lagi::initialGigraMotion(center);
    assert((small.world==V{center[0],center[1]+0x17000,center[2]}));
    assert((small.rotation==V{0,0x08000000,0}));
}
