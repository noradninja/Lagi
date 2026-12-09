#include "lagi/native_e022_startup_audio.h"
#include "lagi/native_e022_audio.h"
#include "lagi/native_e021_audio.h"
#include "lagi/e022_audio_admission.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include "lagi/disc_image.h"
#include <vector>
namespace {
using E022AudioPhase=lagi::E021AudioPhase;
struct E022StartupSound;
struct E022AudioOwner {
    s_workArea* owner{};
    sTownOverlay* overlay{};
    E022StartupSound* task{};
    std::uint32_t generation{};
    bool started{},fault{},stopping{};
} e022AudioOwner;
std::uint32_t e022AudioSerial{};
bool e022AudioChild(const void* parent,const void* area){
    auto* p=lagi::tasks::find_linked_work_area_task(parent);auto* t=lagi::tasks::find_linked_work_area_task(area);
    if(!p||p->isFinished()||!t||t->isFinished())return false;
    for(auto* c=p->m4_pSubTask;c;c=c->m0_pNextTask)if(c==t)return true;
    return false;
}
bool e022AudioLive(s_workArea* owner,sTownOverlay* overlay){
    return owner&&owner==townDebugTask2&&overlay&&overlay==gCurrentTownOverlay&&overlay->m_name=="TWN_E022.PRG"&&
        lagi::e021DispatchGate.ownsE022(gModuleManager,owner)&&e022AudioChild(gModuleManager,owner);
}
struct E022StartupSound final:s_workAreaTemplate<E022StartupSound>{
    static void Update(E022StartupSound* self){
        auto& s=e022AudioOwner;
        if(s.task!=self||s.stopping||!e022AudioLive(s.owner,s.overlay)||!e022AudioChild(s.owner,self)||!lagiE021AudioWorkerAvailable()){
            if(!s.stopping)s.fault=true;
            self->getTask()->markFinished();return;
        }
        switch(lagiE022AudioPhase(s.generation)){
        case E022AudioPhase::Preparing:case E022AudioPhase::Starting:return;
        case E022AudioPhase::Ready:lagiQueueE022StartAudio(s.generation);return; // retry queue-full without duplicate start
        case E022AudioPhase::Started:s.started=true;break;
        default:s.fault=true;break;
        }
        self->getTask()->markFinished();
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){static TypedTaskDefinition def={nullptr,&Update,nullptr,nullptr};return &def;}
};
void disposeE022StartupSound(void* area){
    auto* self=static_cast<E022StartupSound*>(area);auto& s=e022AudioOwner;
    if(s.task==self){if((!s.started&&!s.stopping)||lagi::tasks::find_linked_work_area_task(self))s.fault=true;s.task=nullptr;}
    self->~E022StartupSound();s_workArea::operator delete(self);
}
}
bool lagiPrepareE022StartupAudio(s_workArea* owner,sTownOverlay* overlay){
    auto& s=e022AudioOwner;
    if(s.owner||!e022AudioLive(owner,overlay)||!lagiE021AudioWorkerAvailable()||e022AudioSerial==lagi::E021AudioFence::maxGeneration||
       !lagi::disc::mounted()||lagi::disc::selected_disc()!=1)return false;
    std::vector<std::uint8_t> common;
    if(!lagi::disc::read_file("COMMON.DAT",common)||!lagi::preflightE022Audio(common.data(),common.size(),[](const char* name){std::uint32_t n=0;return lagi::disc::file_size(name,n)?n:0u;}))return false;
    s.owner=owner;s.overlay=overlay;s.generation=++e022AudioSerial;
    s.task=createSubTask<E022StartupSound>(owner);
    if(!s.task){s.fault=true;return false;}
    lagi::tasks::register_work_area_disposer(s.task,&disposeE022StartupSound);
    if(!e022AudioChild(owner,s.task)||!lagiQueueE022PrepareAudio(s.generation)){s.fault=true;s.task->getTask()->markFinished();return false;}
    return true;
}
bool lagiE022StartupAudioReady(s_workArea* owner){const auto& s=e022AudioOwner;return owner&&owner==s.owner&&s.started&&!s.fault&&!s.stopping&&!s.task;}
bool lagiE022StartupAudioFault(s_workArea* owner){const auto& s=e022AudioOwner;return !owner||owner!=s.owner||s.fault||!lagiE021AudioWorkerAvailable();}
bool lagiRetireE022StartupAudio(s_workArea* owner,bool completed,bool& fault){
    auto& s=e022AudioOwner;
    if(!owner||owner!=s.owner)return false;
    if(!s.stopping){if(!completed||!s.started)s.fault=true;s.stopping=true;}
    if(s.task){auto* t=lagi::tasks::find_linked_work_area_task(s.task);if(t&&!t->isFinished())t->markFinished();return false;}
    const auto phase=lagiE022AudioPhase(s.generation);
    if(phase==E022AudioPhase::Idle){fault=true;s={};return true;} // prepare was never admitted
    if(phase==E022AudioPhase::Retired){fault=s.fault;s={};return true;}
    if(!lagiE021AudioWorkerAvailable()){s.fault=true;return false;}
    if(phase==E022AudioPhase::Failed)s.fault=true;
    if(phase==E022AudioPhase::Ready||phase==E022AudioPhase::Started||phase==E022AudioPhase::Failed)
        lagiQueueE022RetireAudio(s.generation,!s.fault);
    return false;
}

bool lagiE022StartupAudioAcquired(s_workArea* owner){return owner&&e022AudioOwner.owner==owner;}

bool lagiFreezeE022StartupAudio(s_workArea* owner,bool completed){
    auto& s=e022AudioOwner;
    if(!owner||owner!=s.owner)return false;
    if(!completed||!s.started)s.fault=true;
    if(s.task&&!e022AudioChild(owner,s.task)){
        auto* t=lagi::tasks::find_linked_work_area_task(s.task);
        if(!t||!t->isFinished())return false;
    }
    s.stopping=true;
    if(s.task)s.task->getTask()->markFinished();
    return true;
}
