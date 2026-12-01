#include "lagi/garil_pgoraias_auxiliary.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <limits>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});
    auto byte=[&](std::uint32_t ea){return std::uint32_t(bytes.at(ea-0x06054000));};
    auto word=[&](std::uint32_t ea){return (byte(ea)<<8)|byte(ea+1);};
    auto lng=[&](std::uint32_t ea){return (word(ea)<<16)|word(ea+2);};
    assert(lng(0x060ADE78)==0x06058B68 && lng(0x060ADE9C)==0x06058B68);
    assert(lng(0x060ADD9C)==0 && lng(0x060ADDA0)==0x0605898C);
    assert(lng(0x060ADDA4)==0x06058AC8 && lng(0x060ADDA8)==0x060A3C88);
    assert(lng(0x06058C10)==0x060ADD9C && word(0x06058BEE)==0x0180);
    assert(lng(0x060AD87C)==0x060AD83C && lng(0x060AD880)==1);
    assert(lng(0x060AD88C)==0x060AD850 && lng(0x060AD890)==1);
    assert(word(0x06058AA0)==0x333 && word(0x06058AA2)==0xfe67);
    assert(word(0x06058AA4)==0x1000 && word(0x06058AA6)==0x2000);
    assert(word(0x06058AA8)==0xfff && word(0x06058AAA)==0xf801);
    assert(lng(0x06058AB8)==0xc000 && lng(0x06058ABC)==0x060B056C);
    assert(word(0x06058BE8)==0x4ccc && word(0x06058BEA)==0x1999);
    assert(lng(0x06058C04)==0x10000 && lng(0x06058C08)==0x9999);
    using Vec=lagi::PgoraiasAuxiliaryPosition;
    unsigned i=0;
    const std::array<std::uint32_t,5> values{0x333,0,2,255,4095};
    auto a=lagi::stepPgoraiasAuxiliary(Vec{10000,5000,-10000},Vec{20000,7000,30000},Vec{-20000,9000,-30000},[&](){return values.at(i++);});
    assert(i==5 && a.emit);
    assert((a.body==Vec{10000+0x19a,0,-10000-0x199}));
    assert((a.lower==Vec{20000-0x1000,0,30000}));
    assert((a.upper==Vec{-20000+0x1000,0,-30000}));
    assert((a.particlePosition==Vec{a.body[0],0x2000,a.body[2]}));
    assert((a.particleVelocity==Vec{128,0,2048}));
    i=0;
    const std::array<std::uint32_t,3> noEmission{0x333,0,0};
    auto b=lagi::stepPgoraiasAuxiliary(Vec{std::numeric_limits<std::int32_t>::max(),0,std::numeric_limits<std::int32_t>::min()},Vec{},Vec{},[&](){return noEmission.at(i++);});
    assert(i==3 && !b.emit);
    assert(b.body[0]==lagi::formationAdd(std::numeric_limits<std::int32_t>::max(),0x19a));
    assert(b.body[2]==lagi::formationAdd(std::numeric_limits<std::int32_t>::min(),-0x199));
    assert((b.particleVelocity==Vec{}));
}
