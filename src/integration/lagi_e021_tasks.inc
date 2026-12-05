#include "lagi/native_e021_tasks.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e021_rotation_frame.h"

namespace {
bool e021Linked(const void* area){
    auto* task=lagi::tasks::find_linked_work_area_task(area);
    return task&&!task->isFinished();
}
bool e021SceneLive(s_workArea* parent,sTownOverlay* overlay){
    return e021Linked(parent)&&overlay&&overlay==gCurrentTownOverlay&&overlay->m_name=="TWN_E021.PRG";
}
struct E021BackgroundTask;
E021BackgroundTask* e021Background{};
struct E021BackgroundTask final:s_workAreaTemplateWithArg<E021BackgroundTask,sTownOverlay*> {
    s_workArea* owner{};
    sTownOverlay* overlay{};
    lagi::E021RotationFrame frame{};
    bool initialized{},reportedDrop{};
    static void Init(E021BackgroundTask* self,sTownOverlay* scene){
        self->overlay=scene;
        self->initialized=lagiInitializeE021Background(*scene,self->frame.scale);
        if(!self->initialized){
            lagi::platform::logging::writef("[E021] background initialization rejected\n");
            self->getTask()->markFinished();
        }
    }
    static bool live(E021BackgroundTask* self){
        if(self->initialized&&e021SceneLive(self->owner,self->overlay))return true;
        self->getTask()->markFinished();return false;
    }
    static void Update(E021BackgroundTask* self){if(live(self))self->frame.groundOffset=0;}
    static void Draw(E021BackgroundTask* self){
        if(!live(self))return;
        auto& f=self->frame;
        for(unsigned i=0;i<3;++i){
            f.position[i]=cameraProperties2.m0_position[i].asS32();
            f.rotation[i]=static_cast<s16>(cameraProperties2.mC_rotation[i]);
        }
        getVdp1ClippingCoordinates(f.clipping);
        getVdp1ProjectionParams(&f.projection[0],&f.projection[1]);
        // Queue saturation is not scene completion. Retain the task and try
        // again on its next authored draw; report at most once per owner.
        if(!lagiDrawE021Background(f,&lagiSubmitE021HorizonStrip)&&!self->reportedDrop){
            self->reportedDrop=true;
            lagi::platform::logging::writef("[E021] background draw preflight or horizon packet rejected\n");
        }
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){
        static TypedTaskDefinition def={&Init,&Update,&Draw,nullptr};return &def;
    }
};
void disposeE021Background(void* area){
    auto* self=static_cast<E021BackgroundTask*>(area);
    if(e021Background==self)e021Background=nullptr;
    delete self;
}
void disposeE021Camera(void* area){
    auto* self=static_cast<sCameraTask*>(area);
    if(cameraTaskPtr==self)cameraTaskPtr=nullptr;
    self->~sCameraTask();s_workArea::operator delete(self);
}
}
s_workArea* lagiCreateE021Background(s_workArea* parent,sTownOverlay* overlay){
    if(!e021SceneLive(parent,overlay)||e021Background)return nullptr;
    auto* task=createSubTaskWithArg<E021BackgroundTask>(parent,overlay);
    task->owner=parent;e021Background=task;
    lagi::tasks::register_work_area_disposer(task,&disposeE021Background);
    return task->initialized?task:nullptr;
}
s_workArea* lagiCreateE021Camera(s_workArea* parent,sTownOverlay* overlay){
    if(!e021SceneLive(parent,overlay)||!e021Background||e021Background->owner!=parent||
       !e021Linked(e021Background)||!e021Background->initialized||
       lagi::tasks::find_linked_work_area_task(cameraTaskPtr))return nullptr;
    auto* camera=static_cast<sCameraTask*>(startCameraTask(parent));
    if(!camera)return nullptr;
    lagi::tasks::register_work_area_disposer(camera,&disposeE021Camera);
    return camera;
}
