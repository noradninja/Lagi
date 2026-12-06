#include "lagi/e021_native_playback.h"
#include <cassert>
#include <string>
#include <vector>
using s32=int;
struct Task{bool finished{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct Area{Task task;Task* getTask(){return &task;}} owner,script,grid;
static Area* townDebugTask2=&owner,*currentResTask=&script,*townVar0{};
struct Overlay{std::string m_name="TWN_E021.PRG";} overlay;
static Overlay* gCurrentTownOverlay=&overlay;
struct Bundle{int data{};void* getRawBuffer(){return &data;}} bundle;
struct Allocation{unsigned m6_size=6452;} texture;
struct npcFileDeleter:Area{Bundle* m0_fileBundle=&bundle;Allocation* m4_vd1Allocation=&texture;} resource;
struct File{npcFileDeleter* mC_fileBundle{};};static std::vector<File> dramAllocatorEnd(5);
struct sTownGridSetup{unsigned mC_numEnvLCSTargets{},m0_width=1,m1_height=1,m4_cellSize=1;void* m8_pGrid{};std::vector<int> m10_nLCSTargets;};
struct sTownSetup{int m0=2;sTownGridSetup* m4_gridSetup{};std::vector<int> m8_scripts;};
static sTownGridSetup setupGrid;static sTownSetup setup{2,&setupGrid,{}};static std::vector<const sTownSetup*> setups{&setup};
static struct{const std::vector<const sTownSetup*>* m60_townSetup=&setups;int m5E=-1;const std::vector<int>* m64_scriptList{};unsigned m68_numEnvLCSTargets{};const std::vector<int>* m6C_LCSTargets{};int mF0{},mFC{};}npcData0;
struct sNullTask{};
static unsigned loads{},grids{},closes{},calls{};static bool failLoad{};
namespace lagi::tasks{static Task* find_linked_work_area_task(const void* p){return p==&resource?&resource.task:nullptr;}}
static void closeAllOpenFiles(){++closes;}
static void allocateNPC(Area*,int slot){assert(slot==2);++loads;dramAllocatorEnd[2].mC_fileBundle=failLoad?nullptr:&resource;}
static void resetWorldGrid(){}
static void decreaseNPCRefCount(int){}
static void initNPCSub0(npcFileDeleter* p,void*,unsigned,unsigned,unsigned){assert(p==&resource);++grids;}
template<class T>static Area* createSubTaskFromFunction(Area*,void*){return &grid;}
static void setSomethingInNpc0(int,int){}
#include "callbacks.inc"
static int simulateScript(bool fault){
    int r14=0;
    do {
#include "guard.inc"
        ++calls;++r14;
        if(fault&&r14==1)lagi::e021NativePlayback.reportChildFault(lagi::e021NativePlayback.captureForChild());
    }while(r14<2);
    return r14;
}
int main(){
    using namespace lagi;
    assert(simulateScript(false)==0&&!calls);
    auto begin=[](){auto t=e021NativePlayback.begin(&owner);assert(t.owner);npcData0.m5E=-1;return t;};
    auto t=begin();assert(simulateScript(true)==1&&calls==1&&e021NativePlayback.hasChildFault(t));
    assert(simulateScript(false)==0&&calls==1&&e021NativePlayback.retire(t));
    t=begin();assert(terminateTown()==-1&&e021NativePlayback.hasChildFault(t)&&!closes&&!owner.task.finished);assert(e021NativePlayback.retire(t));
    t=begin();int stream;assert(e021NativePlayback.attach(&owner,&stream,2));e021NativePlayback.naturalEnd(&stream,4,5850808,6900,5850808,6898,6900);e021NativePlayback.beforeStop(&stream);
    assert(terminateTown()==0&&simulateScript(false)==0&&!closes&&!owner.task.finished&&e021NativePlayback.retire(t));
    t=begin();assert(initNPC(1)==-1&&!loads&&!grids&&e021NativePlayback.retire(t));
    t=begin();failLoad=true;assert(initNPC(0)==-1&&loads==1&&!grids&&e021NativePlayback.retire(t));failLoad=false;
    t=begin();texture.m6_size=6451;assert(initNPC(0)==-1&&loads==2&&!grids&&e021NativePlayback.retire(t));texture.m6_size=6452;
    t=begin();assert(initNPC(0)==0&&loads==3&&grids==1&&!e021NativePlayback.hasChildFault(t));assert(e021NativePlayback.cancel(t)&&e021NativePlayback.retire(t));
    overlay.m_name="TWN_RUIN.PRG";assert(simulateScript(false)==2&&calls==3);assert(terminateTown()==0&&closes==1&&owner.task.finished);
}
