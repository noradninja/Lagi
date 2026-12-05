#pragma once

namespace lagi {
// MAIN 0600BA00: stage new level and neutral cursors before constructing
// the new dragon; only after construction call 0600F908, copy cursors and
// archetype to its work area, and refill current HP/BP to the new maxima.
// This is a synchronous host transaction; never keep it across scheduler
// ticks. The caller must preflight model/texture ownership before staging.
template<class Stats>
class BossGrowthStatsTransaction {
public:
    explicit BossGrowthStatsTransaction(Stats& stats):stats_(stats),before_(stats){}
    BossGrowthStatsTransaction(const BossGrowthStatsTransaction&)=delete;
    BossGrowthStatsTransaction& operator=(const BossGrowthStatsTransaction&)=delete;
    ~BossGrowthStatsTransaction(){if(staged_&&!committed_)stats_=before_;}
    bool stage(unsigned current,unsigned next){
        if(staged_ || current>=5 || next!=current+1 || unsigned(stats_.m1_dragonLevel)!=current)return false;
        level_=next;staged_=true;
        stats_.m1_dragonLevel=static_cast<decltype(stats_.m1_dragonLevel)>(next);
        stats_.m1A_dragonCursorX=0;stats_.m1C_dragonCursorY=0;
        return true;
    }
    // New dragon identity/linkage and model ownership are checked by the
    // native caller. Recalculate is the existing updateDragonStatsFromLevel.
    template<class Dragon,class Recalculate>
    bool commit(Dragon& dragon,Recalculate recalculate){
        if(!staged_ || committed_ || unsigned(dragon.mC_dragonType)!=level_ ||
           unsigned(stats_.m1_dragonLevel)!=level_)return false;
        recalculate();
        dragon.m10_cursorX=stats_.m1A_dragonCursorX;
        dragon.m12_cursorY=stats_.m1C_dragonCursorY;
        dragon.m1C_dragonArchetype=stats_.mB6_dragonArchetype;
        stats_.m10_currentHP=stats_.mB8_maxHP;
        stats_.m14_currentBP=stats_.mBA_maxBP;
        committed_=true;return true;
    }
private:
    Stats& stats_;
    const Stats before_;
    unsigned level_{};
    bool staged_{},committed_{};
};
}
