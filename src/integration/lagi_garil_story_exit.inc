#include "lagi/garil_story_exit.h"
#include "lagi/native_task_disposal.h"

// ModuleManager can retain the legacy work-area address after scheduler
// unlink. Never dereference that stale task pointer on this story route.
static bool lagiModuleOverlayFinished(s_moduleManager* owner){
    if(gGameStatus.m4_gameStatus==lagi::garilStoryBattleStatus){
        auto* task=lagi::tasks::find_linked_work_area_task(owner->m8);
        return !task || task->isFinished();
    }
    return owner->m8->getTask()->isFinished();
}

static bool lagiHoldGarilStoryExit(s_moduleManager* owner){
    if(gGameStatus.m4_gameStatus!=lagi::garilStoryBattleStatus)return false;
    const auto* managerTask=lagi::tasks::find_linked_work_area_task(gBattleManager);
    const bool managerRetired=managerTask && !managerTask->isFinished() &&
        gBattleManager->m0_status==1 && !gBattleManager->m10_battleOverlay;
    const bool moduleRetired=!lagi::tasks::find_linked_work_area_task(owner->m8);
    const auto decision=lagi::garilStoryExitDecision(gGameStatus.m4_gameStatus,
        gGameStatus.m8_nextGameStatus,managerRetired,moduleRetired,
        managerRetired?gBattleManager->mE:-1,mainGameState.getBit(lagi::garilStoryVictoryBit));
    if(decision==lagi::GarilStoryExit::Defeat)return false; // original game-over branch
    if(decision==lagi::GarilStoryExit::Victory){
        // MAIN status0B exit, not a synthesized encounter-completion flag.
        exitMenuTaskSub1TaskDrawSub1(owner,lagi::garilStoryBattleStatus);
        lagi::platform::logging::writef("[GarilStoryExit] status0B completed; status0C pending native TWN_E021 loader\n");
    }
    // E021 has no native loader in the supplied tree. Retain the original
    // queued status until that adapter exists. Do not fall back to field or
    // another town, and do not call the exit handler a second time.
    return true;
}
