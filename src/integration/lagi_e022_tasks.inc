#include "lagi/native_e022_tasks.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/e022_background.h"
namespace {
struct E022BackgroundTask;
struct E022DisplayTasks {
    s_workArea* owner{};
    const void* manager{};
    sTownOverlay* overlay{};
    E022BackgroundTask* background{};
    sCameraTask* camera{};
    bool fault{},stopping{};
} e022Display;
bool e022DirectChild(const void* parent,const void* area,bool allowFinished=false){
    auto* root=lagi::tasks::find_linked_work_area_task(parent);
    auto* task=lagi::tasks::find_linked_work_area_task(area);
    if(!root||root->isFinished()||!task||(!allowFinished&&task->isFinished()))return false;
    for(auto* child=root->m4_pSubTask;child;child=child->m0_pNextTask)if(child==task)return true;
    return false;
}
bool e022DisplayLive(s_workArea* parent,sTownOverlay* overlay){
    return parent&&parent==townDebugTask2&&parent==e022Display.owner&&
        gModuleManager==e022Display.manager&&lagi::e021DispatchGate.ownsE022(gModuleManager,parent)&&
        overlay&&overlay==e022Display.overlay&&overlay==gCurrentTownOverlay&&overlay->m_name=="TWN_E022.PRG"&&
        !e022Display.fault&&!e022Display.stopping&&e022DirectChild(gModuleManager,parent);
}
struct E022BackgroundTask final:s_workAreaTemplateWithArg<E022BackgroundTask,sTownOverlay*> {
    s_workArea* owner{};
    sTownOverlay* overlay{};
    lagi::E022BackgroundFrame frame{};
    bool initialized{};
    static void Init(E022BackgroundTask* self,sTownOverlay* scene){
        self->owner=e022Display.owner;self->overlay=scene;
        self->initialized=e022DisplayLive(self->owner,scene)&&e022DirectChild(self->owner,self)&&lagiInitializeE022Background(*scene);
        if(!self->initialized){e022Display.fault=true;self->getTask()->markFinished();}
    }
    static bool live(E022BackgroundTask* self){
        if(self->initialized&&e022Display.background==self&&e022DisplayLive(self->owner,self->overlay)&&e022DirectChild(self->owner,self))return true;
        if(!e022Display.stopping)e022Display.fault=true;
        self->getTask()->markFinished();return false;
    }
    static void Update(E022BackgroundTask* self){if(live(self))lagiUpdateE022Background(self->frame);}
    static void Draw(E022BackgroundTask* self){
        if(!live(self))return;
        auto& f=self->frame;
        for(unsigned i=0;i<3;++i){
            f.position[i]=cameraProperties2.m0_position[i].asS32();
            f.rotation[i]=std::int32_t(static_cast<s16>(cameraProperties2.mC_rotation[i]))*65536;
        }
        getVdp1ClippingCoordinates(f.clipping);
        getVdp1ProjectionParams(&f.projection[0],&f.projection[1]);
        if(!lagiDrawE022Background(f)){e022Display.fault=true;self->getTask()->markFinished();}
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){
        static TypedTaskDefinition def={&Init,&Update,&Draw,nullptr};return &def;
    }
};
void disposeE022Background(void* area){
    auto* self=static_cast<E022BackgroundTask*>(area);
    if(e022Display.background==self){if(!e022Display.stopping)e022Display.fault=true;e022Display.background=nullptr;}
    self->~E022BackgroundTask();s_workArea::operator delete(self);
}
void disposeE022Camera(void* area){
    auto* self=static_cast<sCameraTask*>(area);
    if(e022Display.camera==self){if(!e022Display.stopping)e022Display.fault=true;e022Display.camera=nullptr;}
    if(cameraTaskPtr==self)cameraTaskPtr=nullptr;
    self->~sCameraTask();s_workArea::operator delete(self);
}
}
bool lagiBeginE022DisplayTasks(s_workArea* parent,sTownOverlay* overlay){
    if(e022Display.owner||!parent||parent!=townDebugTask2||!overlay||overlay!=gCurrentTownOverlay||
       overlay->m_name!="TWN_E022.PRG"||!lagi::e021DispatchGate.ownsE022(gModuleManager,parent)||
       !e022DirectChild(gModuleManager,parent)||lagi::tasks::find_linked_work_area_task(cameraTaskPtr))return false;
    e022Display.owner=parent;e022Display.manager=gModuleManager;e022Display.overlay=overlay;return true;
}
s_workArea* lagiCreateE022Background(s_workArea* parent,sTownOverlay* overlay){
    if(!e022DisplayLive(parent,overlay)||e022Display.background)return nullptr;
    auto* task=createSubTaskWithArg<E022BackgroundTask>(parent,overlay);
    if(!task){e022Display.fault=true;return nullptr;}
    e022Display.background=task;lagi::tasks::register_work_area_disposer(task,&disposeE022Background);
    return task->initialized?task:nullptr;
}
s_workArea* lagiCreateE022Camera(s_workArea* parent,sTownOverlay* overlay){
    if(!e022DisplayLive(parent,overlay)||e022Display.camera||!e022Display.background||
       !e022DirectChild(parent,e022Display.background)||lagi::tasks::find_linked_work_area_task(cameraTaskPtr))return nullptr;
    auto* camera=static_cast<sCameraTask*>(startCameraTask(parent));
    if(!camera){e022Display.fault=true;return nullptr;}
    e022Display.camera=camera;lagi::tasks::register_work_area_disposer(camera,&disposeE022Camera);
    if(cameraTaskPtr!=camera||!e022DirectChild(parent,camera)){e022Display.fault=true;return nullptr;}
    return camera;
}
bool lagiE022DisplayFault(s_workArea* parent){
    if(!parent||parent!=e022Display.owner)return true;
    if(e022Display.fault)return true;
    if(e022Display.stopping)return false;
    return !e022DisplayLive(parent,e022Display.overlay)||
        (e022Display.background&&!e022DirectChild(parent,e022Display.background))||
        (e022Display.camera&&(cameraTaskPtr!=e022Display.camera||!e022DirectChild(parent,e022Display.camera)));
}
bool lagiStopE022DisplayTasks(s_workArea* parent){
    if(!parent||parent!=e022Display.owner||!lagi::tasks::find_linked_work_area_task(parent))return false;
    if(lagiE022DisplayFault(parent))e022Display.fault=true;
    for(const void* area:{static_cast<const void*>(e022Display.background),static_cast<const void*>(e022Display.camera)}){
        if(area&&lagi::tasks::find_linked_work_area_task(area)&&!e022DirectChild(parent,area,true)){e022Display.fault=true;return false;}
    }
    e022Display.stopping=true;
    for(const void* area:{static_cast<const void*>(e022Display.background),static_cast<const void*>(e022Display.camera)}){
        if(!area)continue;
        auto* task=lagi::tasks::find_linked_work_area_task(area);
        if(task&&!task->isFinished())task->markFinished();
    }
    return true;
}
bool lagiE022DisplayTasksRetired(s_workArea* parent,bool& fault){
    if(!parent||parent!=e022Display.owner||!e022Display.stopping||e022Display.background||e022Display.camera)return false;
    // Return the sticky failure with the receipt before resetting storage.
    fault=e022Display.fault;e022Display={};return true;
}

bool lagiE022DisplayAcquired(s_workArea* owner){return owner&&e022Display.owner==owner;}
