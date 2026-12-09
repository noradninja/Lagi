#include "lagi/native_e022_teardown.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include <cassert>
#include <iostream>
#include <unordered_map>
struct s_task{bool finished{};s_task* m4_pSubTask{},*m0_pNextTask{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task task;static void* operator new(std::size_t n){return ::operator new(n);}static void operator delete(void* p){::operator delete(p);}};
struct townDebugTask2Function:s_workArea{void(*m_UpdateMethod)(townDebugTask2Function*){},(*m_DrawMethod)(townDebugTask2Function*){},(*m_DeleteMethod)(townDebugTask2Function*){};};
struct s_moduleManager:s_workArea{s_workArea* m8{};};struct sTownOverlay{};
static s_moduleManager manager,other;static auto* gModuleManager=&manager;static townDebugTask2Function* townDebugTask2{};
static sTownOverlay overlay,previous;static auto* gCurrentTownOverlay=&previous;
static struct{unsigned m4_gameStatus=0xd,m8_nextGameStatus{};}gGameStatus;
static struct{int mF0{};}npcData0;static bool pauseEngine[1]{};
static std::unordered_map<const void*,s_task*> linked;static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}void register_work_area_disposer(void* p,WorkAreaDisposer d){assert(disposers.emplace(p,d).second);}}
namespace lagi::platform::logging{void writef(const char*,...){} }
static void attach(s_workArea* a,s_workArea* p=nullptr){linked[a]=&a->task;a->task={};if(p){a->task.m0_pNextTask=p->task.m4_pSubTask;p->task.m4_pSubTask=&a->task;}}
static bool entryOK=true,accepted=false,childFault=false;static unsigned teardownCalls{};
static lagi::E022ExitResult teardownResult=lagi::E022ExitResult::Waiting;
bool lagiAssembleE022NativeEntry(townDebugTask2Function* p,unsigned arg,lagi::E022TownEntry& e){assert(p==townDebugTask2&&!arg);if(!entryOK)return false;e.owner=p;e.overlay=&overlay;e.previousOverlay=&previous;e.attempted=e.completed=lagi::e022EntryBit(lagi::E022EntryStage::Count)-1;gCurrentTownOverlay=&overlay;return true;}
bool lagiE022ScriptFailed(s_workArea*){return childFault;}bool lagiE022ScriptAccepted(s_workArea*){return accepted;}
#define NOFAULT(name) bool lagiE022##name##Fault(s_workArea*){return false;}
NOFAULT(StartupAudio) NOFAULT(Control) NOFAULT(Stream) NOFAULT(Dragon) NOFAULT(Display) NOFAULT(MainLogic)
#undef NOFAULT
lagi::E022ExitResult lagiServiceE022TownTeardown(townDebugTask2Function* p,const lagi::E022TownEntry&,lagi::E022TownExit& e,bool abort){assert(p==townDebugTask2);++teardownCalls;if(teardownResult==lagi::E022ExitResult::Succeeded){assert(!abort&&accepted);gCurrentTownOverlay=&previous;e.phase=lagi::E022ExitPhase::Done;}return teardownResult;}
void clearModuleManagerOverlayTask(townDebugTask2Function* p){assert(manager.m8==p);manager.m8=nullptr;}
#include "../src/integration/lagi_e022_owner.inc"
static auto* reset(){e022Owner={};lagi::e021DispatchGate={};linked.clear();attach(&manager);attach(&other);auto* p=new townDebugTask2Function;attach(p,&manager);townDebugTask2=p;manager.m8=nullptr;gGameStatus={};gCurrentTownOverlay=&previous;entryOK=true;accepted=childFault=false;teardownCalls=0;teardownResult=lagi::E022ExitResult::Waiting;pauseEngine[0]=false;return p;}
static void admit(){auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG"));}
static void dispose(townDebugTask2Function* p){manager.task.m4_pSubTask=nullptr;linked.erase(p);auto d=disposers.at(p);disposers.erase(p);d(p);}
int main(){using R=lagi::E022ExitResult;using P=lagi::E021DispatchPhase;
    auto* p=reset();assert(!lagiStartE022TownOwner(p,0));admit();assert(!lagiStartE022TownOwner(p,1));assert(lagiStartE022TownOwner(p,0)==p);manager.m8=p;assert(lagiHoldE022ModuleTransition(&manager,false)&&!lagiHoldE022ModuleTransition(&other,false));p->m_UpdateMethod(p);assert(!p->task.finished);accepted=true;teardownResult=R::Blocked;p->m_UpdateMethod(p);assert(!p->task.finished);teardownResult=R::Succeeded;pauseEngine[0]=true;p->m_DrawMethod(p);assert(p->task.finished&&!lagi::e021DispatchGate.retiredE022(&manager));p->m_DeleteMethod(p);assert(!manager.m8&&!townDebugTask2&&lagiHoldE022ModuleTransition(&manager,false));dispose(p);assert(lagi::e021DispatchGate.retiredE022(&manager)&&!lagiHoldE022ModuleTransition(&manager,false));
    p=reset();admit();assert(lagiStartE022TownOwner(p,0));manager.m8=p;assert(lagiHoldE022ModuleTransition(&manager,true));teardownResult=R::Failed;p->m_UpdateMethod(p);assert(e022Owner.held&&!p->task.finished&&lagi::e021DispatchGate.phase()==P::E022Failed);p->m_DeleteMethod(p);dispose(p);assert(lagiHoldE022ModuleTransition(&manager,false));
    p=reset();admit();entryOK=false;assert(lagiStartE022TownOwner(p,0)==p);manager.m8=p;assert(e022Owner.held&&lagi::e021DispatchGate.phase()==P::E022Failed);p->m_DeleteMethod(p);dispose(p);assert(lagiHoldE022ModuleTransition(&manager,false));
    p=reset();admit();assert(lagiStartE022TownOwner(p,0));manager.m8=p;accepted=true;teardownResult=R::Succeeded;p->m_UpdateMethod(p);assert(p->task.finished);assert(lagiHoldE022ModuleTransition(&manager,true));p->m_DeleteMethod(p);dispose(p);assert(!lagi::e021DispatchGate.retiredE022(&manager)&&lagiHoldE022ModuleTransition(&manager,false));
    assert(disposers.empty());std::cout<<"E022 owner authorization and actual unlink lifecycle: PASS\n";
}
