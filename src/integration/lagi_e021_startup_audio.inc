#include "lagi/native_e021_audio.h"
#include "audio/soundDriver.h"
namespace {
struct E021StartupAudioTask;
E021StartupAudioTask* e021StartupAudio{};
struct E021StartupAudioTask final:s_workAreaTemplate<E021StartupAudioTask>{
    s_workArea* owner{};sTownOverlay* overlay{};
    static void Update(E021StartupAudioTask* self){
        if(!e021SceneLive(self->owner,self->overlay)){self->getTask()->markFinished();return;}
        const auto step=lagi::e021StartupStep(lagiE021AudioReadiness(),[](int id){return findSound(id);},[]{return lagiQueueE021StartSound();});
        if(step==lagi::E021StartupStep::Fault)lagi::platform::logging::writef("[E021] startup sequence unavailable\n");
        if(step!=lagi::E021StartupStep::Wait)self->getTask()->markFinished();
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){static TypedTaskDefinition def={nullptr,&Update,nullptr,nullptr};return &def;}
};
}
bool lagiPrepareE021StartupAudio(s_workArea* parent,sTownOverlay* overlay){
    if(!e021SceneLive(parent,overlay)||e021StartupAudio)return false;
    auto* task=createSubTask<E021StartupAudioTask>(parent);
    task->owner=parent;task->overlay=overlay;e021StartupAudio=task;
    lagi::tasks::register_work_area_disposer(task,[](void* area){auto* t=static_cast<E021StartupAudioTask*>(area);if(e021StartupAudio==t)e021StartupAudio=nullptr;delete t;});
    if(!lagiQueueE021PrepareAudio()){task->getTask()->markFinished();return false;}
    return true;
}
