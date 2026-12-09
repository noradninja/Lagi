#include "lagi/native_e022_owner.h"
#include "lagi/native_e022_scene.h"
#include "lagi/native_e022_teardown.h"
#include "lagi/native_e022_script.h"
#include "lagi/native_e022_startup_audio.h"
#include "lagi/native_e022_control.h"
#include "lagi/native_e022_stream.h"
#include "lagi/native_e022_dragon.h"
#include "lagi/native_e022_tasks.h"
#include "lagi/native_e022_main_logic.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
namespace {
struct E022OwnerState {
    townDebugTask2Function* parent{};
    s_moduleManager* manager{};
    lagi::E022TownEntry entry;
    lagi::E022TownExit exit;
    bool abort{},authorized{},deleted{},held{},reported{};
} e022Owner;
void e022OwnerHold(const char* why){
    auto& s=e022Owner;s.held=true;
    lagi::e021DispatchGate.failE022(s.manager);
    if(!s.reported){s.reported=true;lagi::platform::logging::writef("[E022] owner held: %s\n",why);}
}
bool e022OwnerCurrent(townDebugTask2Function* parent){
    const auto& s=e022Owner;
    return s.manager&&s.manager==gModuleManager&&s.manager->m8==parent&&townDebugTask2==parent&&
        gGameStatus.m4_gameStatus==0x0d&&!gGameStatus.m8_nextGameStatus&&
        lagi::e021DispatchGate.ownsE022(s.manager,parent);
}
bool e022OwnerChildFault(townDebugTask2Function* parent){
    return lagiE022ScriptFailed(parent)||npcData0.mF0||lagiE022StartupAudioFault(parent)||lagiE022ControlFault(parent)||
        lagiE022StreamFault(parent)||lagiE022DragonFault(parent)||lagiE022DisplayFault(parent)||lagiE022MainLogicFault(parent);
}
void e022OwnerUpdate(townDebugTask2Function* parent){
    using R=lagi::E022ExitResult;using P=lagi::E022ExitPhase;
    auto& s=e022Owner;
    if(parent!=s.parent||s.deleted||s.held||s.authorized)return;
    if(!s.entry.owner){e022OwnerHold("mounted entry rejected");return;}
    if(!e022OwnerCurrent(parent))s.abort=true;
    if(s.exit.phase==P::Idle&&s.entry.assembled()&&e022OwnerChildFault(parent))s.abort=true;
    const auto result=lagiServiceE022TownTeardown(parent,s.entry,s.exit,s.abort);
    if(result==R::Blocked){
        if(!s.reported){s.reported=true;lagi::platform::logging::writef("[E022] teardown blocked; retaining owner\n");}
        return;
    }
    if(result==R::Failed){s.reported=false;e022OwnerHold("scene failed or cancelled; reset required");return;}
    if(result!=R::Succeeded)return;
    auto* task=lagi::tasks::find_linked_work_area_task(parent);
    if(s.abort||!e022OwnerCurrent(parent)||!task||task->isFinished()||task->m4_pSubTask||gCurrentTownOverlay!=s.entry.previousOverlay){
        s.reported=false;e022OwnerHold("final owner identity or retirement mismatch");return;
    }
    s.authorized=true;task->markFinished();
}
void e022OwnerDraw(townDebugTask2Function* parent){
    if(!pauseEngine[0]||parent!=e022Owner.parent||e022Owner.held||!e022Owner.entry.owner)return;
    if(e022Owner.abort||e022Owner.exit.phase!=lagi::E022ExitPhase::Idle||lagiE022ScriptAccepted(parent)||e022OwnerChildFault(parent))e022OwnerUpdate(parent);
}
void e022OwnerDelete(townDebugTask2Function* parent){
    auto& s=e022Owner;
    if(parent!=s.parent)return;
    auto* task=lagi::tasks::find_linked_work_area_task(parent);
    if(!s.authorized||s.abort||!task||task->m4_pSubTask||!e022OwnerCurrent(parent)){
        s.reported=false;e022OwnerHold("unexpected owner Delete");return;
    }
    clearModuleManagerOverlayTask(parent);if(townDebugTask2==parent)townDebugTask2=nullptr;s.deleted=true;
}
void disposeE022Owner(void* area){
    auto* parent=static_cast<townDebugTask2Function*>(area);auto& s=e022Owner;
    if(s.parent==parent){
        const bool unlinked=!lagi::tasks::find_linked_work_area_task(parent);
        const bool managerIdle=s.manager&&s.manager==gModuleManager&&!s.manager->m8&&!townDebugTask2&&
            gGameStatus.m4_gameStatus==0x0d&&!gGameStatus.m8_nextGameStatus;
        if(s.authorized&&s.deleted&&!s.abort&&!s.held&&lagi::e021DispatchGate.retireE022(s.manager,parent,unlinked,managerIdle)){
            lagi::platform::logging::writef("[E022] owner retired; Camp successor permitted\n");s={};
        }else{
            s.reported=false;e022OwnerHold("unexpected owner disposal");
            if(gModuleManager==s.manager&&s.manager->m8==parent)s.manager->m8=nullptr;
            if(townDebugTask2==parent)townDebugTask2=nullptr;
            s.parent=nullptr;
        }
    }
    parent->~townDebugTask2Function();s_workArea::operator delete(parent);
}
}
s_workArea* lagiStartE022TownOwner(s_workArea* area,unsigned arg){
    auto& s=e022Owner;
    if(!area||area!=townDebugTask2||arg||s.manager||!gModuleManager||gGameStatus.m4_gameStatus!=0x0d||
       lagi::e021DispatchGate.phase()!=lagi::E021DispatchPhase::E022Entered)return nullptr;
    auto* parent=townDebugTask2;auto* task=lagi::tasks::find_linked_work_area_task(parent);
    auto* manager=lagi::tasks::find_linked_work_area_task(gModuleManager);
    if(!task||task->isFinished()||task->m4_pSubTask||!manager||manager->isFinished())return nullptr;
    bool direct=false;for(auto* c=manager->m4_pSubTask;c;c=c->m0_pNextTask)if(c==task)direct=true;
    if(!direct||!lagi::e021DispatchGate.bindE022Owner(gModuleManager,parent,direct,true))return nullptr;
    s.parent=parent;s.manager=gModuleManager;
    parent->m_UpdateMethod=&e022OwnerUpdate;parent->m_DrawMethod=&e022OwnerDraw;parent->m_DeleteMethod=&e022OwnerDelete;
    lagi::tasks::register_work_area_disposer(parent,&disposeE022Owner);
    if(!lagiAssembleE022NativeEntry(parent,arg,s.entry)){
        s.abort=true;if(!s.entry.owner)e022OwnerHold("mounted scene admission rejected");
    }
    return parent;
}
bool lagiHoldE022ModuleTransition(s_moduleManager* manager,bool requested){
    auto& s=e022Owner;
    if(!manager||manager!=s.manager)return false;
    if(requested){s.abort=true;if(s.authorized&&!s.held){s.reported=false;e022OwnerHold("external status requested during final unlink");}}
    return s.parent||s.held;
}
