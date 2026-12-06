#include "lagi/garil_story_exit.h"
#include "lagi/native_task_disposal.h"
#if LAGI_E021_ACTIVATE
#include "lagi/e021_dispatch_gate.h"
#endif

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
#if LAGI_E021_ACTIVATE
        if(owner!=gModuleManager||gGameStatus.m2!=0)return true;
#endif
        exitMenuTaskSub1TaskDrawSub1(owner,lagi::garilStoryBattleStatus);
#if LAGI_E021_ACTIVATE
        if(gGameStatus.m8_nextGameStatus==lagi::garilStoryTownStatus&&mainGameState.getBit(lagi::garilStoryModuleBit))
            lagi::e021DispatchGate.queue(owner);
#endif
        lagi::platform::logging::writef("[GarilStoryExit] status0B completed; status0C pending native TWN_E021 loader\n");
    }
#if LAGI_E021_ACTIVATE
    if(decision==lagi::GarilStoryExit::PendingTown&&owner==gModuleManager&&gGameStatus.m2==0&&
        lagi::e021DispatchGate.release(owner,managerRetired,moduleRetired,
            managerRetired&&gBattleManager->mE==0&&mainGameState.getBit(lagi::garilStoryVictoryBit),
            mainGameState.getBit(lagi::garilStoryModuleBit)))return false;
#endif
    // Hold unsupported or unauthenticated pending requests. An opt-in build
    // releases only the manager-bound victory request on a later update.
    return true;
}
