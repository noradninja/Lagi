#include <cassert>
#include <array>
#include <cstdint>
#include <unordered_map>
#include "lagi/native_task_disposal.h"
struct s_task{bool finished{};bool isFinished()const{return finished;}};
struct s_workArea{s_task* task{};s_task* getTask(){assert(task);return task;}};
struct s_moduleManager{s_workArea* m8{};};
struct Manager:s_workArea{int m0_status=3,mE=0;s_workArea* m10_battleOverlay{};};
static Manager manager;static Manager* gBattleManager=&manager;
static std::unordered_map<const void*,s_task*> linked;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}}
struct Status{unsigned m4_gameStatus=0x0b,m8_nextGameStatus{};}gGameStatus;
struct Game{std::array<bool,256> bits{};unsigned writes{};bool getBit(unsigned bit){return bits.at(bit);}void setBit(unsigned bit){bits.at(bit)=true;++writes;}}mainGameState;
static unsigned requests{},logs{};
static void setNextGameStatus(unsigned next){assert(!gGameStatus.m8_nextGameStatus);gGameStatus.m8_nextGameStatus=next;++requests;}
namespace lagi::platform::logging{void writef(const char*){++logs;}}
static int exitMenuTaskSub1TaskDrawSub1(s_moduleManager*,unsigned index){switch(index){
#include "story_case.inc"
    default:assert(false);
}return 0;}
#include "../src/integration/lagi_garil_story_exit.inc"
int main(){
    s_workArea overlay; s_task overlayTask,managerTask;overlay.task=&overlayTask;manager.task=&managerTask;
    s_moduleManager owner{&overlay};linked[&manager]=&managerTask;linked[&overlay]=&overlayTask;manager.m10_battleOverlay=&overlay;
    assert(!lagiModuleOverlayFinished(&owner));assert(lagiHoldGarilStoryExit(&owner));assert(!requests&&!logs&&!mainGameState.writes);
    overlayTask.finished=true;assert(lagiModuleOverlayFinished(&owner));manager.m0_status=1;manager.m10_battleOverlay=nullptr;
    mainGameState.bits[0x91]=true;assert(lagiHoldGarilStoryExit(&owner)&&!requests); // still linked
    linked.erase(&overlay);overlay.task=nullptr;assert(lagiModuleOverlayFinished(&owner));
    mainGameState.bits[0x91]=false;assert(lagiHoldGarilStoryExit(&owner)&&!requests);
    manager.mE=2;assert(!lagiHoldGarilStoryExit(&owner)&&!requests&&!mainGameState.writes); // original defeat branch
    manager.mE=1;mainGameState.bits[0x91]=true;assert(lagiHoldGarilStoryExit(&owner)&&!requests);
    manager.mE=0;assert(lagiHoldGarilStoryExit(&owner));assert(requests==1&&logs==1&&mainGameState.writes==1&&mainGameState.getBit(0x58)&&gGameStatus.m8_nextGameStatus==0x0c);
    for(int i=0;i<100;++i)assert(lagiHoldGarilStoryExit(&owner));
    assert(requests==1&&logs==1&&mainGameState.writes==1);
    gGameStatus.m4_gameStatus=0x56;assert(!lagiHoldGarilStoryExit(&owner));
    overlay.task=&overlayTask;assert(lagiModuleOverlayFinished(&owner));overlayTask.finished=false;assert(!lagiModuleOverlayFinished(&owner));
}
