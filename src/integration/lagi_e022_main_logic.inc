#include "lagi/native_e022_main_logic.h"
#include "lagi/native_e022_control.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e021_dispatch_gate.h"
namespace {
struct E022MainLogicState {
    s_workArea* owner{};
    sTownOverlay* overlay{};
    sMainLogic* task{};
    bool fault{},stopping{},retired{};
} e022MainLogic;
bool e022LogicChild(const void* root,const void* child,bool allowFinished=false){
    auto* p=lagi::tasks::find_linked_work_area_task(root);auto* t=lagi::tasks::find_linked_work_area_task(child);
    if(!p||p->isFinished()||!t||(!allowFinished&&t->isFinished()))return false;
    for(auto* c=p->m4_pSubTask;c;c=c->m0_pNextTask)if(c==t)return true;
    return false;
}
bool e022LogicScene(s_workArea* owner,sTownOverlay* overlay){
    return owner&&owner==townDebugTask2&&overlay&&overlay==gCurrentTownOverlay&&
        overlay->m_name=="TWN_E022.PRG"&&overlay->m_base==0x06054000&&overlay->m_dataSize==49208&&overlay->m_data&&
        lagi::e021DispatchGate.ownsE022(gModuleManager,owner)&&e022LogicChild(gModuleManager,owner);
}
void disposeE022MainLogic(void* area){
    auto* self=static_cast<sMainLogic*>(area);auto& s=e022MainLogic;
    if(s.task==self){
        if(!s.stopping||lagi::tasks::find_linked_work_area_task(self))s.fault=true;
        s.task=nullptr;s.retired=true;
    }
    if(twnMainLogicTask==self)twnMainLogicTask=nullptr;
    self->~sMainLogic();s_workArea::operator delete(self);
}
}
s_workArea* lagiCreateE022MainLogic(s_workArea* owner){
    auto& s=e022MainLogic;
    if(s.owner||!e022LogicScene(owner,gCurrentTownOverlay)||!(npcData0.mFC&8)||enableDebugTask||
       lagi::tasks::find_linked_work_area_task(twnMainLogicTask))return nullptr;
    s.owner=owner;s.overlay=gCurrentTownOverlay;
    auto* task=static_cast<sMainLogic*>(startMainLogic(owner));s.task=task;
    if(!task){s.fault=true;s.retired=true;return nullptr;}
    lagi::tasks::register_work_area_disposer(task,&disposeE022MainLogic);
    if(task!=twnMainLogicTask||!e022LogicChild(owner,task)||task->m14_EdgeTask||
       task->m_UpdateMethod!=&sMainLogic::Update||task->m_DrawMethod!=&sMainLogic::Draw||
       !lagiBeginE022Controls(owner,s.overlay)){s.fault=true;return nullptr;}
    return task;
}
bool lagiE022MainLogicAllows(sMainLogic* task){
    auto& s=e022MainLogic;
    const bool scene=gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E022.PRG";
    if(!scene&&(!s.task||s.task!=task))return true; // unchanged other towns
    // Original E022 script is input-locked and has no walking Edge. The
    // interactive LCS/debug paths differ from Ruins and are NOT delegated.
    if(s.task==task&&!s.fault&&!s.stopping&&e022LogicScene(s.owner,s.overlay)&&
       task==twnMainLogicTask&&e022LogicChild(s.owner,task)&&!task->m14_EdgeTask&&
       (npcData0.mFC&8)&&!(task->m4_flags&0x10000000)&&!enableDebugTask)return true;
    if(s.owner&&!s.stopping)s.fault=true;
    return false;
}
bool lagiE022MainLogicFault(s_workArea* owner){
    const auto& s=e022MainLogic;
    return !owner||owner!=s.owner||s.fault||(!s.stopping&&(!s.task||s.task!=twnMainLogicTask||!e022LogicChild(owner,s.task)));
}
bool lagiStopE022MainLogic(s_workArea* owner){
    auto& s=e022MainLogic;
    if(!owner||owner!=s.owner)return false;
    if(s.retired)return true;
    auto* t=lagi::tasks::find_linked_work_area_task(s.task);
    if(!t||!e022LogicChild(owner,s.task,true)){s.fault=true;return false;}
    if(t->m4_pSubTask)return false; // stream must actually unlink first
    if(!s.stopping&&t->isFinished())s.fault=true;
    s.stopping=true;t->markFinished();return true;
}
bool lagiE022MainLogicRetired(s_workArea* owner,bool& fault){
    auto& s=e022MainLogic;
    if(!owner||owner!=s.owner||!s.retired||s.task)return false;
    fault=s.fault;s={};return true;
}

bool lagiE022MainLogicAcquired(s_workArea* owner){return owner&&e022MainLogic.owner==owner;}

bool lagiFreezeE022MainLogic(s_workArea* owner){
    auto& s=e022MainLogic;
    if(!owner||owner!=s.owner)return false;
    if(s.retired)return true;
    if(!s.task||s.task!=twnMainLogicTask||!e022LogicChild(owner,s.task,true))return false;
    s.task->m_UpdateMethod=nullptr;s.task->m_DrawMethod=nullptr;return true;
}
