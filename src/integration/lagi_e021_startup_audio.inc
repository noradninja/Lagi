#include "lagi/native_e021_audio.h"
#include "lagi/e021_native_playback.h"
namespace {
struct E021StartupAudioTask;
E021StartupAudioTask* e021StartupAudio{};
struct E021StartupAudioTask final:s_workAreaTemplate<E021StartupAudioTask>{
    s_workArea* owner{};sTownOverlay* overlay{};
    lagi::E021SceneToken token{};
    static void Update(E021StartupAudioTask* self){
        if(!e021SceneLive(self->owner,self->overlay)){
            lagi::e021NativePlayback.cancel(self->token);self->getTask()->markFinished();return;
        }
        const auto step=lagi::e021StartupStep(lagiE021AudioPhase(self->token.generation),lagiE021AudioWorkerAvailable(),[&]{return lagiQueueE021StartSound(self->token.generation);});
        if(step==lagi::E021StartupStep::Fault){
            lagi::e021NativePlayback.fail(self->token);
            lagi::platform::logging::writef("[E021] startup sequence unavailable\n");
        }
        if(step!=lagi::E021StartupStep::Wait)self->getTask()->markFinished();
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){static TypedTaskDefinition def={nullptr,&Update,nullptr,nullptr};return &def;}
};
}
bool lagiPrepareE021StartupAudio(s_workArea* parent,sTownOverlay* overlay){
    if(!e021SceneLive(parent,overlay)||e021StartupAudio)return false;
    const auto token=lagi::e021NativePlayback.tokenForOwner(parent);
    if(!token.owner)return false;
    auto* task=createSubTask<E021StartupAudioTask>(parent);
    if(!task){lagi::e021NativePlayback.fail(token);return false;}
    task->owner=parent;task->overlay=overlay;task->token=token;e021StartupAudio=task;
    lagi::tasks::register_work_area_disposer(task,[](void* area){auto* t=static_cast<E021StartupAudioTask*>(area);if(e021StartupAudio==t)e021StartupAudio=nullptr;delete t;});
    if(!lagiQueueE021PrepareAudio(token.generation)){
        lagi::e021NativePlayback.fail(token);task->getTask()->markFinished();return false;
    }
    return true;
}
