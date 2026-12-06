#include "lagi/native_e021_audio.h"
#include "lagi/e021_native_playback.h"
#include <cassert>
#include <string>
#include <unordered_map>
struct s_task{bool finished{};void markFinished(){finished=true;}};
struct s_workArea{s_task task;s_task* getTask(){return &task;}};
template<class T>struct s_workAreaTemplate:s_workArea{struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};};
struct sTownOverlay{std::string m_name="TWN_E021.PRG";};
static sTownOverlay overlay,foreign;static sTownOverlay* gCurrentTownOverlay=&overlay;
static std::unordered_map<void*,void(*)(void*)> disposers;
namespace lagi::tasks{void register_work_area_disposer(void* p,void(*d)(void*)){assert(disposers.emplace(p,d).second);}}
static bool e021SceneLive(s_workArea* p,sTownOverlay* o){return p&&!p->task.finished&&o&&o==gCurrentTownOverlay&&o->m_name=="TWN_E021.PRG";}
static bool allocate=true;
template<class T>T* createSubTask(s_workArea*){return allocate?new T:nullptr;}
static unsigned prepareCalls{},startCalls{},logs{};static bool acceptPrepare=true,acceptStart=true,worker=true;
static std::uint64_t generation{};
using P=lagi::E021AudioPhase;
static P phase=P::Preparing;
bool lagiQueueE021PrepareAudio(std::uint64_t g){assert(g==generation);++prepareCalls;return acceptPrepare;}
P lagiE021AudioPhase(std::uint64_t g){assert(g==generation);return phase;}
bool lagiE021AudioWorkerAvailable(){return worker;}
bool lagiQueueE021StartSound(std::uint64_t g){assert(g==generation);++startCalls;if(acceptStart)phase=P::Starting;return acceptStart;}
namespace lagi::platform::logging{void writef(const char*){++logs;}}
#include "../src/integration/lagi_e021_startup_audio.inc"
static void retire(){auto* t=e021StartupAudio;assert(t&&t->task.finished);auto d=disposers.at(t);disposers.erase(t);d(t);assert(!e021StartupAudio);}
int main(){
    using namespace lagi;
    s_workArea parent;assert(!lagiPrepareE021StartupAudio(nullptr,&overlay)&&!lagiPrepareE021StartupAudio(&parent,&foreign)&&!prepareCalls);
    assert(!lagiPrepareE021StartupAudio(&parent,&overlay));
    auto begin=[&]{auto t=e021NativePlayback.begin(&parent);assert(t.owner);generation=t.generation;return t;};
    auto t=begin();allocate=false;assert(!lagiPrepareE021StartupAudio(&parent,&overlay)&&e021NativePlayback.phase()==E021ScenePhase::failed);assert(e021NativePlayback.retire(t));allocate=true;
    t=begin();acceptPrepare=false;assert(!lagiPrepareE021StartupAudio(&parent,&overlay)&&prepareCalls==1);retire();assert(e021NativePlayback.phase()==E021ScenePhase::failed&&e021NativePlayback.retire(t));
    t=begin();acceptPrepare=true;assert(lagiPrepareE021StartupAudio(&parent,&overlay)&&prepareCalls==2);assert(!lagiPrepareE021StartupAudio(&parent,&overlay)&&prepareCalls==2);
    auto update=[](){E021StartupAudioTask::Update(e021StartupAudio);};
    for(unsigned i=0;i<100;++i){update();}assert(!startCalls&&!e021StartupAudio->task.finished);
    phase=P::Ready;acceptStart=false;for(unsigned i=0;i<10;++i){update();}assert(startCalls==10&&!e021StartupAudio->task.finished);
    acceptStart=true;update();assert(startCalls==11&&!e021StartupAudio->task.finished);for(unsigned i=0;i<100;++i)update();assert(startCalls==11&&!e021StartupAudio->task.finished);
    phase=P::Started;update();retire();assert(e021NativePlayback.cancel(t)&&e021NativePlayback.retire(t));
    t=begin();phase=P::Failed;assert(lagiPrepareE021StartupAudio(&parent,&overlay));update();assert(logs==1&&e021NativePlayback.phase()==E021ScenePhase::failed);retire();assert(e021NativePlayback.retire(t));
    t=begin();phase=P::Preparing;assert(lagiPrepareE021StartupAudio(&parent,&overlay));worker=false;update();retire();assert(logs==2&&e021NativePlayback.phase()==E021ScenePhase::failed&&e021NativePlayback.retire(t));worker=true;
    t=begin();assert(lagiPrepareE021StartupAudio(&parent,&overlay));gCurrentTownOverlay=&foreign;update();retire();assert(e021NativePlayback.phase()==E021ScenePhase::cancelled&&e021NativePlayback.retire(t));gCurrentTownOverlay=&overlay;
    t=begin();assert(lagiPrepareE021StartupAudio(&parent,&overlay));parent.task.markFinished();update();retire();assert(e021NativePlayback.phase()==E021ScenePhase::cancelled&&e021NativePlayback.retire(t));assert(disposers.empty()&&startCalls==11&&logs==2);
}
