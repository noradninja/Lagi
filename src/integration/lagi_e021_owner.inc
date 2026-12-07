#include "lagi/native_e021_owner.h"
#include "kernel/moduleManager.h"
#if LAGI_E021_ACTIVATE
#include "lagi/e021_dispatch_gate.h"
#endif
namespace {
struct E021OwnerState {
    townDebugTask2Function* parent{};
    s_moduleManager* manager{};
    lagi::E021TownEntry entry;
    lagi::E021TownExit exit;
    bool abort{},authorized{},deleted{},reported{},held{};
};
E021OwnerState e021Owner;
void e021OwnerHold(const char* why){
    e021Owner.held=true;
#if LAGI_E021_ACTIVATE
    lagi::e021DispatchGate.fail(e021Owner.manager);
#endif
    if(!e021Owner.reported){
        e021Owner.reported=true;
        lagi::platform::logging::writef("[E021] owner held: %s\n",why);
    }
}
void e021OwnerUpdate(townDebugTask2Function* parent){
    using R=lagi::E021TeardownResult;
    if(parent!=e021Owner.parent||e021Owner.deleted||e021Owner.held||e021Owner.authorized)return;
    if(!e021Owner.entry.token.owner){e021OwnerHold("entry rejected before ownership");return;}
    if(gModuleManager!=e021Owner.manager||e021Owner.manager->m8!=parent||gGameStatus.m8_nextGameStatus){e021Owner.abort=true;}
    const auto audio=lagiE021AudioPhase(e021Owner.entry.token.generation);
    // A worker failure may arrive after script acceptance; the explicit abort
    // keeps that accepted receipt from becoming a successful module exit.
    if(lagi::e021NativePlayback.hasChildFault(e021Owner.entry.token)||audio==lagi::E021AudioPhase::Failed||
        ((e021Owner.entry.completed&lagi::e021EntryBit(lagi::E021EntryStage::Audio))&&!lagiE021AudioWorkerAvailable()))e021Owner.abort=true;
    const auto result=lagiServiceE021TownTeardown(parent,e021Owner.entry,e021Owner.exit,e021Owner.abort);
    if(result==R::Blocked){
        if(!e021Owner.reported){e021Owner.reported=true;lagi::platform::logging::writef("[E021] teardown blocked; retaining owner\n");}
        return; // retry-safe wait, never an authorization
    }
    if(result==R::Failed){e021OwnerHold("scene failed or cancelled; reset required");return;}
    if(result!=R::Succeeded)return;
    auto* task=lagi::tasks::find_linked_work_area_task(parent);
    if(e021Owner.abort||gModuleManager!=e021Owner.manager||e021Owner.manager->m8!=parent||
       !task||task->isFinished()||task->m4_pSubTask||lagi::e021NativePlayback.phase()!=lagi::E021ScenePhase::idle){
        e021OwnerHold("final owner identity or retirement mismatch");return;
    }
    e021Owner.authorized=true;
    task->markFinished();
}
// Azel's scheduler suppresses Update while the cinematic is paused, but
// still calls Draw. Do not advance ordinary playback from this callback.
void e021OwnerDraw(townDebugTask2Function* parent){
    if(!pauseEngine[0]||parent!=e021Owner.parent||!e021Owner.entry.token.owner)return;
    const auto phase=lagi::e021NativePlayback.phase();
    using S=lagi::E021ScenePhase;using A=lagi::E021AudioPhase;
    if(e021Owner.abort||phase==S::accepted||phase==S::failed||phase==S::cancelled||
       lagi::e021NativePlayback.hasChildFault(e021Owner.entry.token)||
       lagiE021AudioPhase(e021Owner.entry.token.generation)==A::Failed||
       !lagiE021AudioWorkerAvailable()||e021Owner.exit.sequence.phase()!=lagi::E021TeardownPhase::Idle)
        e021OwnerUpdate(parent);
}
void e021OwnerDelete(townDebugTask2Function* parent){
    if(parent!=e021Owner.parent)return;
    auto* task=lagi::tasks::find_linked_work_area_task(parent);
    if(!e021Owner.authorized||!task||task->m4_pSubTask||gModuleManager!=e021Owner.manager||e021Owner.manager->m8!=parent||gGameStatus.m8_nextGameStatus){
        e021OwnerHold("unexpected owner Delete; refusing module completion");return;
    }
    clearModuleManagerOverlayTask(parent);
    if(townDebugTask2==parent)townDebugTask2=nullptr;
    e021Owner.deleted=true;
}
void disposeE021Owner(void* area){
    auto* parent=static_cast<townDebugTask2Function*>(area);
    if(parent==e021Owner.parent){
        if(e021Owner.authorized&&e021Owner.deleted&&!e021Owner.held&&!gGameStatus.m8_nextGameStatus&&!lagi::tasks::find_linked_work_area_task(parent)){
#if LAGI_E021_ACTIVATE
            if(!lagi::e021DispatchGate.retire(e021Owner.manager))e021OwnerHold("dispatch retirement mismatch");
            else
#endif
            {
                lagi::platform::logging::writef("[E021] owner retired generation=%llu\n",static_cast<unsigned long long>(e021Owner.entry.token.generation));
                e021Owner={};
            }
        }
        else {
            e021OwnerHold("unexpected owner disposal; refusing module completion");
            // Avoid retaining a dangling borrowed pointer. The manager remains
            // held by its own identity, independently of its m8 field.
            if(gModuleManager==e021Owner.manager&&gModuleManager->m8==parent)gModuleManager->m8=nullptr;
            if(townDebugTask2==parent)townDebugTask2=nullptr;
        }
    }
    parent->~townDebugTask2Function();s_workArea::operator delete(parent);
}
}
s_workArea* lagiStartE021TownOwner(s_workArea* area,unsigned arg){
    // loadTownSub constructs this exact type before calling its overlay start.
    // Never cast a foreign work area or adopt a manager's unrelated child.
    if(!area||area!=townDebugTask2||e021Owner.parent||!gModuleManager)return nullptr;
#if LAGI_E021_ACTIVATE
    if(!lagi::e021DispatchGate.entered(gModuleManager))return nullptr;
#endif
    auto* parent=townDebugTask2;
    auto* task=lagi::tasks::find_linked_work_area_task(parent);
    auto* manager=lagi::tasks::find_linked_work_area_task(gModuleManager);
    if(!task||task->isFinished()||task->m4_pSubTask||!manager||manager->isFinished())return nullptr;
    bool direct=false;for(auto* child=manager->m4_pSubTask;child;child=child->m0_pNextTask)if(child==task){direct=true;break;}
    if(!direct)return nullptr;
    e021Owner.parent=parent;e021Owner.manager=gModuleManager;
    parent->m_UpdateMethod=&e021OwnerUpdate;parent->m_DrawMethod=&e021OwnerDraw;parent->m_DeleteMethod=&e021OwnerDelete;
    lagi::tasks::register_work_area_disposer(parent,&disposeE021Owner);
    if(!lagiAssembleE021TownEntry(parent,arg,e021Owner.entry)){
        e021Owner.abort=true;
        if(!e021Owner.entry.token.owner)e021OwnerHold("mounted scene admission rejected");
    }
    return parent; // retain manager's actual owner, including failed admission
}
bool lagiHoldE021ModuleTransition(s_moduleManager* manager,bool requested){
    if(!manager||manager!=e021Owner.manager||!e021Owner.parent)return false;
    // Hold through Delete and actual unlink, even after m8 becomes null.
    // A pending external transition cannot bypass the owner or manufacture
    // success. Once authorized, the owner is already safely retiring.
    if(requested){
        e021Owner.abort=true;
        if(e021Owner.authorized)e021OwnerHold("external status requested during final unlink");
    }
    return true;
}
