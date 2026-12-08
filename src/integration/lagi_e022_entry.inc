#include "lagi/native_e022_entry.h"
#include "lagi/native_e022_tasks.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/e022_startup_preflight.h"
namespace {
bool e022EntryLinked(const void* area){auto* t=lagi::tasks::find_linked_work_area_task(area);return t&&!t->isFinished();}
bool e022EntryChild(const void* root,const void* area){
    auto* r=lagi::tasks::find_linked_work_area_task(root);auto* t=lagi::tasks::find_linked_work_area_task(area);
    if(!r||r->isFinished()||!t||t->isFinished())return false;
    for(auto* c=r->m4_pSubTask;c;c=c->m0_pNextTask)if(c==t)return true;
    return false;
}
bool e022DramTableMatches(){
    using P=lagi::E022StartupPlan;
    if(dramAllocatorEnd.size()!=P::names.size())return false;
    for(unsigned i=0;i<P::names.size();++i){const auto& f=dramAllocatorEnd[i];
        if(f.mFileName!=P::names[i]||f.m4_fileSize!=static_cast<s32>(P::sizes[i])||f.m8_refcount||f.mC_fileBundle)return false;
    }
    return true;
}
}
bool lagiAssembleE022TownEntry(townDebugTask2Function* parent,sTownOverlay* overlay,unsigned arg,const lagi::E022EntryHooks& hooks,lagi::E022TownEntry& state){
    using Stage=lagi::E022EntryStage;using P=lagi::E022StartupPlan;
    if(state.owner||state.attempted||state.fault||!parent||parent!=townDebugTask2||arg||
       !lagi::e021DispatchGate.ownsE022(gModuleManager,parent)||!e022EntryChild(gModuleManager,parent)||
       !overlay||overlay->m_name!="TWN_E022.PRG"||overlay->m_base!=P::base||overlay->m_dataSize!=49208||!overlay->m_data||
       overlay->mTownSetups.size()!=1||!overlay->mTownSetups[0]||
       e022EntryLinked(currentResTask)||e022EntryLinked(twnMainLogicTask)||e022EntryLinked(cameraTaskPtr)||
       !gDragonState||!e022EntryLinked(gDragonState)||!hooks.prepareAudio||!hooks.createMainLogic||!hooks.verifiedOverlay||!hooks.verifiedOverlay(overlay))return false;
    state.owner=parent;state.overlay=overlay;state.previousOverlay=gCurrentTownOverlay;
    state.previousDram=dramAllocatorHead;state.previousVdp1=vdp1AllocatorHead;gCurrentTownOverlay=overlay;
    // A failing legacy call can already have mutated state. Record attempted
    // first and leave all handles in the journal for coordinated teardown.
    auto run=[&](Stage s,auto op){state.attempted|=lagi::e022EntryBit(s);if(!op()){state.fault=true;return false;}state.completed|=lagi::e022EntryBit(s);return true;};
    if(!run(Stage::Audio,[&]{return hooks.prepareAudio(parent,overlay);}))return false;
    if(!run(Stage::Clip,[&]{auto& c=graphicEngineStatus.m405C;c.m10_nearClipDistance=0x800;c.m30_oneOverNearClip=FP_Div(0x10000,c.m10_nearClipDistance);c.m14_farClipDistance=0x200000;c.m38_oneOverFarClip=FP_Div(0x8000,c.m14_farClipDistance);c.m34_oneOverFarClip256=c.m38_oneOverFarClip<<8;return true;}))return false;
    if(!run(Stage::Dram,[&]{const char* names[P::names.size()+1]{};for(unsigned i=0;i<P::names.size();++i)names[i]=P::names[i];initDramAllocator(parent,townBuffer,sizeof(townBuffer),names);state.dram=dramAllocatorHead;return state.dram&&state.dram!=state.previousDram&&e022DramTableMatches();}))return false;
    if(!run(Stage::Vdp1,[&]{initVdp1Ram(parent,0x25c18800,0x63800);state.vdp1=vdp1AllocatorHead;return state.vdp1&&state.vdp1!=state.previousVdp1;}))return false;
    if(!run(Stage::Register,[&]{registerNpcs(overlay->mTownSetups,overlay->getSaturnPtr(0x06054158),arg);return true;}))return false;
    if(!run(Stage::Script,[&]{startScriptTask(parent);state.script=currentResTask;return e022EntryChild(parent,state.script);}))return false;
    if(!run(Stage::Display,[&]{return lagiBeginE022DisplayTasks(parent,overlay);}))return false;
    if(!run(Stage::Background,[&]{state.background=lagiCreateE022Background(parent,overlay);return e022EntryChild(parent,state.background);}))return false;
    if(!run(Stage::MainLogic,[&]{state.mainLogic=hooks.createMainLogic(parent);return state.mainLogic==twnMainLogicTask&&e022EntryChild(parent,state.mainLogic);}))return false;
    if(!run(Stage::Projection,[&]{initVDP1Projection(0x01c71c71,0);return true;}))return false;
    if(!run(Stage::Camera,[&]{state.camera=lagiCreateE022Camera(parent,overlay);return state.camera==cameraTaskPtr&&e022EntryChild(parent,state.camera);}))return false;
    return run(Stage::Dragon,[&]{updateDragonIfCursorChanged(1);return gDragonState&&e022EntryLinked(gDragonState)&&gDragonState->mC_dragonType==1;});
}
