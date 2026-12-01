#include "lagi/garil_pgoraias_attack_runtime.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)),{});
    auto byte=[&](std::uint32_t ea){return std::uint32_t(data.at(ea-0x06054000));};
    auto word=[&](std::uint32_t ea){return byte(ea)*256+byte(ea+1);};
    auto lng=[&](std::uint32_t ea){return word(ea)*65536+word(ea+2);};
    const std::uint32_t descriptors[]={0x060ADE08,0x060ADE34,0x060ADE60,0x060ADE6C};
    const unsigned hotpoints[]={1,3,2,0},shots[]={2,1,1,0};
    for(unsigned i=0;i<4;++i){
        lagi::PgoraiasAttackCommand command;
        assert(lagi::readPgoraiasAttackCommand(descriptors[i],byte,word,lng,command));
        assert(command.type==(i==3?0:3) && command.hotpoint==hotpoints[i] && command.shots==shots[i]);
        if(!command.type)continue;
        lagi::PgoraiasEmitterState state;state.shots=command.shots;
        unsigned fired=0;
        for(unsigned frame=1;frame<=62;++frame){
            auto event=lagi::stepPgoraiasEmitter(state);
            assert(event.fire==(frame==3 || (i==0 && frame==6)));
            assert(event.finish==(frame==62));
            fired+=event.fire;
        }
        assert(fired==shots[i]);
    }
    lagi::PgoraiasAttackCommand invalid;
    assert(!lagi::readPgoraiasAttackCommand(0,byte,word,lng,invalid));
    // All three factories feed the same projectile record; +C is travel,
    // +E is lifetime, +18 damage and +1A attack modifier.
    assert(byte(0x060ADDAC)==24 && word(0x060ADDAE)==0);
    assert(lng(0x060ADDB4)==0x060AD8B4);
    assert(word(0x060ADDB8)==36 && word(0x060ADDBA)==45);
    assert(lng(0x060ADDBC)==0 && lng(0x060ADDC0)==0xffffff50);
    assert(word(0x060ADDC4)==17 && byte(0x060ADDC6)==0x20);
    assert(lng(0x060ADDCC)==0x060ADA74 && lng(0x060ADDD0)==0x060ADC34);
    assert(word(0x060ADDD4)==1 && byte(0x060ADDD7)==24 && byte(0x060ADDD8)==24);
    assert(byte(0x060ADDDC)==0 && byte(0x060ADDDD)==4 && byte(0x060ADDDE)==5);
    assert(lng(0x060AD864)==0x060AD7EC && lng(0x060AD868)==4);
}
