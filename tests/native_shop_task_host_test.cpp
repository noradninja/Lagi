#include <cassert>
#include <array>
#include <vector>
#include <cstdio>
#include <cstdint>
#include <string>
#include <utility>
#include <fstream>
#include <iterator>
#include "lagi/native_shop_indicators.h"
#include "lagi/native_linked_task_lookup.h"
using s32=int32_t;using u32=uint32_t;
struct Area;
struct s_task {
    Area* area=nullptr;
    s_task* m0_pNextTask=nullptr,*m4_pSubTask=nullptr;
    unsigned flags=0;
    Area* getWorkArea(){return area;}
    bool isFinished(){return flags&1;}bool isPaused(){return flags&2;}bool isDeleting(){return flags&4;}
    void markFinished(){flags|=1;}void markPaused(){flags|=2;}void clearPaused(){flags&=~2u;}
};
struct Area{s_task task{this};s_task* getTask(){return &task;}};
template<class T>struct s_workAreaTemplate:Area{
    struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};
};
Area root,script,subscene,replacement;
Area *townDebugTask2=&root,*currentResTask=&script,*townVar0=&subscene;
struct File{std::string m_name;u32 m_base;std::uint8_t* m_data;u32 m_dataSize;};
File overlay{},common{};File* gCurrentTownOverlay=&overlay,*gCommonFile=&common;
namespace lagi::tasks {
s_task* find_linked_work_area_task(const void* p){return findLinkedWorkArea(&root.task,p);}
void(*dispose)(void*)=nullptr;void register_work_area_disposer(void*,void(*fn)(void*)){dispose=fn;}
}
template<class T>T* createSiblingTask(Area* parent){auto* n=new T;auto** p=&parent->task.m0_pNextTask;while(*p)p=&(*p)->m0_pNextTask;*p=n->getTask();return n;}
struct {struct{int m0_menuId=0;}m40AC;struct{struct{struct{unsigned m8_newButtonDown=0,mC_newButtonDown2=0;}m0_current;}m0_inputDevices[1];}m4514;}graphicEngineStatus;
struct{struct{unsigned m4_TVSTAT=0;}*m4_pendingVdp2Regs=nullptr;}vdp2Controls;
struct Game{}mainGameState;
unsigned draws=0,videoRetires=0,sessionRetires=0,updates=0;bool failCursor=false,restoreSeen=false;
void playSystemSoundEffect(int){}
namespace lagi::platform::logging{template<class... T>void writef(T...) {}}
namespace lagi::shop {
struct Session{struct{std::vector<int> items{1},gunParts{2};}buy;Navigation navigation;
 template<class... A>bool load(u32,unsigned,A...){return true;}
 struct Input{unsigned pressed,repeated;};
 int update(Game&,Input in){++updates;navigation.stage=in.pressed?Stage::Retired:Stage::List;return -1;}
 void retire(Game&){++sessionRetires;assert(script.task.isPaused());}
};
struct Presentation{bool active=false;int descriptor(){return 0;}bool prepare(const OverlayView&,u32){return true;}bool acquire(){active=true;return true;}void retire(bool restore){if(active){++videoRetires;restoreSeen=restore;active=false;}}};
struct TextPublisher{bool publish(Presentation& p,int){assert(p.active);++draws;return true;}};
struct CursorBindings{bool attach(Area*,int,bool){return !failCursor;}void retire(){}void select(int){}};
int snapshot(const Session&,Game&){return 1;}
void draw_indicators(const Indicators&,const Navigation&,bool){}
}
#include "../src/integration/lagi_town_shop_task.inc"
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);
 std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(f),{}};
 overlay={"TWN_CARA.PRG",0x06054000,data.data(),u32(data.size())};common=overlay;
 root.task.m4_pSubTask=&script.task;script.task.m4_pSubTask=&subscene.task;
 using namespace lagi::shop;
 auto cleanup=[&](ShopTask* t){ShopTask::Delete(t);script.task.m0_pNextTask=nullptr;lagi::tasks::dispose(t);};
 lagiOpenNativeTownShop(0x6083978,0);auto* first=activeShop;
 assert(first&&lagiShopOwnsScriptPause()&&script.task.isPaused()&&script.task.m0_pNextTask==first->getTask());
 lagiOpenNativeTownShop(0x6083978,0);assert(activeShop==first);
 ShopTask::Update(first);ShopTask::Draw(first);assert(draws==1&&updates==1);
 graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown=1;
 ShopTask::Update(first);ShopTask::Draw(first);assert(draws==1&&first->getTask()->isFinished());
 cleanup(first);assert(!activeShop&&!script.task.isPaused()&&videoRetires==1&&sessionRetires==1&&restoreSeen);
 failCursor=true;lagiOpenNativeTownShop(0x6083978,0);assert(!activeShop&&!script.task.isPaused()&&videoRetires==2);
 cleanup(static_cast<ShopTask*>(script.task.m0_pNextTask->area));assert(videoRetires==2);
 failCursor=false;lagiOpenNativeTownShop(0x6083978,0);first=activeShop;assert(first);
 townVar0=&replacement;script.task.m4_pSubTask=&replacement.task;
 ShopTask::Update(first);ShopTask::Draw(first);assert(first->getTask()->isFinished()&&draws==1);
 cleanup(first);assert(!script.task.isPaused()&&videoRetires==3&&!restoreSeen&&sessionRetires==1);
 puts("PASS shop admission, sibling pause, duplicate reject, finished Draw guard, rollback and subscene replacement");
}
