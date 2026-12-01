#include "lagi/garil_pgoraias_controller.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
struct s_workAreaCopy {};
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream file(argv[1],std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),{});
    auto byte=[&](std::uint32_t ea){return bytes.at(ea-0x06054000);};
    auto word=[&](std::uint32_t ea){return unsigned(byte(ea))*256+byte(ea+1);};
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
    // Assert the relevant original instructions, not just derived constants.
    assert(word(0x0607EAB8)==0xe03c && word(0x0607EABA)==0x81da);
    assert(word(0x0607FD56)==0x8502 && word(0x0607FD58)==0x8809);
    assert(word(0x0607FD68)==0x8804 && word(0x0607FD6A)==0x8b08);
    assert(word(0x0607FD7E)==0x85ea && word(0x0607FD80)==0x70ff);
    assert(word(0x060ADF18)==0 && word(0x060ADF1A)==0);
    using G=lagi::PgoraiasGroupState;
    using Link=LagiPgoraiasActorLink;
    std::array<Link,6> actors{};
    s_workAreaCopy dummy;
    assert(lagi::pgoraiasGroupState(actors)==G::Failed);
    for(auto& actor:actors){actor.state=Link::State::Ready;actor.task=&dummy;}
    assert(lagi::pgoraiasGroupState(actors)==G::Waiting);
    actors[0].alive=true;
    assert(lagi::pgoraiasGroupState(actors)==G::Active);
    for(auto& actor:actors){actor.state=Link::State::Defeated;actor.task=nullptr;}
    assert(lagi::pgoraiasGroupState(actors)==G::Active);
    actors[0].alive=false;
    assert(lagi::pgoraiasGroupState(actors)==G::Defeated);
    actors[1].state=Link::State::Retired;
    assert(lagi::pgoraiasGroupState(actors)==G::Failed);
    actors[1].state=Link::State::Failed;
    assert(lagi::pgoraiasGroupState(actors)==G::Failed);
    actors[1].state=Link::State::Ready;
    assert(lagi::pgoraiasGroupState(actors)==G::Failed);
    actors[1].task=&dummy;actors[1].attackState=Link::AttackState::Failed;
    assert(lagi::pgoraiasGroupState(actors)==G::Failed);
    lagi::PgoraiasCompletion s{};
    assert(lagi::pgoraiasGroupActive(s,true));
    assert(!lagi::pgoraiasGroupActive(s,false));assert(s.mode==3&&s.phase==0);
    auto e=lagi::pgoraiasCompletionStep(s,true,7,9,4);assert(!e.finish&&s.phase==10&&s.remaining==60);
    e=lagi::pgoraiasCompletionStep(s,true,7,9,4);assert(e.releaseAttack&&e.clearRunningCount&&s.remaining==60);
    // Actual Pgoraias manager overlay 1, subbattle 15: 61 decrements.
    for(int i=59;i>=-1;--i){e=lagi::pgoraiasCompletionStep(s,true,7,1,15);assert(s.remaining==i&&e.releaseAttack&&!e.clearRunningCount&&e.finish==(i<0));}
    assert(!lagi::pgoraiasGroupActive(s,true));
    for(unsigned overlay:{1u,9u})for(unsigned sub:{0u,4u,15u})
        for(unsigned mode=0;mode<17;++mode)for(bool frozen:{false,true}) {
            lagi::PgoraiasCompletion c{3,10,60};
            auto ev=lagi::pgoraiasCompletionStep(c,frozen,mode,overlay,sub);
            const bool exception=overlay==9&&sub==4;
            assert(ev.clearRunningCount==exception && c.remaining==(exception?60:59));
            assert(ev.releaseAttack==(frozen&&mode>6));
            assert(!ev.finish);
        }
}
