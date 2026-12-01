#pragma once
#include "lagi/garil_gigralyph_initial_motion.h"
#include <algorithm>

namespace lagi {
// 06059FDC: controller's center rotation plus actor's
// rotation offset, spring then damping of the resulting velocity.
inline void stepGigralyphRotation(GigralyphVec& rotation,GigralyphVec& velocity,
    const GigralyphVec& engineRotation,const GigralyphVec& offset) {
    for(unsigned axis=0;axis<3;++axis) {
        const auto desired=formationAdd(engineRotation[axis],offset[axis]);
        auto v=formationAdd(velocity[axis],formationMultiply(formationSubtract(desired,rotation[axis]),0x0ccc));
        velocity[axis]=formationSubtract(v,formationMultiply(v,0x3333));
        rotation[axis]=formationAdd(rotation[axis],velocity[axis]);
    }
}
// 06059DEC: bob phase advances by the selected step;
// F9==1 enables amplitude 2000 and phase step 2D82D8; other forms set zero.
template<class Sin>
void stepGigralyphBody(GigralyphInitialMotion& motion,std::uint32_t& phase,
    unsigned form,const GigralyphVec& center,const GigralyphVec& root,Sin sin) {
    phase=(phase+(form==1?0x2d82d8u:0u))&0x0fffffffu;
    stepGigralyphInitialMotion(motion,center,root);
    motion.anchor[1]=formationAdd(motion.anchor[1],formationMultiply(form==1?0x2000:0,sin(phase>>16)));
}
// 06058920..060589E0: world is center+local, then the lower Y bound,
// then the sine offset. Do not feed the rendered bob back into local.
template<class Sin>
GigralyphVec stepGigraWorld(const GigralyphVec& local,const GigralyphVec& center,
    std::int32_t floor,std::uint32_t& phase,Sin sin) {
    phase=(phase+0x666666u)&0x0fffffffu;
    GigralyphVec world{};
    for(unsigned i=0;i<3;++i)world[i]=formationAdd(center[i],local[i]);
    world[1]=formationAdd(std::max(world[1],formationAdd(floor,0x14000)),formationMultiply(0x1000,sin(phase>>16)));
    return world;
}
// 06058F78..060591D8. First clamp desired angles, integrate rotation
// using spring 3333 / damping 8000, then independently restore desired
// angles toward the authored base pose with the same recurrence.
inline void stepGigraRotation(GigralyphVec& rotation,GigralyphVec& desired,
    GigralyphVec& velocity,GigralyphVec& desiredVelocity,const GigralyphVec& base) {
    const GigralyphVec low{-0x1555555,0x6aaaaab,-0x1555555},high{0x1555555,0x9555555,0x1555555};
    for(unsigned axis=0;axis<3;++axis) {
        desired[axis]=std::clamp(desired[axis],low[axis],high[axis]);
        auto v=formationAdd(velocity[axis],formationMultiply(formationSubtract(desired[axis],rotation[axis]),0x3333));
        velocity[axis]=formationSubtract(v,formationMultiply(v,0x8000));
        rotation[axis]=formationAdd(rotation[axis],velocity[axis]);
    }
    for(unsigned axis=0;axis<3;++axis) {
        auto v=formationAdd(desiredVelocity[axis],formationMultiply(formationSubtract(base[axis],desired[axis]),0x3333));
        desiredVelocity[axis]=formationSubtract(v,formationMultiply(v,0x8000));
        desired[axis]=formationAdd(desired[axis],desiredVelocity[axis]);
    }
}
struct GigralyphShadowModel { std::uint16_t hierarchy{},pose{}; };
// 0605B2C8 uses the current model form to index the four static shadow
// hierarchy/pose tables, independently of animated model records.
template<class Read16,class Read32>
GigralyphShadowModel gigralyphShadowModel(unsigned group,unsigned form,Read16 word,Read32 lng) {
    if(group>=4 || form>4)return {};
    return {static_cast<std::uint16_t>(word(lng(0x060AF8F0+4*group)+2*form)),
        static_cast<std::uint16_t>(lng(lng(0x060AFAA4+4*group)+4*form))};
}
}
