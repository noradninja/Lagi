#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include <cassert>
#include <iostream>
#include <string>
#include <unordered_map>
struct s_task{bool finished{};s_task* m4_pSubTask{},*m0_pNextTask{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task task;static void* operator new(std::size_t n){return ::operator new(n);}static void operator delete(void* p){::operator delete(p);}};
struct sMainLogic:s_workArea{
    static void Update(sMainLogic*){}static void Draw(sMainLogic*){}
    void(*m_UpdateMethod)(sMainLogic*)=&Update;void(*m_DrawMethod)(sMainLogic*)=&Draw;
    void* m14_EdgeTask{};unsigned m4_flags{};
};
struct sTownOverlay{std::string m_name="TWN_E022.PRG";unsigned m_base=0x6054000,m_dataSize=49208;const void* m_data=this;};
static sTownOverlay overlay,other{"TWN_E021.PRG"};static auto* gCurrentTownOverlay=&overlay;
static s_workArea manager,owner,foreign,stream;static auto* gModuleManager=&manager;static auto* townDebugTask2=&owner;
static sMainLogic* twnMainLogicTask{};static sMainLogic unrelated;
static struct{unsigned mFC=15;}npcData0;static bool enableDebugTask{},allowCreate=true,allowControls=true;
static std::unordered_map<const void*,s_task*> linked;static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks{
s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* p,WorkAreaDisposer d){assert(disposers.emplace(p,d).second);}
}
static void attach(s_workArea* a,s_workArea* p=nullptr){linked[a]=&a->task;a->task={};if(p){a->task.m0_pNextTask=p->task.m4_pSubTask;p->task.m4_pSubTask=&a->task;}}
static void unlink(s_workArea* a,s_workArea* p){auto** next=&p->task.m4_pSubTask;while(*next&&*next!=&a->task)next=&(*next)->m0_pNextTask;assert(*next);*next=a->task.m0_pNextTask;linked.erase(a);}
static s_workArea* startMainLogic(s_workArea* p){if(!allowCreate)return nullptr;auto* t=new sMainLogic;attach(t,p);return twnMainLogicTask=t;}
bool lagiBeginE022Controls(s_workArea* p,sTownOverlay* o){assert(p==&owner&&o==&overlay);return allowControls;}
#include "../src/integration/lagi_e022_main_logic.inc"
static void dispose(){auto* t=twnMainLogicTask;assert(t&&t->task.finished&&!t->task.m4_pSubTask);unlink(t,&owner);auto d=disposers.at(t);disposers.erase(t);d(t);}
int main(){
    attach(&manager);attach(&owner,&manager);attach(&foreign,&manager);assert(!lagiCreateE022MainLogic(&owner));
    gCurrentTownOverlay=&other;assert(lagiE022MainLogicAllows(&unrelated));gCurrentTownOverlay=&overlay;
    auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    assert(!lagiCreateE022MainLogic(&foreign));npcData0.mFC=0;assert(!lagiCreateE022MainLogic(&owner));npcData0.mFC=15;
    enableDebugTask=true;assert(!lagiCreateE022MainLogic(&owner));enableDebugTask=false;
    bool fault=true;
    auto start=[&]{assert(lagiCreateE022MainLogic(&owner));assert(lagiE022MainLogicAllows(twnMainLogicTask));assert(!lagiE022MainLogicFault(&owner));};
    auto stop=[&](bool expected){assert(lagiStopE022MainLogic(&owner));assert(!lagiE022MainLogicRetired(&owner,fault));dispose();assert(!twnMainLogicTask);assert(lagiE022MainLogicRetired(&owner,fault)&&fault==expected);};
    start();assert(!lagiCreateE022MainLogic(&owner));attach(&stream,twnMainLogicTask);assert(!lagiStopE022MainLogic(&owner)&&!twnMainLogicTask->task.finished);unlink(&stream,twnMainLogicTask);stop(false);
    start();npcData0.mFC=16;assert(!lagiE022MainLogicAllows(twnMainLogicTask)&&lagiE022MainLogicFault(&owner));npcData0.mFC=15;stop(true);
    start();twnMainLogicTask->m14_EdgeTask=&foreign;assert(!lagiE022MainLogicAllows(twnMainLogicTask));stop(true);
    start();twnMainLogicTask->m4_flags=0x10000000;assert(!lagiE022MainLogicAllows(twnMainLogicTask));stop(true);
    start();gCurrentTownOverlay=&other;assert(!lagiE022MainLogicAllows(twnMainLogicTask)&&lagiE022MainLogicAllows(&unrelated));gCurrentTownOverlay=&overlay;stop(true);
    allowControls=false;assert(!lagiCreateE022MainLogic(&owner)&&twnMainLogicTask&&lagiE022MainLogicFault(&owner));stop(true);allowControls=true;
    allowCreate=false;assert(!lagiCreateE022MainLogic(&owner)&&lagiE022MainLogicFault(&owner)&&lagiE022MainLogicRetired(&owner,fault)&&fault);
    assert(disposers.empty());std::cout<<"E022 main logic task ownership and cinematic guard: PASS\n";
}
