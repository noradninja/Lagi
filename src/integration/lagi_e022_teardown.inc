#include "lagi/native_e022_teardown.h"
#include "lagi/native_e022_script.h"
#include "lagi/native_e022_stream.h"
#include "lagi/native_e022_control.h"
#include "lagi/native_e022_dragon.h"
#include "lagi/native_e022_tasks.h"
#include "lagi/native_e022_main_logic.h"
#include "lagi/native_e022_startup_audio.h"
#include "lagi/e022_script_lifecycle.h"
#include "lagi/e022_actor_registry.h"
#include "lagi/native_e021_bundle_cache.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e021_dispatch_gate.h"
namespace {
bool e022ExitChild(s_task* root,s_task* task){
    if(!root||!task)return false;
    for(auto* c=root->m4_pSubTask;c;c=c->m0_pNextTask)if(c==task)return true;
    return false;
}
bool e022ReleaseTownResources(townDebugTask2Function* parent,const lagi::E022TownEntry& entry){
    using S=lagi::E022EntryStage;
    auto* root=lagi::tasks::find_linked_work_area_task(parent);
    if(!root||root->isFinished()||root->m4_pSubTask||gCurrentTownOverlay!=entry.overlay||gCutsceneTask||
       !lagi::e022Actors.empty()||!lagi::e021DecodedBundles.empty()||
       lagi::tasks::find_linked_work_area_task(currentResTask)||lagi::tasks::find_linked_work_area_task(twnMainLogicTask)||
       lagi::tasks::find_linked_work_area_task(cameraTaskPtr)||lagi::tasks::find_linked_work_area_task(townVar0))return false;
    const bool dramOwned=entry.dram&&entry.dram!=entry.previousDram;
    const bool vdp1Owned=entry.vdp1&&entry.vdp1!=entry.previousVdp1;
    if(dramAllocatorHead!=(dramOwned?entry.dram:entry.previousDram)||vdp1AllocatorHead!=(vdp1Owned?entry.vdp1:entry.previousVdp1))return false;
    if(dramOwned){
        if(entry.dram->m10_nextNode!=entry.previousDram)return false;
        for(const auto& f:dramAllocatorEnd)if(f.m8_refcount||f.mC_fileBundle)return false;
    }
    if(vdp1Owned&&entry.vdp1->m0_nextAllocator!=entry.previousVdp1)return false;
    if(dramOwned)freeRamResources(parent);
    if(vdp1Owned)vdp1FreeLastAllocation(parent);
    if(entry.attempted&lagi::e022EntryBit(S::Clip))initTownProjection();
    if(entry.attempted&lagi::e022EntryBit(S::Register)){
        npcData0.m60_townSetup=nullptr;npcData0.m64_scriptList=nullptr;npcData0.m6C_LCSTargets=nullptr;
        npcData0.m70_npcPointerArray={};npcData0.m160_pEdgePosition=nullptr;
        npcData0.m164_cinematicBars=nullptr;npcData0.m16C_displayStringTask=nullptr;npcData0.m170_multiChoiceTask=nullptr;
        npcData0.mF4=0;
        initTownGrid();gWorldGrid.m38_EnvironmentSetup=nullptr;townVar0=nullptr;
    }
    if(entry.attempted&lagi::e022EntryBit(S::Script))currentResTask=nullptr;
    if(entry.attempted&lagi::e022EntryBit(S::MainLogic))twnMainLogicTask=nullptr;
    if(entry.attempted&lagi::e022EntryBit(S::Camera))cameraTaskPtr=nullptr;
    gCurrentTownOverlay=entry.previousOverlay;
    return true;
}
}
lagi::E022ExitResult lagiServiceE022TownTeardown(townDebugTask2Function* parent,const lagi::E022TownEntry& entry,lagi::E022TownExit& exit,bool abort){
    using P=lagi::E022ExitPhase;using R=lagi::E022ExitResult;
    if(exit.phase==P::Done)return exit.result;
    auto* root=lagi::tasks::find_linked_work_area_task(parent);
    if(!parent||parent!=entry.owner||parent!=townDebugTask2||!root||root->isFinished()||
       gCurrentTownOverlay!=entry.overlay||!lagi::e021DispatchGate.ownsE022(gModuleManager,parent))return R::Blocked;
    if(abort)exit.fault=true;
    if(exit.phase==P::Idle){
        const bool accepted=lagiE022ScriptAccepted(parent);
        if(!exit.fault&&!accepted)return R::Waiting;
        exit.fault=exit.fault||!accepted||!entry.assembled();
        exit.scriptAdmitted=lagi::e022ScriptLifecycle.owns(parent,entry.overlay);
        if(exit.fault)lagiE022ScriptFault();
        // Stop callbacks without pausing their subtrees: marked stream and
        // actor children must still reach their actual Delete/disposer passes.
        if(entry.script){
            auto* task=lagi::tasks::find_linked_work_area_task(entry.script);
            if(task){
                if(currentResTask!=entry.script||!e022ExitChild(root,task))return R::Blocked;
                currentResTask->m_UpdateMethod=nullptr;currentResTask->m_DrawMethod=nullptr;
            }else exit.fault=true;
        }
        if(lagiE022MainLogicAcquired(parent)&&!lagiFreezeE022MainLogic(parent))return R::Blocked;
        if(lagiE022StartupAudioAcquired(parent)&&!lagiFreezeE022StartupAudio(parent,!exit.fault))return R::Blocked;
        exit.phase=P::Stream;
    }
    if(exit.phase==P::Stream){
        if(lagiE022StreamAcquired(parent)){
            if(!exit.streamStopped){if(!lagiQuiesceE022Stream(parent))return R::Blocked;exit.streamStopped=true;}
            bool fault=false;if(!lagiE022StreamRetired(parent,fault))return R::Waiting;exit.fault|=fault;
        }else if(!exit.streamStopped&&!exit.fault)return R::Blocked;
        if(lagiE022DragonAcquired(parent)){
            bool fault=false;if(!lagiE022DragonRetired(parent,fault))return R::Waiting;exit.fault|=fault;
        }else if(!exit.fault)return R::Blocked;
        exit.phase=P::Children;
    }
    if(exit.phase==P::Children){
        if(!exit.displayStopped&&lagiE022DisplayAcquired(parent)){
            if(!lagiStopE022DisplayTasks(parent))return R::Blocked;
            exit.displayStopped=true;
        }
        if(!exit.mainStopped&&lagiE022MainLogicAcquired(parent)){
            if(!lagiStopE022MainLogic(parent))return R::Waiting;
            exit.mainStopped=true;
        }
        // Only now is it safe to finish the remaining native resource/grid
        // tree. It contains no live stream, borrowed dragon or streamed actor.
        for(auto* child=root->m4_pSubTask;child;child=child->m0_pNextTask)child->markFinished();
        if(root->m4_pSubTask)return R::Waiting;
        bool fault=false;
        if(lagiE022DisplayAcquired(parent)){if(!lagiE022DisplayTasksRetired(parent,fault))return R::Blocked;exit.fault|=fault;}
        if(lagiE022MainLogicAcquired(parent)){if(!lagiE022MainLogicRetired(parent,fault))return R::Blocked;exit.fault|=fault;}
        if(lagiE022ControlAcquired(parent)){if(!lagiE022ControlRetired(parent,fault))return R::Blocked;exit.fault|=fault;}
        if(exit.scriptAdmitted){if(!lagiE022ScriptRetired(parent,fault))return R::Blocked;exit.fault|=fault;exit.scriptAdmitted=false;}
        exit.phase=P::Audio;
    }
    if(exit.phase==P::Audio){
        if(lagiE022StartupAudioAcquired(parent)){
            bool fault=false;if(!lagiRetireE022StartupAudio(parent,!exit.fault,fault))return R::Waiting;exit.fault|=fault;
        }else if(!exit.fault)return R::Blocked;
        exit.phase=P::Resources;
    }
    if(exit.phase==P::Resources){
        if(!e022ReleaseTownResources(parent,entry))return R::Blocked;
        exit.phase=P::Done;exit.result=exit.fault?R::Failed:R::Succeeded;
    }
    return exit.result;
}
