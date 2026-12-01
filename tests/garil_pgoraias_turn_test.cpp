#include "lagi/garil_pgoraias_turn.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});
    auto byte=[&](std::uint32_t ea){return unsigned(bytes.at(ea-0x06054000));};
    auto word=[&](std::uint32_t ea){return byte(ea)*256+byte(ea+1);};
    auto lng=[&](std::uint32_t ea){return word(ea)*65536+word(ea+2);};
    for(auto ea:{0x060ADE08u,0x060ADE34u,0x060ADE60u}) {
        auto body=lng(ea);
        assert(byte(ea+8)==3 && byte(ea+9)==0);
        assert(word(body)==0 && byte(body+2)==8 && byte(body+3)==2);
        auto camera=lng(ea+4);
        assert(byte(camera)==(ea==0x060ADE08u?4:5));
        assert(byte(camera+1)==(ea==0x060ADE08u?5:4) && byte(camera+2)==14);
    }
    assert(byte(0x060ADE74)==0 && byte(0x060ADE75)==0x18);
    assert(byte(0x060ADF14)==2 && byte(0x060ADEC2)==0);
    assert(word(0x060ADE98)==120 && word(0x060ADEBC)==30);
    using M=lagi::PgoraiasTurnMember;
    std::array<M,6> m; m.fill(M::Eligible);
    lagi::PgoraiasTurn t;
    auto tick=[&](bool ready=true){return lagi::stepPgoraiasTurn(t,m,ready,8,2);};
    assert(!tick(false).requestMask && t.phase==1);
    assert(!tick().requestMask && t.phase==2);
    assert(tick().requestMask==3 && t.phase==2);
    assert(!tick().requestMask);
    m[0]=M::Done;
    assert(tick().requestMask==4); // refill a single free slot in actor order
    m[1]=M::Done;m[2]=M::Done;
    m[3]=M::Unavailable; // defeated before its turn
    assert(tick().requestMask==0x30 && t.phase==3);
    assert(!tick().releaseAttack);
    m[4]=m[5]=M::Done;
    assert(!tick().releaseAttack && t.phase==0x1e);
    assert(tick().releaseAttack && t.phase==0x20);
    assert(tick().idle);
    t={};m.fill(M::Unavailable);
    assert(!tick().releaseAttack && t.phase==0x1e);
    assert(tick().releaseAttack);
    t={};m[0]=M::Failed;
    assert(tick().failed && t.phase==1);
}
