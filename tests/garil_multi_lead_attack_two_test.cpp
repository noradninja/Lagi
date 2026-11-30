#include "lagi/garil_multi_lead_attack_two.h"
#include <cassert>
using namespace lagi;
struct Services {
    unsigned quadrant{}, frame{}, focusCalls{}, advances{}, cameras{}, damage{}, releases{}, anim{};
    bool ready{}, finished{};
    GarilLeadVector dragonPosition(){return {100,200,300};}
    GarilLeadVector battleCenter(){return {10,20,30};}
    GarilLeadVector restTarget(){return {0,0x6000,0};}
    int ramHorizontal(){return 0x1EE66;} int ramVertical(){return 0x124CC;}
    unsigned dragonQuadrant(){return quadrant;}
    void advanceAnimation(){++advances;} void focus(const GarilLeadVector&){++focusCalls;}
    bool engineReady(){return ready;} void beginRamCamera(unsigned q){assert(q==quadrant);++cameras;}
    void setAnimation(unsigned k){anim=k;frame=0;finished=false;}
    bool animationFinished(){return finished;} unsigned animationFrame(){return frame;}
    void releaseCamera(){++releases;}
    void ramDamage(const GarilLeadVector& p,const GarilLeadVector& d,int hp,int type,int tail){assert(p==dragonPosition());assert((d==GarilLeadVector{99,198,297}));assert(hp==80&&type==3&&tail==0);++damage;}
};
int main(){
    for(unsigned q=0;q<4;++q)for(std::uint8_t orientation=0;orientation<4;++orientation){
        GarilMultiLead l{};l.orientation=orientation;l.mode=2;l.flags=0x100C;l.world={1,2,3};l.target={11,22,33};Services s;s.quadrant=q;
        auto step=[&]{garilMultiLeadAttackTwo(l,s);};
        step();assert(l.phase==0&&s.cameras==0);s.ready=true;step();assert(l.phase==1&&s.cameras==1);
        step();assert(l.phase==2);
        unsigned relative=(q+4-orientation)&3;
        GarilLeadVector expected{11,22,33};
        if(relative==1||relative==3){expected[1]=180-0x124CC;expected[q&1?0:2]=(q&1?90:270)+(q<2?-0x1EE66:0x1EE66);}
        assert(l.target==expected&&s.anim==(relative==1?0x21Cu:relative==3?0x220u:0u));
        s.frame=13;step();assert(!s.damage);s.frame=14;step();assert(s.damage==1);
        s.finished=true;step();assert(l.phase==3&&s.damage==1&&s.anim==0x210&&s.releases==1&&l.target==s.restTarget());
        step();assert(l.phase==4&&l.flags==0x1000);step();assert(l.mode==0&&l.phase==0&&s.focusCalls==8&&s.advances==8);
    }
}
