#pragma once
#include "lagi/garil_multi_lead.h"

namespace lagi {
using GarilLeadVector = std::array<std::int32_t,3>;
// 06055E48..06055F46. The authored distance is indexed by absolute
// orientation, not the player's relative quadrant. Only X/Z get center offsets.
inline GarilLeadVector garilMultiLeadShotTarget(unsigned orientation,
    const GarilLeadVector& dragon,const GarilLeadVector& center,std::int32_t distance) {
    auto target=dragon;
    switch(orientation&3u) {
    case 0: target[2]=formationAdd(target[2],distance); break;
    case 1: target[0]=formationAdd(target[0],distance); break;
    case 2: target[2]=formationSubtract(target[2],distance); break;
    case 3: target[0]=formationSubtract(target[0],distance); break;
    }
    target[0]=formationAdd(target[0],center[0]);
    target[2]=formationAdd(target[2],center[2]);
    return target;
}
// 06055DE8..06055E36. Consume clockwise first, then counterclockwise.
inline void garilMultiLeadConsumeTurn(GarilMultiLead& lead) {
    if(lead.flags&0x2000u) {lead.flags&=~0x2000u;lead.orientation=(lead.orientation+1u)&3u;}
    if(lead.flags&0x4000u) {lead.flags&=~0x4000u;lead.orientation=(lead.orientation+3u)&3u;}
}
// 06055B56..06055F96. Service callbacks bind to the native animation,
// camera, quadrant and projectile tasks. No substitute timer for a shot.
// phase 4 deliberately polls even on the launch update. Animation frame
// is read AFTER an animation replacement, matching the native fallthrough.
template<class Services>
void garilMultiLeadAttackOne(GarilMultiLead& lead,Services& s) {
    s.advanceAnimation();
    s.ambientEffect(); // 06055FAA, including its native RNG calls
    switch(lead.phase) {
    case 0:
        s.beginCamera(lead.orientation); ++lead.phase; break;
    case 1:
        if(s.engineReady()) ++lead.phase;
        break;
    case 2:
        s.setAnimation(0x220); ++lead.phase; break;
    case 3:
        if(s.animationFinished()) {s.setAnimation(0x22C);s.clearShot();++lead.phase;}
        break;
    case 4:
        if(s.animationFinished()) {s.setAnimation(0x210);garilMultiLeadConsumeTurn(lead);++lead.phase;}
        if(s.animationFrame()==29) {s.launchShot(lead.orientation);s.playSound(0x6A);}
        s.shotActive();
        break;
    case 5:
        if(!s.shotActive()) {lead.flags&=~0xCu;s.releaseCamera();++lead.phase;}
        break;
    case 6:
        lead.mode=0;lead.phase=0;break;
    default: break;
    }
}
} // namespace lagi
