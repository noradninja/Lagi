#include "lagi/garil_multi_lead.h"
#include <cassert>
using namespace lagi;
int main(){
    for(unsigned q=0;q<4;++q)for(unsigned d=0;d<4;++d)assert(garilMultiLeadDamageWeight(d,q)==(((d+4-q)%4==2)?20:10));
    for(unsigned flags=0;flags<32;++flags){GarilMultiLead l{};l.flags=flags;l.phase=7;garilMultiLeadSelectIdleMode(l);const unsigned next=flags&2?11:flags&4?1:flags&8?2:flags&16?3:0;assert(l.mode==next&&l.phase==(next?0:7));}
    GarilMultiLead l{};l.local={0,0,0};l.target={0x10000,-0x10000,0};l.orientation=1;l.flags=0xFFFF0001u;
    garilMultiLeadCommonMotion(l,{0x10000,0x20000,-0x30000});
    assert((l.velocity==std::array<std::int32_t,3>{0x147,-0x147,0}));
    assert((l.world==std::array<std::int32_t,3>{0x10147,0x1FEB9,-0x30000}));
    assert(l.flags==0xFFFD0001u&&l.yaw==0x3D7000&&l.modelFrame==1);
    for(int i=0;i<32;++i)garilMultiLeadCommonMotion(l,{});
    assert(l.modelFrame==0);
    l={};auto e=garilMultiLeadStepScale(l,76,false);assert(e.advanceAttachment&&e.attachmentAnimationKey==0&&l.scale==0x10000);
    e=garilMultiLeadStepScale(l,75,true);assert(!e.advanceAttachment&&l.scale==0x10000&&l.attachmentTier==0);
    e=garilMultiLeadStepScale(l,75,false);assert(e.attachmentAnimationKey==0x23C&&l.attachmentTier==1&&l.scale>0x10000);
    e=garilMultiLeadStepScale(l,38,false);assert(!e.attachmentAnimationKey&&l.attachmentTier==1);
    e=garilMultiLeadStepScale(l,37,false);assert(e.attachmentAnimationKey==0x240&&l.attachmentTier==2);
    e=garilMultiLeadStepScale(l,19,false);assert(!e.attachmentAnimationKey&&l.attachmentTier==2);
    e=garilMultiLeadStepScale(l,18,false);assert(e.attachmentAnimationKey==0x244&&l.attachmentTier==3);
    e=garilMultiLeadStepScale(l,76,false);assert(!e.attachmentAnimationKey&&l.attachmentTier==3);
    l={};l.flags=2;auto d=garilMultiLeadStepDeath(l);assert(d.meterDefeated&&d.retireTargets&&d.debris&&d.hideModels&&l.phase==1&&l.timer==0);
    d=garilMultiLeadStepDeath(l);assert(!d.debris&&l.phase==2&&l.timer==150&&l.flags==0x402);
    d=garilMultiLeadStepDeath(l);assert(l.phase==3&&l.flags==0x402);
    d=garilMultiLeadStepDeath(l);assert(l.phase==4&&l.flags==0x442);
    d=garilMultiLeadStepDeath(l);assert(!d.debris&&l.phase==4&&l.flags==0x442);
}
