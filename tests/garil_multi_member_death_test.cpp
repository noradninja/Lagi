#include "lagi/garil_multi_member_death.h"
#include <cassert>
using namespace lagi;
int main(){
    for(bool variant : {false,true}) {
        GarilMultiMemberMotion m{}; GarilMultiMemberDeath death{}; std::array<std::int32_t,3> world{0,1,0};
        unsigned calls=0; auto rng=[&](){++calls;return 3u;};
        auto e=garilMultiStepMemberDeath(m,death,world,variant,rng);
        assert(death.phase==1 && calls==2 && e.meterDefeated && e.deathSound && !e.impact);
        assert(death.gravity==-0x160 && m.angularVelocity[0]==4*0x2D82D8 && m.angularVelocity[1]==4*0x5B05B0);
        m.rotation[0]=-0x08000000; m.local[1]=0;
        e=garilMultiStepMemberDeath(m,death,world,variant,rng);
        assert(death.phase==1 && !e.impact && m.local[1]==-0x160 && m.rotation[0]==-0x08000000);
        world[1]=-1; e=garilMultiStepMemberDeath(m,death,world,variant,rng);
        assert(death.phase==2 && e.impact && world[1]==0 && m.local[1]==-0x420 && calls==2);
        e=garilMultiStepMemberDeath(m,death,world,variant,rng);
        assert(death.phase==(variant?3:4) && calls==(variant?4u:2u) && !e.impact);
        if(variant){
            assert(m.velocity[1]==0 && m.velocity[0]==3-0x1FFF && m.velocity[2]==3-0x1FFF);
            m.velocity={0,0,0}; m.local={0x10000,0,0};
            e=garilMultiStepMemberDeath(m,death,world,variant,rng);
            assert(death.phase==3 && !e.impact && m.velocity[0]==-0x28F && m.local[0]==0x10000-0x28F);
            m.velocity={0,0,0};m.local={0,0,0};
            e=garilMultiStepMemberDeath(m,death,world,variant,[]{return 8u;});
            assert(death.phase==4 && e.impact && !(m.flags&0x40));
        }
        e=garilMultiStepMemberDeath(m,death,world,variant,rng);
        assert(death.phase==5 && e.impact && e.hideModel && (m.flags&0x40));
        e=garilMultiStepMemberDeath(m,death,world,variant,rng);
        assert(death.phase==5 && !e.impact && !e.hideModel && !e.meterDefeated && (m.flags&0x40));
    }
}
