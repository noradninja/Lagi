#include "lagi/native_e021_teardown.h"
#include "lagi/native_e021_stream_close.h"
#include "lagi/native_e021_audio.h"
namespace {
struct E021TownTeardownServices {
    townDebugTask2Function* parent;
    const lagi::E021TownEntry& entry;
    s_task* root()const{return lagi::tasks::find_linked_work_area_task(parent);}
    bool closeStream(){
        auto* task=root();if(!task||task->isFinished())return false;
        // Pause direct children BEFORE closing: the scheduler skips their
        // entire subtrees until the next owner update marks them finished.
        for(auto* child=task->m4_pSubTask;child;child=child->m0_pNextTask)child->markPaused();
        return lagiQuiesceE021Cutscene(parent);
    }
    bool stopChildren(){
        auto* task=root();if(!task||task->isFinished())return false;
        for(auto* child=task->m4_pSubTask;child;child=child->m0_pNextTask)child->markFinished();
        return true;
    }
    bool childrenUnlinked(){auto* task=root();return task&&!task->isFinished()&&!task->m4_pSubTask;}
    lagi::E021AudioPhase audioPhase(){return lagiE021AudioPhase(entry.token.generation);}
    bool workerAvailable(){return lagiE021AudioWorkerAvailable();}
    bool queueRetire(bool success){return lagiQueueE021RetireAudio(entry.token.generation,success);}
    bool releaseResources(){
        using Stage=lagi::E021EntryStage;
        if(!childrenUnlinked()||!lagi::e021DecodedBundles.empty()||gCurrentTownOverlay!=entry.overlay||gCutsceneTask||
            lagi::tasks::find_linked_work_area_task(currentResTask)||lagi::tasks::find_linked_work_area_task(twnMainLogicTask)||
            lagi::tasks::find_linked_work_area_task(cameraTaskPtr)||lagi::tasks::find_linked_work_area_task(townVar0))return false;
        const bool dramOwned=entry.dram&&entry.dram!=entry.previousDram;
        const bool vdp1Owned=entry.vdp1&&entry.vdp1!=entry.previousVdp1;
        // Check both roots and all refcounts before mutating either stack.
        if(dramAllocatorHead!=(dramOwned?entry.dram:entry.previousDram)||
            vdp1AllocatorHead!=(vdp1Owned?entry.vdp1:entry.previousVdp1))return false;
        if(dramOwned){
            if(entry.dram->m10_nextNode!=entry.previousDram)return false;
            for(const auto& file:dramAllocatorEnd)if(file.m8_refcount||file.mC_fileBundle)return false;
        }
        if(vdp1Owned&&entry.vdp1->m0_nextAllocator!=entry.previousVdp1)return false;
        if(dramOwned)freeRamResources(parent);
        if(vdp1Owned)vdp1FreeLastAllocation(parent);
        if(entry.attempted&lagi::e021EntryBit(Stage::Clip))initTownProjection();
        // Native entry register/script/grid globals borrow child work areas.
        // No linked borrower remains. Clear only the town's scene-local state.
        if(entry.attempted&lagi::e021EntryBit(Stage::Register)){
            npcData0.m60_townSetup=nullptr;npcData0.m64_scriptList=nullptr;npcData0.m6C_LCSTargets=nullptr;
            npcData0.m70_npcPointerArray={};npcData0.m160_pEdgePosition=nullptr;
            npcData0.m164_cinematicBars=nullptr;npcData0.m16C_displayStringTask=nullptr;npcData0.m170_multiChoiceTask=nullptr;
            npcData0.mF4=0;
            initTownGrid();gWorldGrid.m38_EnvironmentSetup=nullptr;
            townVar0=nullptr;
        }
        if(entry.attempted&lagi::e021EntryBit(Stage::Script))currentResTask=nullptr;
        if(entry.attempted&lagi::e021EntryBit(Stage::MainLogic))twnMainLogicTask=nullptr;
        if(entry.attempted&lagi::e021EntryBit(Stage::Camera))cameraTaskPtr=nullptr;
        gCurrentTownOverlay=entry.previousOverlay;
        // Parent heap and module manager ownership are NOT released here.
        // Only the eventual scene owner can mark itself finished after Done.
        return true;
    }
    bool retireReceipt(){return lagi::e021NativePlayback.retire(entry.token);}
};
}
lagi::E021TeardownResult lagiServiceE021TownTeardown(townDebugTask2Function* parent,const lagi::E021TownEntry& entry,lagi::E021TownExit& exit,bool abort){
    using R=lagi::E021TeardownResult;using P=lagi::E021TeardownPhase;using S=lagi::E021ScenePhase;
    if(exit.sequence.phase()==P::Done)return exit.result;
    if(!parent||entry.token.owner!=parent||townDebugTask2!=parent)return R::Blocked;
    const auto token=lagi::e021NativePlayback.tokenForOwner(parent);
    if(token.generation!=entry.token.generation||!token.owner)return R::Blocked;
    if(abort){lagi::e021NativePlayback.cancel(token);exit.sequence.fault();}
    if(exit.sequence.phase()==P::Idle){
        const auto phase=lagi::e021NativePlayback.phase();
        if(phase!=S::accepted&&phase!=S::failed&&phase!=S::cancelled)return R::Waiting;
        const bool audioAdmitted=lagiE021AudioPhase(token.generation)!=lagi::E021AudioPhase::Idle||
            (entry.completed&lagi::e021EntryBit(lagi::E021EntryStage::Audio));
        exit.sequence.begin(phase==S::accepted&&!abort,entry.assembled(),audioAdmitted);
    }
    E021TownTeardownServices services{parent,entry};
    exit.result=exit.sequence.tick(services);return exit.result;
}
