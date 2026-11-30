#pragma once
#include "lagi/native_formation_motion.h"
#include "lagi/garil_multi_actor_seed.h"
#include <array>
#include <cstdint>

namespace lagi {
struct GarilMultiLead {
    std::array<std::int32_t,3> local{0,0x6000,0}, target{0,0x6000,0}, velocity{}, world{};
    std::int32_t yaw{}, scale=0x10000, scaleVelocity{};
    std::uint32_t flags{};
    std::uint8_t orientation=2, modelFrame{}, attachmentTier{}, mode{}, phase{};
    std::int16_t timer{};
};
// 06055960 -> 06071EEE mode 0; 0605582A..66 and 06055AD4.
// No signed-28-bit wrap for position, only for yaw.
inline void garilMultiLeadCommonMotion(GarilMultiLead& lead,
    const std::array<std::int32_t,3>& battleCenter) {
    for(unsigned axis=0;axis<3;++axis) {
        const auto damping=formationMultiply(0x3333,lead.velocity[axis]);
        const auto pull=formationMultiply(0x147,formationSubtract(lead.target[axis],lead.local[axis]));
        lead.velocity[axis]=formationAdd(formationSubtract(lead.velocity[axis],damping),pull);
        lead.local[axis]=formationAdd(lead.local[axis],lead.velocity[axis]);
        lead.world[axis]=formationAdd(battleCenter[axis],lead.local[axis]);
    }
    lead.flags=(lead.flags&0xFFFCFFFFu)|(std::uint32_t(lead.orientation&3u)<<16);
    const auto delta=std::uint32_t(lead.orientation&3u)*0x04000000u-std::uint32_t(lead.yaw);
    const auto signedDelta=formationSignedBits(delta&0x08000000u?delta|0xF0000000u:delta&0x0FFFFFFFu);
    lead.yaw=formationAdd(lead.yaw,formationMultiply(0xF5C,signedDelta));
    lead.modelFrame=garilMultiNextLeadModelFrame(lead.modelFrame);
}
// 06057510..06057560: applied to targetables of models 0 and 1 only.
constexpr std::uint8_t garilMultiLeadDamageWeight(unsigned dragonQuadrant,unsigned orientation) {
    return ((dragonQuadrant+4u-orientation)&3u)==2u?0x14:0x0A;
}
// 06055B10..52: priority is death, then attacks 1, 2, and 3.
inline void garilMultiLeadSelectIdleMode(GarilMultiLead& lead) {
    const unsigned next=(lead.flags&2u)?11u:(lead.flags&4u)?1u:(lead.flags&8u)?2u:(lead.flags&16u)?3u:0u;
    if(next) {lead.mode=std::uint8_t(next);lead.phase=0;}
}
struct GarilMultiLeadScaleEvents {std::uint16_t attachmentAnimationKey{};bool advanceAttachment{};};
// 060573CE..060574E4: target scale and attachment animation change at
// original HP thresholds. 06061B78 suppresses both updates during flag 80.
inline GarilMultiLeadScaleEvents garilMultiLeadStepScale(GarilMultiLead& lead,
    std::int16_t hp,bool engineFrozen) {
    if(engineFrozen)return {};
    const std::uint8_t tier=hp<19?3:hp<38?2:hp<76?1:0;
    constexpr std::int32_t scales[]{0x10000,0x13333,0x16666,0x19999};
    constexpr std::uint16_t keys[]{0,0x23C,0x240,0x244};
    GarilMultiLeadScaleEvents events{0,true};
    // >=76 changes scale target only; native code does not reset tier or animation.
    if(tier && tier!=lead.attachmentTier) {lead.attachmentTier=tier;events.attachmentAnimationKey=keys[tier];}
    const auto spring=formationMultiply(0x7AE,formationSubtract(scales[tier],lead.scale));
    const auto damping=formationMultiply(0x1999,lead.scaleVelocity);
    lead.scaleVelocity=formationAdd(lead.scaleVelocity,formationSubtract(spring,damping));
    lead.scale=formationAdd(lead.scale,lead.scaleVelocity);
    return events;
}
struct GarilMultiLeadDeathEvents {bool meterDefeated{},retireTargets{},debris{},hideModels{};};
// 06056F2C..060570AA. The debris wrapper owns creation of the copied
// bone data and effects; this routine preserves native flags and timing.
inline GarilMultiLeadDeathEvents garilMultiLeadStepDeath(GarilMultiLead& lead) {
    GarilMultiLeadDeathEvents events{};
    switch(lead.phase) {
    case 0:
        events={true,true,true,true};lead.timer=0;++lead.phase;break;
    case 1:
        lead.timer=lead.timer==-32768?32767:std::int16_t(lead.timer-1);
        if(lead.timer<0){lead.flags|=0x400u;lead.timer=150;++lead.phase;}
        break;
    case 2: ++lead.phase;break;
    case 3: lead.flags|=0x40u;++lead.phase;break;
    default: break;
    }
    return events;
}
} // namespace lagi
