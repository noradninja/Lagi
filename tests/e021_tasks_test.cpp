#include "lagi/e021_rotation_frame.h"
#include "lagi/native_task_disposal.h"
#include <cassert>
#include <string>
#include <unordered_map>
#include <vector>
using s16=std::int16_t;
struct s_task{bool finished{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task* task{};s_task* getTask(){return task;}static void operator delete(void* p){::operator delete(p);}};
template<class T,class A>struct s_workAreaTemplateWithArg:s_workArea{
    struct TypedTaskDefinition{void(*init)(T*,A);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};
};
static std::unordered_map<const void*,s_task*> linked;
static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks{
s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* p,WorkAreaDisposer d){assert(disposers.emplace(p,d).second);}
}
static void attach(s_workArea* p){p->task=new s_task;linked.emplace(p,p->task);}
static void dispose(s_workArea* p){assert(p->task->finished);delete p->task;linked.erase(p);auto d=disposers.at(p);disposers.erase(p);d(p);}
template<class T,class A>T* createSubTaskWithArg(s_workArea*,A arg){auto* t=new T;attach(t);T::getTypedTaskDefinition()->init(t,arg);return t;}
struct sTownOverlay{std::string m_name="TWN_E021.PRG";};
static sTownOverlay overlay,foreign;
static sTownOverlay* gCurrentTownOverlay=&overlay;
struct sCameraTask:s_workArea{};
static sCameraTask* cameraTaskPtr{};
static unsigned cameraCreates{},inits{},draws{},logs{},strips{};
static bool initOK=true,drawOK=true;
static s_workArea* startCameraTask(s_workArea*){auto* t=new sCameraTask;attach(t);cameraTaskPtr=t;++cameraCreates;return t;}
namespace lagi::platform::logging{void writef(const char*,...){++logs;}}
struct FP{std::int32_t value{};std::int32_t asS32()const{return value;}};
struct {std::array<FP,3> m0_position;std::array<s16,3> mC_rotation;} cameraProperties2;
static void getVdp1ClippingCoordinates(std::array<s16,4>& c){c={-176,-112,176,112};}
static void getVdp1ProjectionParams(s16* a,s16* b){*a=250;*b=251;}
static bool lagiInitializeE021Background(sTownOverlay& o,std::int32_t& scale){assert(&o==&overlay);++inits;if(initOK)scale=0x8e14;return initOK;}
static bool lagiSubmitE021HorizonStrip(const lagi::E021HorizonStrip&){++strips;return drawOK;}
static bool lagiDrawE021Background(const lagi::E021RotationFrame& f,bool(*submit)(const lagi::E021HorizonStrip&)){
    ++draws;assert(f.scale==0x8e14&&!f.groundOffset);for(unsigned i=0;i<3;++i){assert(f.position[i]==cameraProperties2.m0_position[i].value);assert(f.rotation[i]==cameraProperties2.mC_rotation[i]);}
    assert((f.clipping==std::array<s16,4>{-176,-112,176,112}));assert((f.projection==std::array<s16,2>{250,251}));return submit(lagi::e021HorizonStrip(3));
}
#include "../src/integration/lagi_e021_tasks.inc"
int main(){
    s_workArea parent;attach(&parent);
    assert(!lagiCreateE021Background(nullptr,&overlay));assert(!lagiCreateE021Background(&parent,&foreign));assert(!lagiCreateE021Camera(&parent,&overlay));
    initOK=false;assert(!lagiCreateE021Background(&parent,&overlay)&&inits==1&&logs==1);
    assert(e021Background&&e021Background->getTask()->finished);assert(!lagiCreateE021Background(&parent,&overlay));assert(!lagiCreateE021Camera(&parent,&overlay));dispose(e021Background);assert(!e021Background);
    initOK=true;auto* t=static_cast<E021BackgroundTask*>(lagiCreateE021Background(&parent,&overlay));assert(t&&inits==2);assert(!lagiCreateE021Background(&parent,&overlay));
    auto* cam=lagiCreateE021Camera(&parent,&overlay);assert(cam&&cameraCreates==1&&cam==cameraTaskPtr);assert(!lagiCreateE021Camera(&parent,&overlay));
    for(int i=0;i<100;++i){for(int j=0;j<3;++j){cameraProperties2.m0_position[j].value=i*65536-j;cameraProperties2.mC_rotation[j]=s16(i*5+j);}t->frame.groundOffset=55;E021BackgroundTask::Update(t);E021BackgroundTask::Draw(t);}
    assert(draws==100&&strips==100&&logs==1);
    drawOK=false;for(unsigned i=0;i<100;++i){E021BackgroundTask::Update(t);E021BackgroundTask::Draw(t);}assert(draws==200&&strips==200&&logs==2&&!t->getTask()->finished);
    gCurrentTownOverlay=&foreign;E021BackgroundTask::Update(t);E021BackgroundTask::Draw(t);assert(t->getTask()->finished&&draws==200);dispose(t);assert(!e021Background);
    cam->getTask()->markFinished();dispose(cam);assert(!cameraTaskPtr);
    gCurrentTownOverlay=&overlay;t=static_cast<E021BackgroundTask*>(lagiCreateE021Background(&parent,&overlay));assert(t);parent.getTask()->markFinished();E021BackgroundTask::Draw(t);assert(t->getTask()->finished&&draws==200);dispose(t);
    delete parent.task;linked.erase(&parent);assert(linked.empty()&&disposers.empty());
}
