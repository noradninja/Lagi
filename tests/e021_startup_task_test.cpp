#include "lagi/native_e021_audio.h"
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
template<class T>T* createSubTask(s_workArea*){return new T;}
static unsigned prepareCalls{},startCalls{},logs{};static bool acceptPrepare=true,acceptStart=true;static int active=-1;
static lagi::E021AudioReadiness readiness=lagi::E021AudioReadiness::Waiting;
bool lagiQueueE021PrepareAudio(){++prepareCalls;return acceptPrepare;}
lagi::E021AudioReadiness lagiE021AudioReadiness(){return readiness;}
bool lagiQueueE021StartSound(){++startCalls;return acceptStart;}
int findSound(int id){assert(id==100);return active;}
namespace lagi::platform::logging{void writef(const char*){++logs;}}
#include "../src/integration/lagi_e021_startup_audio.inc"
static void retire(){auto* t=e021StartupAudio;assert(t&&t->task.finished);auto d=disposers.at(t);disposers.erase(t);d(t);assert(!e021StartupAudio);}
int main(){
    s_workArea parent;assert(!lagiPrepareE021StartupAudio(nullptr,&overlay)&&!lagiPrepareE021StartupAudio(&parent,&foreign)&&!prepareCalls);
    acceptPrepare=false;assert(!lagiPrepareE021StartupAudio(&parent,&overlay)&&prepareCalls==1);retire();
    acceptPrepare=true;assert(lagiPrepareE021StartupAudio(&parent,&overlay)&&prepareCalls==2);assert(!lagiPrepareE021StartupAudio(&parent,&overlay)&&prepareCalls==2);
    auto update=[](){E021StartupAudioTask::Update(e021StartupAudio);};
    for(unsigned i=0;i<100;++i){update();}assert(!startCalls&&!e021StartupAudio->task.finished);
    readiness=lagi::E021AudioReadiness::Ready;acceptStart=false;for(unsigned i=0;i<10;++i){update();}assert(startCalls==10&&!e021StartupAudio->task.finished);
    acceptStart=true;update();assert(startCalls==11&&e021StartupAudio->task.finished);retire();
    active=4;assert(lagiPrepareE021StartupAudio(&parent,&overlay));update();assert(startCalls==11&&e021StartupAudio->task.finished);retire();
    active=-1;readiness=lagi::E021AudioReadiness::Failed;assert(lagiPrepareE021StartupAudio(&parent,&overlay));update();assert(logs==1&&e021StartupAudio->task.finished);retire();
    readiness=lagi::E021AudioReadiness::Waiting;assert(lagiPrepareE021StartupAudio(&parent,&overlay));gCurrentTownOverlay=&foreign;update();retire();gCurrentTownOverlay=&overlay;
    assert(lagiPrepareE021StartupAudio(&parent,&overlay));parent.task.markFinished();update();retire();assert(disposers.empty()&&startCalls==11&&logs==1);
}
