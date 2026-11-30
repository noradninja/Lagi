#include "lagi/garil_multi_member_motion.h"
#include <cassert>
#include <array>
using namespace lagi;
int main(){
    GarilMultiMemberMotion m{}; m.target={65536,-65536,1}; m.desired={0x0FFF0000,0x10000,123}; m.rotation[2]=987;
    garilMultiSmoothMember(m);
    assert(m.local[0]==0xCCC && m.local[1]==-0xCCC && m.local[2]==0);
    assert(m.rotation[0]==-0x147A && m.rotation[1]==0x147A && m.rotation[2]==987);
    assert(garilMultiSignedAngle(0x08000000u)==-0x08000000);
    assert(garilMultiSignedAngle(0x10000001u)==1);
    unsigned calls=0,animations=0; auto rng=[&](){++calls;return 0u;};
    auto zero=[](unsigned){return 0;}; auto one=[](unsigned){return 65536;};
    auto animate=[&](){++animations;return 31;};
    m={}; m.driftTimer=25; auto r=garilMultiStepMemberIdle(m,3,22,rng,one,zero,animate);
    assert(m.phase==1 && calls==1 && animations==1 && !(m.flags&0x4000) && r.nextMode==0);
    garilMultiStepMemberIdle(m,1,22,rng,one,zero,animate); assert(m.phase==2 && m.phaseFrame==1 && calls==2 && m.flags&0x4000);
    for(int i=0;i<21;++i) garilMultiStepMemberIdle(m,0,22,rng,one,zero,animate);
    assert(m.phase==3 && m.phaseFrame==2 && m.rotation[2]==-21*0x16C16C);
    for(int i=0;i<38;++i) garilMultiStepMemberIdle(m,0,22,rng,one,zero,animate);
    assert(m.phase==4 && m.phaseFrame==1 && m.target[0]==22*4096 && m.target[2]==0);
    for(int i=0;i<21;++i) garilMultiStepMemberIdle(m,0,22,rng,one,zero,animate);
    assert(m.phase==0 && m.rotation[2]==0 && calls==2 && animations==1);
    m={}; m.flags=6; m.driftTimer=20; r=garilMultiStepMemberIdle(m,0,22,rng,one,zero,[]{return 0;}); assert(r.nextMode==11 && r.retireTargets);
    m.flags=4; r=garilMultiStepMemberIdle(m,0,22,rng,one,zero,[]{return 0;}); assert(r.nextMode==1 && !r.retireTargets);
    m={}; m.driftTimer=1; m.driftElapsed=1; calls=0;
    std::array<std::uint32_t,3> words{0x08000000,0x01234567,0xF8000000};
    auto drift=[&](){assert(calls<3);return words[calls++];};
    garilMultiStepMemberIdle(m,0,22,drift,one,zero,[]{return 0;});
    assert(calls==3 && m.driftTimer==31 && m.driftElapsed==0 && m.bobStep==m.bobAcceleration && m.bobStep<0);
    m={}; m.bobStep=0xAAAAAB; m.driftTimer=25; calls=0;
    garilMultiStepMemberIdle(m,0,22,rng,one,zero,[]{return 0;});
    assert(m.driftTimer==15 && m.bobAcceleration==-0x91A2 && calls==0);
}
