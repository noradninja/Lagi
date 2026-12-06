#include "lagi/e021_dispatch_gate.h"
#include <cassert>
#include <array>
#include <string>
#include <unordered_map>
using s8=signed char;using s32=int;using u32=unsigned;
struct s_task{bool finished{};bool isFinished()const{return finished;}};
struct s_workArea{s_task task;s_task* getTask(){return &task;}};
struct s_moduleManager:s_workArea{s_workArea* m8{};} manager,foreign;
static s_moduleManager* gModuleManager=&manager;
struct Battle:s_workArea{int m0_status=1,mE=0;s_workArea* m10_battleOverlay{};} battle;
static Battle* gBattleManager=&battle;
static std::unordered_map<const void*,s_task*> linked;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}}
static struct{int m4_gameStatus=0xb,m8_nextGameStatus{},m2{};}gGameStatus;
static struct{std::array<bool,256> bits{};unsigned writes{};bool getBit(unsigned b){return bits.at(b);}void setBit(unsigned b){bits.at(b)=true;++writes;}void setPackedBits(int,int,int){}}mainGameState;
static unsigned requests{},logs{},starts{},otherStarts{},resets{},advances{};
static void setNextGameStatus(unsigned next){assert(!gGameStatus.m8_nextGameStatus);gGameStatus.m8_nextGameStatus=next;++requests;}
namespace lagi::platform::logging{void writef(const char*){++logs;}}
static int exitMenuTaskSub1TaskDrawSub1(s_workArea* pWorkArea,unsigned index){switch(index){
#include "story_cases.inc"
    default:assert(false);
}return 0;}
#include "../src/integration/lagi_garil_story_exit.inc"
static bool lagiHoldE021ModuleTransition(s_moduleManager*,bool){return false;}
static void moduleTick(s_moduleManager* pWorkArea){
#include "pre_guard.inc"
#include "state1_guard.inc"
#include "skip_exit.inc"
    ++advances;
}
static s_workArea town;static s_workArea* townDebugTask2=&town;
static bool startOK=true;
static s_workArea* lagiStartE021TownOwner(s_workArea* a,u32 arg){assert(a==townDebugTask2&&arg==0&&lagi::e021DispatchGate.entered(gModuleManager));++starts;return startOK?a:nullptr;}
static s_workArea* otherStart(s_workArea* a,u32){++otherStarts;return a;}
#define overlayStart_TWN_RUIN otherStart
#define overlayStart_TWN_EXCA otherStart
#define overlayStart_TWN_E006 otherStart
#define overlayStart_TWN_E011 otherStart
#define overlayStart_TWN_E014 otherStart
#define overlayStart_TWN_CAMP otherStart
#define overlayStart_TWN_ZOAH otherStart
#define overlayStart_TWN_CARA otherStart
#define overlayStart_TWN_SEEK otherStart
static s_workArea*(*gFieldOverlayFunction)(s_workArea*,u32){};
static struct{s8 m5C{},m5D{};}npcData0;
static std::array<unsigned,3> pauseEngine{};
static int cameraProperties2;
static struct{int m28_dragon3dModel;}dragon;static auto* gDragonState=&dragon;
static struct{int getSaturnPtr(int a){return a;}} common;static auto* gCommonFile=&common;
static std::string name="TWN_E021.PRG";
static std::string readSaturnString(int){return name;}
static int readSaturnEA(int a){return a;}
namespace TWN_RUIN_data{void makeCurrent(){}}
static void resetCameraProperties2(int*){++resets;}
static void reset3dEngine(){++resets;}
static void resetTempAllocators(){++resets;}
static void initTownGrid(){++resets;}
static void setupDragonForTown(int*){++resets;}
#include "town.inc"
int main(){
    using namespace lagi;
    linked[&battle]=battle.getTask();s_workArea overlay;manager.m8=&overlay;
    linked[&overlay]=overlay.getTask();mainGameState.bits[0x91]=true;
    assert(!lagiModuleOverlayFinished(&manager));
    moduleTick(&manager);assert(!requests&&!advances);
    linked.erase(&overlay);assert(lagiModuleOverlayFinished(&manager));
    gGameStatus.m8_nextGameStatus=0x0c;moduleTick(&manager);assert(!requests&&!advances);gGameStatus.m8_nextGameStatus=0;
    moduleTick(&manager);assert(requests==1&&mainGameState.writes==1&&gGameStatus.m8_nextGameStatus==0x0c&&!advances);
    moduleTick(&manager);
    if(!LAGI_E021_ACTIVATE){assert(!advances&&requests==1);return 0;}
    assert(advances==1&&requests==1&&mainGameState.writes==1&&e021DispatchGate.released(&manager));
    // Model native status publication after the exact generated state1 guard.
    gGameStatus.m4_gameStatus=0x0c;gGameStatus.m8_nextGameStatus=0;manager.m8=&town;
    loadTownPrg(9,0);assert(starts==1&&resets==5&&e021DispatchGate.entered(&manager)&&!gFieldOverlayFunction);
    moduleTick(&manager);assert(advances==1&&requests==1);
    assert(e021DispatchGate.retire(&manager));manager.m8=nullptr;moduleTick(&manager);
    assert(requests==2&&gGameStatus.m8_nextGameStatus==0x0d&&e021DispatchGate.phase()==E021DispatchPhase::Following);
    for(int i=0;i<100;++i){moduleTick(&manager);}assert(advances==1&&requests==2);
    // A new fixture generation is test-only. Invalid mapping and failed entry
    // must hold without falling into another town or reusing a stale callback.
    for(int i=0;i<3;++i){
        e021DispatchGate={};assert(e021DispatchGate.queue(&manager)&&e021DispatchGate.release(&manager,true,true,true,true));
        gGameStatus.m8_nextGameStatus=0;name=i==0?"TWN_RUIN.PRG":"TWN_E021.PRG";startOK=i!=2;
        loadTownPrg(i==1?8:9,0);assert(e021DispatchGate.phase()==E021DispatchPhase::Failed&&!gFieldOverlayFunction&&!otherStarts);
        moduleTick(&manager);assert(advances==1&&requests==2);
    }
    gGameStatus.m4_gameStatus=4;name="TWN_RUIN.PRG";loadTownPrg(0,0);assert(otherStarts==1);
}
