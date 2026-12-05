#pragma once
#include <cstdint>

namespace lagi {
// BTL_A3 06060D7C. Each phase3 tick advances ONE shared counter;
// the subphase transitions below do not reset it. Native services must
// provide resource readiness, morph/pose operations and actual camera work.
struct BossGrowthTimeline {
    unsigned phase{},subphase{};
    std::int32_t frame{};
    std::uint8_t stagedLevel{};
    bool finished{},fault{},followupDone{};
};
// 06060D32 -> 06035664: signed fixed-point divide, then 1-ratio.
// Authored calls supply nonnegative frame offsets and durations 40/80.
constexpr std::int32_t bossGrowthMorphWeight(std::int32_t elapsed,std::int32_t duration) {
    return 0x10000-static_cast<std::int32_t>((std::int64_t(elapsed)*0x10000)/duration);
}
// Hook contract: false from a start/commit operation is a host failure;
// false from a readiness poll means wait. Void hooks can set s.fault.
// Stop immediately after a failed hook, including within a single update.
// No live game state is modified by this helper itself.
template<class Hooks>
void stepBossGrowthTimeline(BossGrowthTimeline& s,Hooks& h) {
    if(s.finished || s.fault)return;
    constexpr int followupFrame=340;
    auto morph=[&](int elapsed,int duration){
        h.morph(bossGrowthMorphWeight(elapsed,duration));
        if(!s.fault)h.requestFrameRetention();
    };
    auto pulse=[&](bool sound){h.triggerDragonEffect();if(sound && !s.fault)h.playPulseSound();};
    switch(s.phase) {
    case 0: // 06060DC6
        if(!h.beginChangeResource()){s.fault=true;return;}
        s.phase=1;return;
    case 1: // 06060E02
        if(!h.changeResourceReady() || s.fault)return;
        if(!h.prepareNextDragon()){s.fault=true;return;}
        s.phase=2;return;
    case 2: // 06060E5C
        if(!h.nextDragonReady() || s.fault)return;
        s.frame=0;s.phase=3;s.subphase=0;
        if(!h.beginCameraAndMorph())s.fault=true;
        return;
    case 3: // 06060F04; increment precedes jump-table dispatch
        ++s.frame;
        switch(s.subphase) {
        case 0:
            if(s.frame<3)return;
            if(s.frame==3)pulse(false);
            if(s.fault)return;
            if(s.frame==43)++s.subphase;
            morph(s.frame-3,40);return;
        case 1:
            if(s.frame<46)return;
            if(s.frame==46)pulse(true);
            if(s.fault)return;
            if(s.frame==48)++s.subphase;
            h.morph(0x10000);return;
        case 2:
            morph(s.frame-48,40);
            if(!s.fault && s.frame==88)++s.subphase;
            return;
        case 3:
            if(s.frame<91)return;
            if(s.frame==91)pulse(true);
            if(s.fault)return;
            if(s.frame==93)++s.subphase;
            h.morph(0x10000);return;
        case 4:
            morph(s.frame-93,40);
            if(!s.fault && s.frame==133)++s.subphase;
            return;
        case 5:
            if(s.frame<136)return;
            if(s.frame==136)pulse(true);
            if(s.fault)return;
            if(s.frame==140)++s.subphase;
            h.morph(0x10000);return;
        case 6:
            morph(s.frame-140,80);
            if(s.fault)return;
            if(s.frame==180 && !h.beginGrowthEffect()){s.fault=true;return;}
            if(!s.fault && s.frame==220)++s.subphase;
            return;
        case 7: // 060610C4 starts replacement MCB/CGB requests
            if(!h.beginReplacement()){s.fault=true;return;}
            ++s.subphase;return;
        case 8: // 060610D4: original two-file poll has a latched extra tick
            // Leave one tick for the commit before the scheduled followup.
            if(s.frame>=followupFrame-1){s.fault=true;return;}
            if(!h.replacementReady() || s.fault)return;
            ++s.subphase;h.clearDragonChangeFlag();return;
        case 9: // 060610FE: commit only AFTER readiness
            if(!h.commitDragon(s.stagedLevel)){s.fault=true;return;}
            if(s.fault)return;
            ++s.subphase;h.playGrowthCompleteSound();return;
        case 10:
            // Exact equality in original. A late async load can miss these
            // boundaries; report that as a fault instead of skipping scenes.
            if(s.frame==followupFrame) {
                if(!h.specialResultFollowup()){s.fault=true;return;}
                s.followupDone=!s.fault;
            } else if(s.frame>followupFrame && !s.followupDone) {s.fault=true;return;} else if(s.frame==346) {
                if(!h.restoreCamera()){s.fault=true;return;}
                if(s.fault)return;
                s.phase=4;s.frame=0;
            } else if(s.frame>346)s.fault=true;
            return;
        default:s.fault=true;return;
        }
    case 4: // 0606123C: subtract angle, then OLD counter >90
        h.advanceExitAngle(-0xb60b6);
        if(s.fault)return;
        if(s.frame++>90) {
            if(!h.beginBattleEnd()){s.fault=true;return;}
            if(s.fault)return;
            h.releaseChangeResource();s.finished=!s.fault;
        }
        return;
    default:s.fault=true;return;
    }
}
}
