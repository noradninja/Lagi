#include "lagi/garil_pgoraias_attack_data.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream file(argv[1],std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),{});
    auto byte=[&](std::uint32_t ea){return bytes.at(ea-0x06054000);};
    auto word=[&](std::uint32_t ea){return std::uint16_t((unsigned(byte(ea))<<8)|byte(ea+1));};
    auto lng=[&](std::uint32_t ea){return (std::uint32_t(word(ea))<<16)|word(ea+2);};
    std::array<lagi::PgoraiasAttackRow,2> rows{};
    for(unsigned i=0;i<2;++i)rows[i]=lagi::readPgoraiasAttackRow(0x060ADE78,i,byte,word,lng);
    assert(rows[0].initCallback==0x06058B68&&rows[0].turnInterval==120&&rows[1].turnInterval==30);
    for(unsigned orientation=0;orientation<4;++orientation)for(unsigned q=0;q<4;++q) {
        const auto relative=byte(0x060B4420+orientation*4+q);
        lagi::PgoraiasAttackSelectionState state{};
        const auto first=lagi::selectPgoraiasAttack(state,rows,orientation,q,byte);
        assert(first.descriptor==rows[0].attack[relative]);
        assert(first.rowChanged==(relative==2));
        assert(state.row==(relative==2?1:0));
        assert(first.nextInterval==(relative==2?30:0));
    }
    lagi::PgoraiasAttackSelectionState state{};
    auto select=[&](unsigned q){return lagi::selectPgoraiasAttack(state,rows,2,q,byte);};
    assert(select(2).descriptor==0x060ADE08&&state.row==1);
    assert(select(0).descriptor==0x060ADE6C&&state.row==1&&state.counts[0]==1);
    const auto result=select(0);assert(result.descriptor==0x060ADE6C&&result.rowChanged&&result.nextInterval==120&&state.row==0&&state.previousRow==1);
    assert((state.counts==std::array<std::uint8_t,4>{}));
    // Type-1 suppresses dispatch, but the authored row-change side effects remain.
    state={};bytes[0x060ADE08+8-0x06054000]=1;
    const auto skip=select(2);assert(!skip.descriptor&&skip.rowChanged&&state.row==1);
}
