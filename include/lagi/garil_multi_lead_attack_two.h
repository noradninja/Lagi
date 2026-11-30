#pragma once
#include "lagi/garil_multi_lead_attack_one.h"

namespace lagi {
// 06056564..06056750. Approach along the dragon's absolute quadrant,
// preserving the other horizontal axis. The two distances are authored
// longs 060AD6CC/060AD6D0, read by the caller from BTL_A5.PRG.
inline void garilMultiLeadRamTarget(GarilMultiLead& lead,unsigned quadrant,
    const GarilLeadVector& dragon,const GarilLeadVector& center,
    std::int32_t horizontal,std::int32_t vertical) {
    const unsigned q=quadrant&3u;
    const unsigned relative=(q+4u-lead.orientation)&3u;
    if(relative!=1u&&relative!=3u)return;
    const unsigned axis=(q&1u)?0u:2u;
    lead.target[1]=formationSubtract(formationSubtract(dragon[1],center[1]),vertical);
    const auto delta=formationSubtract(dragon[axis],center[axis]);
    lead.target[axis]=q<2u?formationSubtract(delta,horizontal):formationAdd(delta,horizontal);
}
// 060563FA..060568CE. Damage is issued at animation frame 14, after
// checking the end-of-animation branch. The native damage call uses
// dragon world position, delta dragon minus lead, 80 damage, type 3, zero tail.
template<class Services>
void garilMultiLeadAttackTwo(GarilMultiLead& lead,Services& s) {
    s.advanceAnimation(); s.focus(lead.world);
    switch(lead.phase) {
    case 0:
        if(s.engineReady()){s.beginRamCamera(s.dragonQuadrant());++lead.phase;}
        break;
    case 1: {
        const unsigned q=s.dragonQuadrant()&3u;
        const unsigned relative=(q+4u-lead.orientation)&3u;
        if(relative==1u||relative==3u) {
            s.setAnimation(relative==1u?0x21C:0x220);
            garilMultiLeadRamTarget(lead,q,s.dragonPosition(),s.battleCenter(),s.ramHorizontal(),s.ramVertical());
        }
        ++lead.phase;
        break;
    }
    case 2:
        if(s.animationFinished()) {s.setAnimation(0x210);lead.target=s.restTarget();s.releaseCamera();++lead.phase;}
        if(s.animationFrame()==14) {
            const auto d=s.dragonPosition();
            const GarilLeadVector delta{formationSubtract(d[0],lead.world[0]),formationSubtract(d[1],lead.world[1]),formationSubtract(d[2],lead.world[2])};
            s.ramDamage(d,delta,80,3,0);
        }
        break;
    case 3:lead.flags&=~0xCu;++lead.phase;break;
    case 4:lead.mode=0;lead.phase=0;break;
    default:break;
    }
}
} // namespace lagi
