#include "lagi/garil_multi_lead_attack_one.h"
#include <cassert>
#include <vector>
using namespace lagi;
struct Services {
    bool ready{},finished{},active{};
    unsigned frame{},advances{},ambient{},polls{},shots{},releases{},clears{},sounds{},camera{};
    std::vector<unsigned> keys;
    void advanceAnimation(){++advances;}
    void ambientEffect(){++ambient;}
    void beginCamera(unsigned q){camera=q+1;}
    bool engineReady(){return ready;}
    void setAnimation(unsigned key){keys.push_back(key);frame=0;finished=false;}
    bool animationFinished(){return finished;}
    unsigned animationFrame(){return frame;}
    void clearShot(){active=false;++clears;}
    void launchShot(unsigned q){assert(q==2);active=true;++shots;}
    void playSound(unsigned n){assert(n==0x6A);++sounds;}
    bool shotActive(){++polls;return active;}
    void releaseCamera(){++releases;}
};
int main(){
    const GarilLeadVector dragon{100,200,300},center{10,20,30};
    const GarilLeadVector expected[]={{110,200,380},{160,200,330},{110,200,280},{60,200,330}};
    for(unsigned q=0;q<4;++q) assert(garilMultiLeadShotTarget(q,dragon,center,50)==expected[q]);
    for(std::uint8_t q=0;q<4;++q)for(unsigned bits=0;bits<4;++bits){
        GarilMultiLead l{};l.orientation=q;l.flags=0x10000|(bits&1?0x2000:0)|(bits&2?0x4000:0);
        garilMultiLeadConsumeTurn(l);assert(l.flags==0x10000&&l.orientation==((q+4+(bits&1?1:0)-(bits&2?1:0))&3));
    }
    GarilMultiLead l{};l.mode=1;l.flags=0x200C;Services s;
    auto step=[&]{garilMultiLeadAttackOne(l,s);};
    step();assert(l.phase==1&&s.camera==3);step();assert(l.phase==1);
    s.ready=true;step();assert(l.phase==2);step();assert(l.phase==3&&s.keys.back()==0x220);
    step();assert(l.phase==3);s.finished=true;step();assert(l.phase==4&&s.keys.back()==0x22C&&s.clears==1);
    s.frame=28;step();assert(s.shots==0&&s.polls==1);
    s.frame=29;step();assert(s.shots==1&&s.sounds==1&&s.polls==2);
    s.finished=true;step();assert(l.phase==5&&l.orientation==3&&s.keys.back()==0x210&&s.shots==1);
    step();assert(l.phase==5&&s.releases==0);s.active=false;step();assert(l.phase==6&&l.flags==0&&s.releases==1);
    step();assert(l.phase==0&&l.mode==0&&s.advances==12&&s.ambient==12);
}
