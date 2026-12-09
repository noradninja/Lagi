#include "lagi/native_e022_script.h"
#include "lagi/native_e022_control.h"
#include "lagi/native_e022_stream.h"
#include "lagi/native_e022_main_logic.h"
#include "lagi/native_e022_tasks.h"
#include "lagi/native_e022_dragon.h"
#include "lagi/native_e022_startup_audio.h"
#include "lagi/e022_script_contract.h"
#include "lagi/e022_script_lifecycle.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
namespace {
bool e022ScriptScene(){
    auto* t=lagi::tasks::find_linked_work_area_task(townDebugTask2);
    return t&&!t->isFinished()&&gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E022.PRG"&&
        lagi::e021DispatchGate.ownsE022(gModuleManager,townDebugTask2)&&
        lagi::e022ScriptLifecycle.owns(townDebugTask2,gCurrentTownOverlay);
}
bool e022ScriptChildFault(){return npcData0.mF0||lagiE022ControlFault(townDebugTask2)||lagiE022StreamFault(townDebugTask2)||
    lagiE022MainLogicFault(townDebugTask2)||lagiE022DisplayFault(townDebugTask2)||lagiE022DragonFault(townDebugTask2)||
    lagiE022StartupAudioFault(townDebugTask2);}
}
bool lagiBeginE022Script(s_workArea* owner,sTownOverlay* overlay){
    if(!owner||owner!=townDebugTask2||!overlay||overlay!=gCurrentTownOverlay||
       overlay->m_name!="TWN_E022.PRG"||!lagi::e021DispatchGate.ownsE022(gModuleManager,owner))return false;
    return lagi::e022ScriptLifecycle.begin(owner,overlay);
}
void lagiE022ScriptFault(){lagi::e022ScriptLifecycle.report(townDebugTask2);}
bool lagiE022ScriptAllows(const void* overlay,unsigned pc){
    if(!e022ScriptScene()||!lagi::e022ScriptLifecycle.running(townDebugTask2,gCurrentTownOverlay))return false;
    if(overlay!=static_cast<const sSaturnMemoryFile*>(gCurrentTownOverlay)||e022ScriptChildFault()){lagiE022ScriptFault();return false;}
    for(const auto& r:lagi::e022ScriptRecords)if(pc==0x06054000+r.offset)return true;
    lagiE022ScriptFault();return false;
}
void lagiE022ScriptResult(int result){
    if(!e022ScriptScene()||!lagi::e022ScriptLifecycle.observe(townDebugTask2,gCurrentTownOverlay,result))lagiE022ScriptFault();
}
int lagiE022ScriptExit(const void* overlay,unsigned pc){
    if(!e022ScriptScene()||overlay!=static_cast<const sSaturnMemoryFile*>(gCurrentTownOverlay)||e022ScriptChildFault()){
        lagiE022ScriptFault();return -1;
    }
    return lagi::e022ScriptLifecycle.accept(townDebugTask2,gCurrentTownOverlay,pc,lagiE022ControlComplete(townDebugTask2),
        lagiE022StreamAccepted(townDebugTask2)&&lagiE022StartupAudioReady(townDebugTask2))?0:-1;
}
bool lagiE022ScriptAccepted(s_workArea* owner){return lagi::e022ScriptLifecycle.accepted(owner);}
bool lagiE022ScriptFailed(s_workArea* owner){return lagi::e022ScriptLifecycle.fault(owner);}
bool lagiE022ScriptRetired(s_workArea* owner,bool& fault){return lagi::e022ScriptLifecycle.retire(owner,fault);}
