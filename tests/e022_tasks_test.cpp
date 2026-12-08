#include "lagi/e022_background.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include <cassert>
#include <iostream>
#include <string>
#include <unordered_map>
using s16=std::int16_t;
struct s_task{bool finished{};s_task* m4_pSubTask{};s_task* m0_pNextTask{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task* task{};s_task* getTask(){return task;}static void* operator new(std::size_t n){return ::operator new(n);}static void operator delete(void* p){::operator delete(p);}};
template<class T,class A>struct s_workAreaTemplateWithArg:s_workArea{struct TypedTaskDefinition{void(*init)(T*,A);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};};
static std::unordered_map<const void*,s_task*> linked;
static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks{
s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* p,WorkAreaDisposer d){assert(disposers.emplace(p,d).second);}
}
static void attach(s_workArea* p,s_workArea* parent=nullptr){p->task=new s_task;linked.emplace(p,p->task);if(parent){p->task->m0_pNextTask=parent->task->m4_pSubTask;parent->task->m4_pSubTask=p->task;}}
static void unlink(s_workArea* p,s_workArea* parent){auto** at=&parent->task->m4_pSubTask;while(*at&&*at!=p->task)at=&(*at)->m0_pNextTask;assert(*at);*at=p->task->m0_pNextTask;delete p->task;linked.erase(p);}
static void dispose(s_workArea* p,s_workArea* parent){assert(p->task->finished);unlink(p,parent);auto d=disposers.at(p);disposers.erase(p);d(p);}
template<class T,class A>T* createSubTaskWithArg(s_workArea* p,A arg){auto* t=new T;attach(t,p);T::getTypedTaskDefinition()->init(t,arg);return t;}
struct sTownOverlay{std::string m_name="TWN_E022.PRG";};
static sTownOverlay overlay,foreign;
static sTownOverlay* gCurrentTownOverlay=&overlay;
struct sCameraTask:s_workArea{};
static sCameraTask* cameraTaskPtr{};
static s_workArea manager,owner,other;
static s_workArea* gModuleManager=&manager;static s_workArea* townDebugTask2=&owner;
static unsigned cameraCreates{},inits{},draws{};static bool initOK=true,drawOK=true;
static s_workArea* startCameraTask(s_workArea* p){auto* t=new sCameraTask;attach(t,p);cameraTaskPtr=t;++cameraCreates;return t;}
struct FP{std::int32_t value{};std::int32_t asS32()const{return value;}};
struct {std::array<FP,3> m0_position;std::array<s16,3> mC_rotation;} cameraProperties2;
static void getVdp1ClippingCoordinates(std::array<s16,4>& c){c={-176,-112,176,112};}
static void getVdp1ProjectionParams(s16* a,s16* b){*a=250;*b=251;}
static bool lagiInitializeE022Background(sTownOverlay& o){assert(&o==&overlay);++inits;return initOK;}
static void lagiUpdateE022Background(lagi::E022BackgroundFrame& f){f.ground=0;}
static bool lagiDrawE022Background(const lagi::E022BackgroundFrame& f){++draws;assert(f.ground==0);for(unsigned i=0;i<3;++i){assert(f.position[i]==cameraProperties2.m0_position[i].value);assert(f.rotation[i]==std::int32_t(cameraProperties2.mC_rotation[i])*65536);}assert((f.clipping==std::array<s16,4>{-176,-112,176,112}));assert((f.projection==std::array<s16,2>{250,251}));return drawOK;}
#include "../src/integration/lagi_e022_tasks.inc"
int main(){
    attach(&manager);attach(&owner,&manager);attach(&other,&manager);bool fault=false;
    assert(!lagiBeginE022DisplayTasks(&owner,&overlay));
    auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    assert(!lagiBeginE022DisplayTasks(&other,&overlay));assert(!lagiBeginE022DisplayTasks(&owner,&foreign));
    assert(lagiBeginE022DisplayTasks(&owner,&overlay));assert(!lagiBeginE022DisplayTasks(&owner,&overlay));
    assert(!lagiCreateE022Camera(&owner,&overlay));
    initOK=false;assert(!lagiCreateE022Background(&owner,&overlay));assert(lagiE022DisplayFault(&owner)&&inits==1);
    assert(lagiStopE022DisplayTasks(&owner));assert(!lagiE022DisplayTasksRetired(&owner,fault));dispose(e022Display.background,&owner);assert(lagiE022DisplayFault(&owner));assert(lagiE022DisplayTasksRetired(&owner,fault)&&fault);
    initOK=true;assert(lagiBeginE022DisplayTasks(&owner,&overlay));auto* t=static_cast<E022BackgroundTask*>(lagiCreateE022Background(&owner,&overlay));assert(t&&inits==2);assert(!lagiCreateE022Background(&owner,&overlay));
    auto* cam=lagiCreateE022Camera(&owner,&overlay);assert(cam&&cameraCreates==1&&cam==cameraTaskPtr);assert(!lagiCreateE022Camera(&owner,&overlay));
    for(int i=0;i<100;++i){for(int j=0;j<3;++j){cameraProperties2.m0_position[j].value=i*65536-j;cameraProperties2.mC_rotation[j]=s16(-32768+i+j);}t->frame.ground=55;E022BackgroundTask::Update(t);E022BackgroundTask::Draw(t);}
    assert(draws==100&&!lagiE022DisplayFault(&owner));
    drawOK=false;E022BackgroundTask::Draw(t);assert(t->task->finished&&lagiE022DisplayFault(&owner));
    E022BackgroundTask::Draw(t);assert(draws==101);
    assert(!lagiStopE022DisplayTasks(&other));assert(lagiStopE022DisplayTasks(&owner));dispose(cam,&owner);assert(!cameraTaskPtr);assert(!lagiE022DisplayTasksRetired(&owner,fault));dispose(t,&owner);assert(lagiE022DisplayFault(&owner));assert(lagiE022DisplayTasksRetired(&owner,fault)&&fault);
    drawOK=true;assert(lagiBeginE022DisplayTasks(&owner,&overlay));t=static_cast<E022BackgroundTask*>(lagiCreateE022Background(&owner,&overlay));cam=lagiCreateE022Camera(&owner,&overlay);assert(t&&cam);cam->task->markFinished();dispose(cam,&owner);assert(lagiE022DisplayFault(&owner));E022BackgroundTask::Draw(t);assert(draws==101&&t->task->finished);assert(lagiStopE022DisplayTasks(&owner));dispose(t,&owner);assert(lagiE022DisplayTasksRetired(&owner,fault)&&fault);
    assert(lagiBeginE022DisplayTasks(&owner,&overlay));t=static_cast<E022BackgroundTask*>(lagiCreateE022Background(&owner,&overlay));cam=lagiCreateE022Camera(&owner,&overlay);assert(t&&cam);assert(lagiStopE022DisplayTasks(&owner));assert(!lagiE022DisplayFault(&owner));dispose(t,&owner);dispose(cam,&owner);assert(!lagiE022DisplayFault(&owner));assert(lagiE022DisplayTasksRetired(&owner,fault)&&!fault);
    unlink(&other,&manager);unlink(&owner,&manager);delete manager.task;linked.erase(&manager);assert(linked.empty()&&disposers.empty());std::cout<<"E022 native display task lifecycle: PASS\n";
}
