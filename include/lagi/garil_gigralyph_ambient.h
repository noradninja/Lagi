#pragma once
#include "lagi/garil_gigra_particles.h"

namespace lagi {
// 0605A1C0 selects one world-space target per group, even when the
// selected target is above the ground and no effect is emitted.
template<class Count,class Position,class Random,class Modulo,class Spawn>
bool emitGigralyphGround(unsigned type,Count count,Position position,Random random,Modulo mod,Spawn spawn) {
    for(unsigned group=0;group<4;++group) {
        const auto n=count(group);if(!n)return false;
        auto p=position(group,mod(n,random()));
        if(p[1]>0)continue;
        p[1]=0;
        p[0]=formationAdd(p[0],std::int32_t(mod(0x3000,random()))-0x1000);
        p[2]=formationAdd(p[2],std::int32_t(mod(0x3000,random()))-0x1000);
        if(!spawn(GigraParticleSeed{p,{},type}))return false;
    }
    return true;
}
// 06061468: death emission is airborne, unlike the ground emitter.
// Preserve selection, velocity XYZ, then position YXZ RNG order. Spawn
// immediately: the factory's scale RNG is interleaved between groups.
template<class Count,class Position,class Random,class Modulo,class Spawn>
bool emitGigralyphDeath(Count count,Position position,Random random,Modulo mod,Spawn spawn) {
    for(unsigned group=0;group<4;++group) {
        const auto n=count(group);if(!n)return false;
        auto p=position(group,mod(n,random()));
        if(p[1]<=0)continue;
        GigralyphVec velocity{};
        auto jitter=[&](){return std::int32_t(mod(0x3000,random()))-0x1000;};
        for(unsigned axis=0;axis<3;++axis)velocity[axis]=jitter();
        for(unsigned axis:{1u,0u,2u})p[axis]=formationAdd(p[axis],jitter());
        if(!spawn(GigraParticleSeed{p,velocity,12}))return false;
    }
    return true;
}
// 0605A2E0 is an AMBIENT callback, not the hit-accounting routine.
// Ground pass precedes the airborne pass; each spawn may consume RNG.
template<class Count,class Position,class Random,class Modulo,class Spawn>
bool stepGigralyphAmbient(unsigned form,unsigned command,Count count,Position position,Random random,Modulo mod,Spawn spawn) {
    if(form==0)return true;
    if(form!=1 || command!=13)
        if(!emitGigralyphGround(form==1?1u:11u,count,position,random,mod,spawn))return false;
    for(unsigned group=0;group<4;++group) {
        const auto n=count(group);if(!n)return false;
        auto p=position(group,mod(n,random()));
        if(p[1]<=(form==1?0x5000:0xf000) || group==0 || (random()&15u))continue;
        p[0]=formationAdd(p[0],std::int32_t(mod(0x3000,random()))-0x1000);
        p[2]=formationAdd(p[2],std::int32_t(mod(0x3000,random()))-0x1000);
        if(!spawn(GigraParticleSeed{p,{},13}))return false;
    }
    return true;
}
}
