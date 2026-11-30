#include "lagi/garil_pgoraias_controller.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream file(argv[1],std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),{});
    auto byte=[&](std::uint32_t ea){return bytes.at(ea-0x06054000);};
    for(unsigned orientation=0;orientation<4;++orientation)for(unsigned row=0;row<256;++row) {
        std::uint8_t safe=0,danger=0;
        for(unsigned q=0;q<4;++q){
            const auto shift=byte(0x060B4528+byte(0x060B4420+orientation*4+q));
            const auto value=(row>>shift)&3;
            if(value==3)safe|=1u<<q;
            if(value==0)danger|=1u<<q;
        }
        const auto got=lagi::pgoraiasQuadrantStatus(orientation,row,true);
        assert(got.safe==safe&&got.danger==danger);
    }
    const auto authored=lagi::pgoraiasQuadrantStatus(byte(0x060ADF14),byte(0x060ADE78+0x1E),true);
    assert(authored.safe==14&&authored.danger==1);
    assert(lagi::pgoraiasQuadrantStatus(2,0x3f,false).danger==15);
    lagi::PgoraiasCompletion s{};
    assert(lagi::pgoraiasGroupActive(s,true));
    assert(!lagi::pgoraiasGroupActive(s,false));assert(s.mode==3&&s.phase==0);
    auto e=lagi::pgoraiasCompletionStep(s,true,7,9,0);assert(!e.finish&&s.phase==10&&s.remaining==60);
    e=lagi::pgoraiasCompletionStep(s,true,7,9,0);assert(e.releaseAttack&&e.clearRunningCount&&s.remaining==60);
    for(int i=59;i>=-1;--i){e=lagi::pgoraiasCompletionStep(s,true,6,9,4);assert(s.remaining==i&&!e.releaseAttack&&!e.clearRunningCount&&e.finish==(i<0));}
    assert(!lagi::pgoraiasGroupActive(s,true));
}
