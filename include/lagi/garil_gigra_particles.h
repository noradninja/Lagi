#pragma once
#include "lagi/garil_gigralyph_initial_motion.h"
#include <limits>

namespace lagi {
struct GigraParticleSeed { GigralyphVec position{},velocity{}; unsigned type{}; };
// 060596A0 (ambient), 06059794 (command 2), 06059888 (hit burst).
// Call the factory immediately for each seed: its lifetime RNG is interleaved
// with these draws, and must not be consumed in a separate batch.
template<class Random,class Modulo>
GigraParticleSeed sampleGigraParticle(GigralyphVec position,GigralyphVec scroll,
    bool command,bool burst,Random random,Modulo mod) {
    auto vary=[&](unsigned axis,unsigned range,int bias){scroll[axis]=formationAdd(scroll[axis],std::int32_t(mod(range,random()))-bias);};
    if(burst)vary(1,0x555,0x2aa);
    vary(0,command||burst?0x555:0x2aa,command||burst?0x2aa:0x155);
    vary(2,command||burst?0x555:0x2aa,command||burst?0x2aa:0x155);
    position[0]=formationAdd(position[0],std::int32_t(random()&0x3fffu)-0x2000);
    position[2]=formationAdd(position[2],std::int32_t(random()&0x3fffu)-0x2000);
    return {position,scroll,6u+mod(3,random())};
}
inline std::uint32_t gigraParticleQuad(unsigned type) {
    return type>=6 && type<=8 ? 0x060aff38u+28u*(type-6):0;
}
struct GigraParticleMotion { GigralyphVec position{},velocity{};std::int32_t lifetime{}; };
// 06056224: apply gravity to velocity, then integrate position, then
// postdecrement signed lifetime and retire on old negative or below Y=0.
inline bool stepGigraParticle(GigraParticleMotion& p) {
    p.velocity[1]=formationAdd(p.velocity[1],-44);
    for(unsigned axis=0;axis<3;++axis)p.position[axis]=formationAdd(p.position[axis],p.velocity[axis]);
    const auto old=p.lifetime;p.lifetime=formationSubtract(old,1);
    return old<0 || p.position[1]<0;
}
// 06035686: multiply two signed longs then divide the full product by
// impact component. Avoid undefined host division and clamp overflow to
// the signed divider extrema, matching the existing FP_Div zero policy.
inline std::int32_t gigraImpactAngle(std::int32_t divisor) {
    constexpr std::int64_t numerator=std::int64_t(0x222222)*0x1000;
    if(!divisor)return std::numeric_limits<std::int32_t>::max();
    const auto q=numerator/divisor;
    if(q>std::numeric_limits<std::int32_t>::max())return std::numeric_limits<std::int32_t>::max();
    if(q<std::numeric_limits<std::int32_t>::min())return std::numeric_limits<std::int32_t>::min();
    return static_cast<std::int32_t>(q);
}
}
