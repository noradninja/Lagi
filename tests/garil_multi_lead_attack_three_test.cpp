#include "lagi/garil_multi_lead_attack_three.h"
#include <cassert>
#include <vector>
using namespace lagi;
struct Services {
    std::vector<unsigned> events,frames;
    unsigned calls=0,updates=0,advances=0,steps=0,anim=0;
    bool ready=false,finished=false,hidden=false;
    std::uint32_t random(){++calls;return calls==1?0x08000000u:0x01234567u;}
    void advanceAnimation(){++advances;}
    void stepOrbitCamera(const GarilMultiLead&,std::uint32_t,int y){assert(y==0x199);++steps;}
    void updateCamera(){++updates;}
    void beginOrbitCamera(const GarilMultiLead&,std::uint32_t a){assert(a==0xF1234567u);events.push_back(1);}
    bool engineReady(){return ready;}
    void setAnimation(unsigned a){anim=a;events.push_back(a);finished=false;}
    void playSound(unsigned id){assert(id==0x6F);events.push_back(id);}
    void beginSpecialEffect(){events.push_back(2);}
    void hideAttachment(bool h){hidden=h;events.push_back(h?3:4);}
    void stepSpecialEffect(unsigned i,int scale){assert(scale==0xA000);frames.push_back(i);}
    bool animationFinished(){return finished;}
    void endSpecialEffect(){events.push_back(5);}
};
int main(){
    GarilMultiLead l{};l.world={1,2,3};l.mode=3;l.flags=0x10;l.orientation=2;
    const auto ref=garilMultiLeadOrbitReference(l,0x04000000,42,[](unsigned a){assert(a==3072);return -65536;},[](unsigned a){assert(a==3072);return 0;});
    assert((ref==GarilLeadVector{1-0x28000,42,3}));
    GarilMultiLeadAttackThreeState a{};Services s;
    auto step=[&]{garilMultiLeadAttackThree(l,a,s);};
    step();assert(l.phase==1&&a.cameraAngle==0xF1234567u&&s.calls==2);step();assert(l.phase==1);
    s.ready=true;step();assert(l.phase==2);step();assert(l.phase==3&&a.repeats==4&&s.hidden&&s.anim==0x214);
    for(unsigned i=0;i<9;++i){step();assert(a.repeats==4&&s.frames.back()==(i&7));}
    s.finished=true;for(int i=3;i>=-1;--i){step();assert(a.repeats==i);assert(bool(l.flags&0x800)==(i<=2));}
    assert(l.phase==4&&!s.hidden&&s.anim==0x210);
    step();assert(l.phase==5&&l.flags==0x800);const auto angle=a.cameraAngle;step();assert(l.phase==0&&l.mode==0&&a.cameraAngle==angle&&s.advances==20&&s.steps==19&&s.updates==20);
    assert((s.events==std::vector<unsigned>{1,0x214,0x6F,2,3,5,4,0x210}));
}
