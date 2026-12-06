#include "lagi/e021_native_playback.h"
#include "lagi/native_e021_teardown.h"
#include "lagi/native_e021_audio.h"
#include "lagi/native_linked_task_lookup.h"
#include <cassert>
#include <cstdlib>
#include <array>
#include <unordered_map>
using P=lagi::E021AudioPhase;using R=lagi::E021TeardownResult;
struct s_task;
struct s_workArea{
    s_task* task{};
    virtual void Update()=0;virtual void Draw()=0;virtual void Delete()=0;
    static void* operator new(std::size_t n){return std::malloc(n);}
    static void operator delete(void* p){std::free(p);}
};
struct s_task{
    s_task* m0_pNextTask{};s_task* m4_pSubTask{};unsigned m14_flags{};s_workArea* work{};
    s_workArea* getWorkArea(){return work;}
    bool isFinished(){return m14_flags&1;}bool isPaused(){return m14_flags&2;}bool isDeleting(){return m14_flags&4;}
    void markFinished(){m14_flags|=1;}
};
#define TASK_FLAGS_DELETING 4
struct townDebugTask2Function:s_workArea{
    void(*m_UpdateMethod)(townDebugTask2Function*){};void(*m_DrawMethod)(townDebugTask2Function*){};void(*m_DeleteMethod)(townDebugTask2Function*){};
    void Update()override{if(m_UpdateMethod)m_UpdateMethod(this);}void Draw()override{if(m_DrawMethod)m_DrawMethod(this);}void Delete()override{if(m_DeleteMethod)m_DeleteMethod(this);}
};
struct s_moduleManager:s_workArea{
    s_workArea* m8{};void Update()override{};void Draw()override;void Delete()override{}
};
static s_moduleManager manager,foreign;
static s_moduleManager* gModuleManager=&manager;
static townDebugTask2Function* townDebugTask2{};
static s_task managerTask,foreignTask;
static std::array<unsigned char,3> pauseEngine{};
static int numActiveTask{};
static unsigned cleared{},logs{},advances{},teardownCalls{};
static struct{int m8_nextGameStatus{};}gGameStatus;
static bool admitted=true,partial=false,worker=true;
static P audio=P::Started;static R result=R::Waiting;
static bool sawAbort=false;
static std::unordered_map<void*,void(*)(void*)> disposers;
namespace lagi::tasks{
    s_task* find_linked_work_area_task(const void* a){return findLinkedWorkArea(&managerTask,a);}
    void register_work_area_disposer(void* a,void(*d)(void*)){assert(disposers.emplace(a,d).second);}
    void dispose_registered_work_area(void* a){auto i=disposers.find(a);assert(i!=disposers.end());auto d=i->second;disposers.erase(i);d(a);}
}
namespace lagi::platform::logging{void writef(const char*,...){++logs;}}
static void clearModuleManagerOverlayTask(townDebugTask2Function* p){assert(gModuleManager->m8==p);gModuleManager->m8=nullptr;++cleared;}
bool lagiAssembleE021TownEntry(townDebugTask2Function* p,unsigned,lagi::E021TownEntry& e){
    if(!admitted)return false;
    e.token=lagi::e021NativePlayback.begin(p);assert(e.token.owner);
    e.completed=lagi::e021EntryBit(lagi::E021EntryStage::Audio);
    if(partial){lagi::e021NativePlayback.fail(e.token);return false;}
    return true;
}
P lagiE021AudioPhase(std::uint64_t){return audio;}
bool lagiE021AudioWorkerAvailable(){return worker;}
R lagiServiceE021TownTeardown(townDebugTask2Function*,const lagi::E021TownEntry& e,lagi::E021TownExit&,bool abort){
    ++teardownCalls;sawAbort|=abort;
    if(result==R::Succeeded||result==R::Failed){assert(lagi::e021NativePlayback.cancel(e.token)||lagi::e021NativePlayback.phase()==lagi::E021ScenePhase::failed);assert(lagi::e021NativePlayback.retire(e.token));}
    return result;
}
#include "../src/integration/lagi_e021_owner.inc"
void s_moduleManager::Draw(){
    if(lagiHoldE021ModuleTransition(this,gGameStatus.m8_nextGameStatus!=0))return;
    if(m8&&!m8->task->isFinished()){
        if(gGameStatus.m8_nextGameStatus)m8->task->markFinished();else return;
    }
    ++advances;
}
// The runner extracts processTasks verbatim from Lagi's actual native scheduler.
#include "scheduler.inc"
static townDebugTask2Function* start(){
    auto* p=new townDebugTask2Function;
    townDebugTask2=p;p->task=new s_task{nullptr,nullptr,0,p};managerTask.m4_pSubTask=p->task;++numActiveTask;
    assert(lagiStartE021TownOwner(p,0)==p);manager.m8=p;return p;
}
static void frame(){s_task* head=&managerTask;processTasks(&head);assert(head==&managerTask);}
int main(int argc,char** argv){
    assert(argc==2);const int scenario=std::atoi(argv[1]);
    managerTask={nullptr,nullptr,0,&manager};manager.task=&managerTask;foreignTask={nullptr,nullptr,0,&foreign};foreign.task=&foreignTask;
    assert(!lagiHoldE021ModuleTransition(&manager,false)&&!lagiStartE021TownOwner(&foreign,0));
    if(scenario==1)admitted=false;
    if(scenario==2)partial=true;
#if LAGI_E021_ACTIVATE
    assert(lagi::e021DispatchGate.queue(&manager));
    assert(lagi::e021DispatchGate.release(&manager,true,true,true,true));
    assert(lagi::e021DispatchGate.enter(&manager,9,0,"TWN_E021.PRG"));
#endif
    auto* p=start();assert(lagiHoldE021ModuleTransition(&manager,false)&&!lagiHoldE021ModuleTransition(&foreign,true));
    assert(!lagiStartE021TownOwner(p,0));
    if(scenario==0){
        for(int i=0;i<100;++i){frame();}assert(teardownCalls==100&&!advances&&!cleared&&!p->task->isFinished());
        result=R::Blocked;frame();assert(!cleared&&!advances&&!p->task->isFinished());
        result=R::Succeeded;frame();assert(cleared==1&&!advances&&manager.m8==nullptr&&managerTask.m4_pSubTask&&townDebugTask2==nullptr);
        assert(lagiHoldE021ModuleTransition(&manager,false));frame();assert(!managerTask.m4_pSubTask&&!advances&&!numActiveTask&&disposers.empty());
        assert(!lagiHoldE021ModuleTransition(&manager,false));frame();assert(advances==1);
#if LAGI_E021_ACTIVATE
        assert(lagi::e021DispatchGate.retired(&manager));
#endif
    }else if(scenario==1){
        for(int i=0;i<100;++i){frame();}assert(!teardownCalls&&!advances&&!cleared&&!p->task->isFinished()&&logs==1);
    }else if(scenario==2||scenario==3||scenario==4){
        if(scenario==3)gGameStatus.m8_nextGameStatus=0x0d;
        if(scenario==4)audio=P::Failed;
        result=R::Failed;frame();assert(sawAbort&&!advances&&!cleared&&!p->task->isFinished());
        for(int i=0;i<100;++i){frame();}assert(teardownCalls==1&&logs==1&&lagiHoldE021ModuleTransition(&manager,false));
    }else if(scenario==5){
        // Unexpected external finish: the scheduler disposes the task, but
        // the manager must remain held even after m8 is cleared for safety.
        p->task->markFinished();frame();assert(!cleared&&!advances);frame();assert(!manager.m8&&!townDebugTask2&&!managerTask.m4_pSubTask&&disposers.empty());
        frame();assert(!advances&&lagiHoldE021ModuleTransition(&manager,false));
#if LAGI_E021_ACTIVATE
        assert(!lagi::e021DispatchGate.retired(&manager));
#endif
        return 0;
    }else if(scenario==6){
        result=R::Succeeded;frame();assert(cleared==1&&!advances);gGameStatus.m8_nextGameStatus=0x49;
        frame();frame();assert(!advances&&lagiHoldE021ModuleTransition(&manager,false)&&disposers.empty());
#if LAGI_E021_ACTIVATE
        assert(!lagi::e021DispatchGate.retired(&manager));
#endif
        return 0;
    }else if(scenario==7||scenario==8){
        pauseEngine[0]=1;
        for(int i=0;i<100;++i){frame();}assert(!teardownCalls&&!advances&&!cleared&&!p->task->isFinished());
        if(scenario==7)gGameStatus.m8_nextGameStatus=0x49;
        else assert(lagi::e021NativePlayback.reportChildFault(lagi::e021NativePlayback.captureForChild()));
        result=R::Failed;frame();assert(teardownCalls==1&&!advances&&!cleared&&!p->task->isFinished());
        for(int i=0;i<100;++i){frame();}assert(teardownCalls==1&&lagiHoldE021ModuleTransition(&manager,false));
    }else assert(false);
#if LAGI_E021_ACTIVATE
    if(scenario!=0)assert(!lagi::e021DispatchGate.retired(&manager));
#endif
    // Fixtures do not invent a production reset path; dispose held test
    // objects explicitly after assertions to keep ASan/LSan useful.
    if(managerTask.m4_pSubTask){auto* t=managerTask.m4_pSubTask;managerTask.m4_pSubTask=nullptr;lagi::tasks::dispose_registered_work_area(p);delete t;}
}
