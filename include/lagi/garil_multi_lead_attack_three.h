#pragma once
#include "lagi/garil_multi_lead_attack_one.h"

namespace lagi {
struct GarilMultiLeadAttackThreeState {
    std::uint32_t cameraAngle{};
    std::uint16_t effectFrame{};
    std::int16_t repeats{};
};
// 06056918..06056980 and 06056A2C..06056A96. Native COMMON sine and
// cosine are separate callbacks. Keep the reference height from the caller.
template<class Sin,class Cos>
GarilLeadVector garilMultiLeadOrbitReference(const GarilMultiLead& lead,
    std::uint32_t angle,std::int32_t referenceY,Sin&& sine,Cos&& cosine) {
    const unsigned a=((angle+(std::uint32_t(lead.orientation&3u)<<26))>>16)&0xFFFu;
    return {formationAdd(lead.world[0],formationMultiply(0x28000,sine(a))),referenceY,
        formationAdd(lead.world[2],formationMultiply(0x28000,cosine(a)))};
}
// 060568D0..06056D56. Native screen/matrix/attachment operations are
// deliberately routed through services, in the original call order.
template<class Services>
void garilMultiLeadAttackThree(GarilMultiLead& lead,GarilMultiLeadAttackThreeState& a,Services& s) {
    s.advanceAnimation();
    if(lead.phase!=5) {
        s.stepOrbitCamera(lead,a.cameraAngle,0x199);
        a.cameraAngle+=0xB60B6u;
        s.updateCamera();
    }
    switch(lead.phase) {
    case 0: {
        const bool neg=(std::uint32_t(s.random())&0x08000000u)!=0;
        const auto word=std::uint32_t(s.random());
        a.cameraAngle=neg?word|0xF0000000u:word&0x0FFFFFFFu;
        s.beginOrbitCamera(lead,a.cameraAngle);++lead.phase;break;
    }
    case 1: if(s.engineReady())++lead.phase;break;
    case 2:
        s.setAnimation(0x214);s.playSound(0x6F);s.beginSpecialEffect();s.hideAttachment(true);
        a.effectFrame=0;a.repeats=4;++lead.phase;break;
    case 3: {
        const unsigned i=a.effectFrame++&7u;
        s.stepSpecialEffect(i,0xA000);
        if(s.animationFinished()) {
            a.repeats=a.repeats==-32768?32767:std::int16_t(a.repeats-1);
            if(a.repeats<0) {s.endSpecialEffect();s.hideAttachment(false);s.setAnimation(0x210);++lead.phase;}
            if(a.repeats==2){lead.flags|=0x800u;s.updateCamera();}
        }
        break;
    }
    case 4:lead.flags&=~0x10u;++lead.phase;break;
    case 5:lead.mode=0;lead.phase=0;break;
    default:break;
    }
}
} // namespace lagi
