#include "lagi/e021_native_playback.h"
#include "lagi/native_e021_teardown.h"
#include "lagi/native_e021_audio.h"
#include <array>
#include <cassert>
#include <vector>
using P=lagi::E021AudioPhase;using R=lagi::E021TeardownResult;
struct s_workArea{};
struct townDebugTask2Function:s_workArea{} owner,foreign;
struct s_task{ s_task* m4_pSubTask{};s_task* m0_pNextTask{};bool finished{},paused{};bool isFinished(){return finished;}void markFinished(){finished=true;}void markPaused(){paused=true;} } root,child1,child2,other;
struct sTownOverlay{} scene,previous;
struct s_dramAllocator{ s_dramAllocator* m10_nextNode{}; } oldDram,newDram{&oldDram},foreignDram;
struct s_vdp1Allocator{ s_vdp1Allocator* m0_nextAllocator{}; } oldVdp1,newVdp1{&oldVdp1},foreignVdp1;
struct npcFileDeleter{};
struct File{int m8_refcount{};npcFileDeleter* mC_fileBundle{};};
static std::vector<File> dramAllocatorEnd;
static s_dramAllocator* dramAllocatorHead;
static s_vdp1Allocator* vdp1AllocatorHead;
static sTownOverlay* gCurrentTownOverlay;
static townDebugTask2Function* townDebugTask2=&owner;
static s_workArea script,mainLogic,camera,grid,stream;
static s_workArea *currentResTask{},*twnMainLogicTask{},*cameraTaskPtr{},*townVar0{},*gCutsceneTask{};
static struct{void *m60_townSetup{},*m64_scriptList{},*m6C_LCSTargets{};std::array<int,16> m70_npcPointerArray{};void *m160_pEdgePosition{},*m164_cinematicBars{},*m16C_displayStringTask{},*m170_multiChoiceTask{};int mF4{};} npcData0;
static struct{void* m38_EnvironmentSetup{};} gWorldGrid;
static bool closeReady=true,worker=true,queue=true;
static P audio;
static std::uint64_t gen;
static unsigned closes{},queues{},dramPops{},vdpPops{},projections{},grids{};
static bool completed{};
namespace lagi {static std::vector<int> e021DecodedBundles;}
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* a){if(a==&owner)return &root;if(a==&foreign)return &other;if(root.m4_pSubTask&&(a==&script||a==&mainLogic||a==&camera||a==&grid))return &child1;return nullptr;}}
bool lagiQuiesceE021Cutscene(s_workArea* p){assert(p==&owner&&(!root.m4_pSubTask||(child1.paused&&child2.paused)));if(!closeReady)return false;++closes;return true;}
P lagiE021AudioPhase(std::uint64_t g){assert(g==gen);return audio;}
bool lagiE021AudioWorkerAvailable(){return worker;}
bool lagiQueueE021RetireAudio(std::uint64_t g,bool success){assert(g==gen&&!root.m4_pSubTask);if(!queue)return false;++queues;completed=success;audio=P::Retiring;return true;}
static void freeRamResources(s_workArea* p){assert(p==&owner&&!root.m4_pSubTask&&dramAllocatorHead==&newDram);++dramPops;dramAllocatorHead=dramAllocatorHead->m10_nextNode;dramAllocatorEnd.clear();}
static void vdp1FreeLastAllocation(s_workArea* p){assert(p==&owner&&!root.m4_pSubTask&&vdp1AllocatorHead==&newVdp1);++vdpPops;vdp1AllocatorHead=vdp1AllocatorHead->m0_nextAllocator;}
static void initTownProjection(){++projections;}
static void initTownGrid(){++grids;}
#include "../src/integration/lagi_e021_teardown.inc"
static lagi::E021TownEntry begin(bool full){
    using namespace lagi;
    E021TownEntry e;e.token=e021NativePlayback.begin(&owner);assert(e.token.owner);gen=e.token.generation;
    e.overlay=&scene;e.previousOverlay=&previous;e.previousDram=&oldDram;e.previousVdp1=&oldVdp1;
    e.dram=full?&newDram:nullptr;e.vdp1=full?&newVdp1:nullptr;
    e.attempted=e.completed=full?e021EntryBit(E021EntryStage::Count)-1:e021EntryBit(E021EntryStage::Audio);
    if(!full)e.completed=0;
    root={&child1,nullptr,false,false};child1={nullptr,&child2,false,false};child2={};
    gCurrentTownOverlay=&scene;dramAllocatorHead=full?&newDram:&oldDram;vdp1AllocatorHead=full?&newVdp1:&oldVdp1;
    dramAllocatorEnd.assign(5,{});currentResTask=&script;twnMainLogicTask=&mainLogic;cameraTaskPtr=&camera;townVar0=&grid;
    audio=full?P::Ramping:P::Idle;
    if(full){assert(e021NativePlayback.attach(&owner,&stream,2));e021NativePlayback.naturalEnd(&stream,4,5850808,6900,5850808,6898,6900);e021NativePlayback.beforeStop(&stream);assert(e021NativePlayback.acceptScript(&owner));}
    else assert(e021NativePlayback.fail(e.token));
    return e;
}
int main(){
    using namespace lagi;
    auto e=begin(true);E021TownExit exit;
    auto tick=[&](bool abort=false){return lagiServiceE021TownTeardown(&owner,e,exit,abort);};
    assert(lagiServiceE021TownTeardown(&foreign,e,exit,false)==R::Blocked);
    closeReady=false;assert(tick()==R::Blocked&&child1.paused&&child2.paused&&!child1.finished&&!closes);
    closeReady=true;assert(tick()==R::Waiting&&closes==1);assert(tick()==R::Waiting&&child1.finished&&child2.finished);
    // Delete callbacks may have run, but links still exist. No release yet.
    for(int i=0;i<100;++i)assert(tick()==R::Waiting&&!queues&&!dramPops&&!vdpPops);
    root.m4_pSubTask=nullptr;assert(tick()==R::Waiting);assert(tick()==R::Waiting&&!queues);
    audio=P::Ramped;queue=false;assert(tick()==R::Waiting&&!queues);queue=true;assert(tick()==R::Waiting&&queues==1&&completed);
    assert(tick()==R::Waiting&&!dramPops);audio=P::Retired;assert(tick()==R::Waiting);
    dramAllocatorHead=&foreignDram;assert(tick()==R::Blocked&&!dramPops&&!vdpPops);dramAllocatorHead=&newDram;
    vdp1AllocatorHead=&foreignVdp1;assert(tick()==R::Blocked&&!dramPops&&!vdpPops);vdp1AllocatorHead=&newVdp1;
    dramAllocatorEnd[4].m8_refcount=1;assert(tick()==R::Blocked&&!dramPops&&!vdpPops);dramAllocatorEnd[4].m8_refcount=0;
    lagi::e021DecodedBundles.push_back(1);assert(tick()==R::Blocked&&!dramPops&&!vdpPops);lagi::e021DecodedBundles.clear();
    assert(tick()==R::Waiting&&dramPops==1&&vdpPops==1&&projections==1&&grids==1);
    assert(gCurrentTownOverlay==&previous&&dramAllocatorHead==&oldDram&&vdp1AllocatorHead==&oldVdp1&&!currentResTask&&!twnMainLogicTask&&!cameraTaskPtr&&!townVar0);
    assert(tick()==R::Succeeded&&tick()==R::Succeeded&&e021NativePlayback.phase()==E021ScenePhase::idle&&!root.finished);
    // Partial entry with no admitted audio generation must not pop previous roots.
    e=begin(false);exit={};assert(tick()==R::Waiting&&tick()==R::Waiting);root.m4_pSubTask=nullptr;
    assert(tick()==R::Waiting&&tick()==R::Waiting&&tick()==R::Waiting&&tick()==R::Failed);
    assert(dramPops==1&&vdpPops==1&&queues==1&&gCurrentTownOverlay==&previous);
    // An otherwise successful receipt is insufficient after late worker loss.
    e=begin(true);exit={};assert(tick()==R::Waiting&&tick()==R::Waiting);root.m4_pSubTask=nullptr;assert(tick()==R::Waiting);
    audio=P::Ramped;worker=false;assert(tick()==R::Blocked&&dramPops==1);worker=true;
    assert(tick()==R::Waiting&&queues==2&&!completed);audio=P::Retired;assert(tick()==R::Waiting&&tick()==R::Waiting&&tick()==R::Failed);
    assert(dramPops==2&&vdpPops==2&&!root.finished);
}
