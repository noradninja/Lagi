#include "lagi/native_e022_teardown.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/e022_script_lifecycle.h"
#include "lagi/native_task_disposal.h"
#include <cassert>
#include <iostream>
#include <unordered_map>
#include <vector>
struct s_task{bool finished{};s_task* m4_pSubTask{},*m0_pNextTask{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task task;};
struct townDebugTask2Function:s_workArea{};
struct Script:s_workArea{void(*m_UpdateMethod)(){};void(*m_DrawMethod)(){};};
struct sTownOverlay{};
struct s_dramAllocator{s_dramAllocator* m10_nextNode{};};struct s_vdp1Allocator{s_vdp1Allocator* m0_nextAllocator{};};
static townDebugTask2Function owner;static s_workArea manager,logic,display,stream,dragon,foreign;
static Script script;static sTownOverlay overlay,previous;
static auto* townDebugTask2=&owner;static auto* gModuleManager=&manager;static auto* gCurrentTownOverlay=&overlay;
static Script* currentResTask=&script;static s_workArea* twnMainLogicTask=&logic,*cameraTaskPtr=&display,*townVar0{},*gCutsceneTask=&stream;
static s_dramAllocator oldDram,newDram{&oldDram};static s_vdp1Allocator oldVdp,newVdp{&oldVdp};
static auto* dramAllocatorHead=&newDram;static auto* vdp1AllocatorHead=&newVdp;
static struct File{int m8_refcount{};void* mC_fileBundle{};} file;
static std::vector<File> dramAllocatorEnd{file};
static struct {void* m60_townSetup{},*m64_scriptList{},*m6C_LCSTargets{},*m160_pEdgePosition{},*m164_cinematicBars{},*m16C_displayStringTask{},*m170_multiChoiceTask{};std::vector<int> m70_npcPointerArray;int mF4{};} npcData0;
static struct{void* m38_EnvironmentSetup{};}gWorldGrid;
static unsigned freedDram{},freedVdp{},projection{},grid{};static void freeRamResources(townDebugTask2Function* p){assert(p==&owner);++freedDram;dramAllocatorHead=&oldDram;}
static void vdp1FreeLastAllocation(townDebugTask2Function* p){assert(p==&owner);++freedVdp;vdp1AllocatorHead=&oldVdp;}
static void initTownProjection(){++projection;}static void initTownGrid(){++grid;}
static std::unordered_map<const void*,s_task*> linked;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}}
static void attach(s_workArea* a,s_workArea* p=nullptr){linked[a]=&a->task;a->task={};if(p){a->task.m0_pNextTask=p->task.m4_pSubTask;p->task.m4_pSubTask=&a->task;}}
static void unlink(s_workArea* a,s_workArea* p){auto** next=&p->task.m4_pSubTask;while(*next&&*next!=&a->task)next=&(*next)->m0_pNextTask;assert(*next);*next=a->task.m0_pNextTask;linked.erase(a);}
static void noop(){}
static bool acquiredStream=true,acquiredDragon=true,acquiredDisplay=true,acquiredMain=true,acquiredControl=true,acquiredAudio=true;
static bool closeOK=true,streamDone=false,dragonDone=false,audioDone=false,streamFault=false;
static unsigned freezes{},quiesces{},audioCalls{};
#define ACQUIRED(name,flag) bool lagiE022##name##Acquired(s_workArea* p){return p==&owner&&flag;}
ACQUIRED(Stream,acquiredStream) ACQUIRED(Dragon,acquiredDragon) ACQUIRED(Display,acquiredDisplay) ACQUIRED(MainLogic,acquiredMain) ACQUIRED(Control,acquiredControl) ACQUIRED(StartupAudio,acquiredAudio)
#undef ACQUIRED
bool lagiE022ScriptAccepted(s_workArea* p){return lagi::e022ScriptLifecycle.accepted(p);}void lagiE022ScriptFault(){lagi::e022ScriptLifecycle.report(&owner);}bool lagiE022ScriptRetired(s_workArea* p,bool& f){return lagi::e022ScriptLifecycle.retire(p,f);}
bool lagiFreezeE022MainLogic(s_workArea* p){assert(p==&owner);++freezes;return true;}
bool lagiFreezeE022StartupAudio(s_workArea* p,bool){assert(p==&owner);++freezes;return true;}
bool lagiQuiesceE022Stream(s_workArea* p){assert(p==&owner&&!script.m_UpdateMethod&&!script.m_DrawMethod);++quiesces;if(!closeOK)return false;stream.task.markFinished();dragon.task.markFinished();return true;}
bool lagiE022StreamRetired(s_workArea* p,bool& f){assert(p==&owner);if(!streamDone)return false;assert(!linked.count(&stream));acquiredStream=false;f=streamFault;return true;}
bool lagiE022DragonRetired(s_workArea* p,bool& f){assert(p==&owner);if(!dragonDone)return false;assert(!linked.count(&dragon));acquiredDragon=false;f=false;return true;}
bool lagiStopE022DisplayTasks(s_workArea* p){assert(p==&owner&&!acquiredStream&&!acquiredDragon);display.task.markFinished();return true;}
bool lagiStopE022MainLogic(s_workArea* p){assert(p==&owner&&!logic.task.m4_pSubTask);logic.task.markFinished();return true;}
bool lagiE022DisplayTasksRetired(s_workArea* p,bool& f){assert(p==&owner&&!linked.count(&display));acquiredDisplay=false;f=false;return true;}
bool lagiE022MainLogicRetired(s_workArea* p,bool& f){assert(p==&owner&&!linked.count(&logic));acquiredMain=false;f=false;return true;}
bool lagiE022ControlRetired(s_workArea* p,bool& f){assert(p==&owner&&!acquiredMain&&!acquiredStream);acquiredControl=false;f=false;return true;}
bool lagiRetireE022StartupAudio(s_workArea* p,bool completed,bool& f){assert(p==&owner&&!owner.task.m4_pSubTask&&!acquiredDisplay&&!acquiredMain&&!acquiredControl);++audioCalls;if(!audioDone)return false;acquiredAudio=false;f=!completed;return true;}
#include "../src/integration/lagi_e022_teardown.inc"
using P=lagi::E022ExitPhase;using R=lagi::E022ExitResult;
static lagi::E022TownEntry reset(bool full=true){
    linked.clear();attach(&manager);attach(&owner,&manager);attach(&foreign,&manager);gCurrentTownOverlay=&overlay;dramAllocatorHead=&newDram;vdp1AllocatorHead=&newVdp;dramAllocatorEnd={file};
    currentResTask=nullptr;twnMainLogicTask=cameraTaskPtr=gCutsceneTask=nullptr;
    acquiredStream=acquiredDragon=acquiredDisplay=acquiredMain=acquiredControl=acquiredAudio=full;closeOK=true;streamDone=dragonDone=audioDone=streamFault=false;freezes=quiesces=audioCalls=freedDram=freedVdp=projection=grid=0;
    lagi::E022TownEntry e;e.owner=&owner;e.overlay=&overlay;e.previousOverlay=&previous;e.dram=&newDram;e.previousDram=&oldDram;e.vdp1=&newVdp;e.previousVdp1=&oldVdp;
    if(full){attach(&script,&owner);attach(&logic,&owner);attach(&display,&owner);attach(&stream,&logic);attach(&dragon,&script);currentResTask=&script;twnMainLogicTask=&logic;cameraTaskPtr=&display;gCutsceneTask=&stream;script.m_UpdateMethod=noop;script.m_DrawMethod=noop;e.script=&script;e.completed=e.attempted=lagi::e022EntryBit(lagi::E022EntryStage::Count)-1;assert(lagi::e022ScriptLifecycle.begin(&owner,&overlay));}
    else e.fault=true;
    return e;
}
int main(){
    auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    auto run=[&](bool abort,bool fault){auto e=reset();lagi::E022TownExit x;auto tick=[&]{return lagiServiceE022TownTeardown(&owner,e,x,abort);};assert(lagiServiceE022TownTeardown(nullptr,e,x,false)==R::Blocked);assert(tick()==(abort?R::Waiting:R::Waiting));if(!abort){assert(x.phase==P::Idle);assert(lagi::e022ScriptLifecycle.accept(&owner,&overlay,0x060542a0,true,true));}closeOK=false;if(!abort){assert(tick()==R::Blocked&&x.phase==P::Stream&&!stream.task.finished);closeOK=true;}else closeOK=true;assert(tick()==R::Waiting&&x.phase==P::Stream&&!freedDram);unlink(&stream,&logic);gCutsceneTask=nullptr;streamDone=true;streamFault=fault;assert(tick()==R::Waiting&&!acquiredStream&&acquiredDragon);assert(!logic.task.finished);unlink(&dragon,&script);dragonDone=true;assert(tick()==R::Waiting&&x.phase==P::Children&&script.task.finished&&logic.task.finished&&display.task.finished);unlink(&script,&owner);unlink(&logic,&owner);unlink(&display,&owner);assert(tick()==R::Waiting&&x.phase==P::Audio&&audioCalls==1);audioDone=true;dramAllocatorEnd[0].m8_refcount=1;assert(tick()==R::Blocked&&x.phase==P::Resources&&!freedDram&&!freedVdp);dramAllocatorEnd[0].m8_refcount=0;assert(tick()==(abort||fault?R::Failed:R::Succeeded));assert(freedDram==1&&freedVdp==1&&projection==1&&grid==1&&gCurrentTownOverlay==&previous);assert(tick()==x.result&&freedDram==1);};
    run(false,false);run(false,true);run(true,false);
    auto e=reset(false);lagi::E022TownExit x;assert(lagiServiceE022TownTeardown(&owner,e,x,true)==R::Failed&&freedDram==1&&freedVdp==1);
    std::cout<<"E022 native teardown service ordering and failure receipt: PASS\n";
}
