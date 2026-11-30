#include "lagi/garil_pgoraias_data.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream file(argv[1],std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),{});
    assert(bytes.size()==418316);
    auto byte=[&](std::uint32_t ea){return bytes.at(ea-0x06054000);};
    auto word=[&](std::uint32_t ea){return std::uint16_t((unsigned(byte(ea))<<8)|byte(ea+1));};
    auto lng=[&](std::uint32_t ea){return (std::uint32_t(word(ea))<<16)|word(ea+2);};
    lagi::PgoraiasFormationData data{};
    assert(lagi::readPgoraiasFormation(data,byte,word,lng));
    assert(data.count==6&&data.npcSlot==24&&data.enemyId==21);
    assert(data.hierarchy==4&&data.pose==0x38&&data.hotpoints==0x060AD864);
    assert(data.attackTable==0x060ADE78&&data.formationName==25&&data.nameMode==1&&data.nameDuration==10);
    const std::array<std::array<std::int32_t,3>,6> expected{{{0,0,-0xE000},{0x9000,0,-0xA000},{-0x9000,0,-0x8000},{0xA000,0,0xE000},{0x1000,0,0xA000},{-0x8000,0,0xD000}}};
    assert(data.positions==expected);
    bytes[0x060ADEFC-0x06054000]=7;
    assert(!lagi::readPgoraiasFormation(data,byte,word,lng));assert(data.count==6);
    bytes[0x060ADEFC-0x06054000]=6;
    bytes[0x060ADD94-0x06054000]=0;
    assert(!lagi::readPgoraiasFormation(data,byte,word,lng));
}
