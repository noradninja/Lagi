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
// 060595B4: projectile trail; passed velocity plus native auto-scroll,
// independent X/Z velocity jitter, then X/Z position jitter. Its type-5
// sibling factory consumes a lifetime draw immediately after this seed.
template<class Random,class Modulo>
GigraParticleSeed sampleGigralyphProjectileTrail(GigralyphVec position,
    GigralyphVec velocity,const GigralyphVec& scroll,Random random,Modulo mod) {
    for(unsigned axis=0;axis<3;++axis)velocity[axis]=formationAdd(velocity[axis],scroll[axis]);
    for(unsigned axis:{0u,2u})velocity[axis]=formationAdd(velocity[axis],std::int32_t(mod(0x222,random()))-0x111);
    for(unsigned axis:{0u,2u})position[axis]=formationAdd(position[axis],std::int32_t(random()&0x3fffu)-0x2000);
    return {position,velocity,5};
}
// 06055F18 has different Update callbacks, RNG and gravity by type.
struct GigraParticleConfig {
    std::uint32_t quad{};
    std::int32_t gravity{},scaleBase=0x10000;
    std::uint32_t scaleRange{};
    bool timed{},animated{};
};
inline GigraParticleConfig gigraParticleConfig(unsigned type) {
    switch(type) {
    case 0: return {0x060aff8c,0,0x10000,0,false,true};
    case 1: return {0x060b014c,0,0x8000,0x9999,false,true};
    case 2: return {0x060b0248,0,0x9999,0x6666,false,true};
    case 5: return {0x060aff1c,0,0x10000,0,true,false};
    case 6: case 7: return {0x060aff38u+28u*(type-6),-44,0x10000,0,true,false};
    case 8: return {0x060aff70,-44,0x10000,0,true,false};
    case 10: return {0x060b03d0,0,0x6666,0x6666,false,true};
    case 11: return {0x060b03d0,0,0x9999,0x6666,false,true};
    case 12: return {0x060b0590,0,0x6666,0x6666,false,true};
    case 13: return {0x060b06a8,-176,0x8000,0x3333,true,true};
    default:return {};
    }
}
inline std::uint32_t gigraParticleQuad(unsigned type) {return gigraParticleConfig(type).quad;}
struct GigraParticleMotion { GigralyphVec position{},velocity{};std::int32_t lifetime{},gravity=-44; };
struct GigraParticleInit { GigraParticleMotion motion{};std::int32_t scale{}; };
// Factory RNG is consumed only AFTER a sibling is allocated. Type 13
// consumes lifetime first, then scale. Types 1/2/11/12 only consume scale.
template<class Random,class Modulo>
GigraParticleInit initGigraParticle(const GigraParticleSeed& seed,Random random,Modulo mod) {
    const auto c=gigraParticleConfig(seed.type);
    GigraParticleInit out{{seed.position,seed.velocity,0,c.gravity},c.scaleBase};
    if(c.timed)out.motion.lifetime=70+mod(40,random());
    if(c.scaleRange)out.scale+=mod(c.scaleRange,random());
    return out;
}
inline void integrateGigraParticle(GigraParticleMotion& p) {
    p.velocity[1]=formationAdd(p.velocity[1],p.gravity);
    for(unsigned axis=0;axis<3;++axis)p.position[axis]=formationAdd(p.position[axis],p.velocity[axis]);
}
// 06056224/0605628C: gravity before position; old signed lifetime.
inline bool retireGigraTimedParticle(GigraParticleMotion& p) {
    const auto old=p.lifetime;p.lifetime=formationSubtract(old,1);
    return old<0 || p.position[1]<0;
}
inline bool stepGigraParticle(GigraParticleMotion& p) {
    integrateGigraParticle(p);return retireGigraTimedParticle(p);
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
