#include "lagi/native_e022_entry.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e022_startup_preflight.h"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
using s32=int;using Stage=lagi::E022EntryStage;
struct s_task {s_task* m4_pSubTask{},*m0_pNextTask{};bool isFinished(){return false;}};
struct s_workArea {s_task task;};struct townDebugTask2Function:s_workArea{};
static s_workArea manager,script,bg,logic,cam;static townDebugTask2Function owner;
static auto* gModuleManager=&manager;static auto* townDebugTask2=&owner;
static s_workArea* currentResTask{},*twnMainLogicTask{},*cameraTaskPtr{};
struct Dragon:s_workArea{int mC_dragonType=1;};static Dragon dragon;static auto* gDragonState=&dragon;
struct sTownOverlay{std::string m_name="TWN_E022.PRG";unsigned m_base=0x6054000,m_dataSize=49208;const void* m_data=this;std::vector<int*> mTownSetups;unsigned getSaturnPtr(unsigned a){return a;}};
static int setup;static sTownOverlay overlay,previous;static auto* gCurrentTownOverlay=&previous;
struct s_dramAllocator{};struct s_vdp1Allocator{};static s_dramAllocator oldDram,newDram;static s_vdp1Allocator oldVdp,newVdp;static auto* dramAllocatorHead=&oldDram;static auto* vdp1AllocatorHead=&oldVdp;
static struct {struct {int m10_nearClipDistance{},m30_oneOverNearClip{},m14_farClipDistance{},m38_oneOverFarClip{},m34_oneOverFarClip256{};}m405C;}graphicEngineStatus;
static unsigned char townBuffer[0xb0000];struct File{std::string mFileName;int m4_fileSize;unsigned m8_refcount{};void* mC_fileBundle{};};static std::vector<File> dramAllocatorEnd;
static std::unordered_map<const void*,s_task*> linked;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}}
static void attach(s_workArea* a,s_workArea* p=nullptr){linked[a]=&a->task;a->task={};if(p){a->task.m0_pNextTask=p->task.m4_pSubTask;p->task.m4_pSubTask=&a->task;}}
static std::vector<Stage> calls;static Stage failure=Stage::Count;static bool call(Stage s){calls.push_back(s);assert(gCurrentTownOverlay==&overlay);return s!=failure;}
static bool verify(sTownOverlay* o){return o==&overlay;}
static bool audio(s_workArea*,sTownOverlay*){return call(Stage::Audio);}
static int FP_Div(int a,int b){if(a==0x10000){assert(b==0x800);call(Stage::Clip);}else assert(b==0x200000);return int((static_cast<long long>(a)<<16)/b);}
static void initDramAllocator(s_workArea*,unsigned char*,std::size_t n,const char** names){assert(n==0xb0000&&!names[4]);dramAllocatorHead=&newDram;for(unsigned i=0;i<4;++i)dramAllocatorEnd.push_back({names[i],int(lagi::E022StartupPlan::sizes[i])});if(!call(Stage::Dram))dramAllocatorEnd[0].m8_refcount=1;}
static void initVdp1Ram(s_workArea*,unsigned a,unsigned n){assert(a==0x25c18800&&n==0x63800);if(call(Stage::Vdp1))vdp1AllocatorHead=&newVdp;}
static void registerNpcs(const std::vector<int*>&,unsigned a,unsigned arg){assert(a==0x6054158&&!arg);call(Stage::Register);}
static void startScriptTask(s_workArea* p){if(call(Stage::Script)){attach(&script,p);currentResTask=&script;}}
bool lagiBeginE022DisplayTasks(s_workArea*,sTownOverlay*){return call(Stage::Display);}
s_workArea* lagiCreateE022Background(s_workArea* p,sTownOverlay*){if(!call(Stage::Background))return nullptr;attach(&bg,p);return &bg;}
static s_workArea* mainLogic(s_workArea* p){if(!call(Stage::MainLogic))return nullptr;attach(&logic,p);return twnMainLogicTask=&logic;}
static void initVDP1Projection(unsigned a,int b){assert(a==0x1c71c71&&!b);call(Stage::Projection);}
s_workArea* lagiCreateE022Camera(s_workArea* p,sTownOverlay*){if(!call(Stage::Camera))return nullptr;attach(&cam,p);return cameraTaskPtr=&cam;}
static void updateDragonIfCursorChanged(int level){assert(level==1);dragon.mC_dragonType=call(Stage::Dragon)?1:0;}
#include "../src/integration/lagi_e022_entry.inc"
static void reset(){linked.clear();attach(&manager);attach(&owner,&manager);attach(&dragon,&manager);gCurrentTownOverlay=&previous;currentResTask=twnMainLogicTask=cameraTaskPtr=nullptr;dramAllocatorHead=&oldDram;vdp1AllocatorHead=&oldVdp;dramAllocatorEnd.clear();calls.clear();dragon.mC_dragonType=1;}
int main(){reset();overlay.mTownSetups={&setup};lagi::E022EntryHooks hooks{audio,mainLogic,verify};lagi::E022TownEntry state;assert(!lagiAssembleE022TownEntry(&owner,&overlay,0,hooks,state)&&calls.empty());
    auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    assert(!lagiAssembleE022TownEntry(&owner,&overlay,1,hooks,state)&&calls.empty());auto missing=hooks;missing.prepareAudio=nullptr;assert(!lagiAssembleE022TownEntry(&owner,&overlay,0,missing,state)&&calls.empty());
    assert(lagiAssembleE022TownEntry(&owner,&overlay,0,hooks,state)&&state.assembled());assert(calls.size()==unsigned(Stage::Count));for(unsigned i=0;i<calls.size();++i)assert(unsigned(calls[i])==i);assert(!lagiAssembleE022TownEntry(&owner,&overlay,0,hooks,state));
    for(auto s:{Stage::Audio,Stage::Dram,Stage::Vdp1,Stage::Script,Stage::Display,Stage::Background,Stage::MainLogic,Stage::Camera,Stage::Dragon}){reset();state={};failure=s;assert(!lagiAssembleE022TownEntry(&owner,&overlay,0,hooks,state)&&state.fault&&!state.assembled());assert(state.attempted==(lagi::e022EntryBit(s)*2-1)&&state.completed==(lagi::e022EntryBit(s)-1));assert(state.previousOverlay==&previous&&state.owner==&owner);if(s==Stage::Dram)assert(state.dram==&newDram);}
    std::cout<<"E022 native entry assembly and partial-failure journal: PASS\n";
}
