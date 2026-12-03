#include "lagi/native_boss_growth_engine.h"
#include "battle/battleDragon.h"

namespace {
bool triggerGrowthDragonPulse(sBattleOverlayTask& overlay) {
    if(!growthEngineLive(overlay) || !growthEngineLinked(overlay.m18_dragon))return false;
    // 06060F5C/06060F9C/06060FF8/06061060: original status producer.
    // The battleDragon Draw consumer owns pulse timing and lighting.
    overlay.m18_dragon->m1C0_statusModifiers|=0x8000u;
    return true;
}
bool clearGrowthDragonChangeFlag(sBattleOverlayTask& overlay) {
    if(!growthEngineLive(overlay) || !growthEngineLinked(overlay.m18_dragon))return false;
    // 060610EE..060610F8: clear only bit40 after replacement readiness.
    overlay.m18_dragon->m1C4&=~0x40u;
    return true;
}
}
void lagiBindBossGrowthPulseServices(LagiBossGrowthServices& services) {
    services.triggerDragonEffect=&triggerGrowthDragonPulse;
    services.clearDragonChangeFlag=&clearGrowthDragonChangeFlag;
}
