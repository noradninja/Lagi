#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
struct s_battleEngine {
    int m3B2_numBattleFormationRunning{};
    void* m3CC=this;
    struct {bool m20_battleIntroRunning{};} m188_flags;
};
struct Controller {
    struct {bool constructionReady=true,fault{};unsigned form{};} shared;
    unsigned mode{},called{},countSeen{};
    bool introOK=true;
    void record(s_battleEngine& e,unsigned n){called=n;++countSeen;assert(e.m3B2_numBattleFormationRunning==1);}
    bool stepControllerIntro(s_battleEngine& e){record(e,10);return introOK;}
    void stepControllerInitialForm(s_battleEngine& e){record(e,20);}
    void stepControllerFirstForm(s_battleEngine& e){record(e,21);}
    void stepControllerSecondForm(s_battleEngine& e){record(e,22);}
    void stepControllerThirdForm(s_battleEngine& e){record(e,23);}
    void stepControllerFourthForm(s_battleEngine& e){record(e,24);}
    void completeControllerCommand(s_battleEngine& e){record(e,30);mode=4;}
    void stepControllerFinalWait(s_battleEngine& e){record(e,50);}
#include "../src/integration/lagi_gigralyph_controller_update.inc"
};
int main(int argc,char** argv){
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){const auto i=a-0x06054000;return unsigned(p.at(i))*256+p.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(w(0x0605416e)==0x3b2 && w(0x0605413a)==0x7301 && w(0x0605413c)==0x0234);
    assert(w(0x06054142)==0x8800 && w(0x06054146)==0x8801 && w(0x0605414a)==0x8803 && w(0x0605414e)==0x8804 && w(0x06054152)==0x8805);
    assert(l(0x06054198)==0x06055774 && w(0x06054204)==0xf9 && l(0x06054208)==0x06055326 && l(0x0605420c)==0x06064a42);
    const unsigned targets[]={0x0605435c,0x06054434,0x0605470a,0x06054a84,0x06054ed2};
    for(unsigned form=0;form<5;++form){unsigned a=0x060541ba+8*form,op=w(a);assert((op&0xf000)==0xb000 && a+4+2*(op&0xfff)==targets[form]);}
    assert(w(0x06064a52)==0xc820 && w(0x06064a5a)==0xe001 && w(0x06064a5c)==0xe000);
    assert(w(0x060540ee)==0x0e14 && w(0x0605416a)==0xf7);
    for(unsigned mode=0;mode<256;++mode)for(unsigned form=0;form<256;++form){
        Controller c;s_battleEngine e;c.mode=mode;c.shared.form=form;
        assert(c.stepControllerNativeFrame(e));assert(e.m3B2_numBattleFormationRunning==1);
        const unsigned expected=mode==0?10:mode==1&&form<5?20+form:mode==3?30:mode==5?50:0;
        assert(c.called==expected && c.countSeen==unsigned(expected!=0));
        assert(c.mode==(mode==3?4u:mode==4?1u:mode));
    }
    Controller c;s_battleEngine e;c.mode=4;e.m188_flags.m20_battleIntroRunning=true;
    assert(c.stepControllerNativeFrame(e)&&c.mode==4&&!c.called);
    e.m3B2_numBattleFormationRunning=0;e.m188_flags.m20_battleIntroRunning=false;
    assert(c.stepControllerNativeFrame(e)&&c.mode==1&&!c.called);
    for(unsigned fault=0;fault<4;++fault){Controller x;s_battleEngine b;
        if(fault==0)x.shared.constructionReady=false;
        if(fault==1)x.shared.fault=true;
        if(fault==2)b.m3CC=nullptr;
        if(fault==3)x.introOK=false;
        assert(!x.stepControllerNativeFrame(b)&&b.m3B2_numBattleFormationRunning==1);
        assert(x.countSeen==unsigned(fault==3));
    }
}
