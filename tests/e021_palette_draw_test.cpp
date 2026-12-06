#include "lagi/e021_palette_sequence.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
using s32=std::int32_t;using u32=std::uint32_t;using u8=std::uint8_t;
struct Task{bool finished{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{Task task;Task* getTask(){return &task;}};
template<class T>struct s_workAreaTemplate:s_workArea{struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};};
static s_workArea grid,stream,foreign;static s_workArea* townVar0=&grid,*gCutsceneTask=&stream,*created{};
static void(*disposer)(void*){};
template<class T>T* createSubTask(s_workArea* p){assert(p==townVar0&&!created);auto* t=new T;created=t;return t;}
namespace lagi::tasks{void register_work_area_disposer(void* p,void(*d)(void*)){assert(p==created&&!disposer);disposer=d;}}
struct sTownOverlay{u8* m_data;std::size_t m_dataSize;u32 m_base;u8* getSaturnPtr(u32 a){return m_data+(a-m_base);}};
static sTownOverlay overlay;static sTownOverlay* gCurrentTownOverlay=&overlay;
static bool e021Linked(s_workArea* p){return p&&!p->task.finished;}
static bool e021SceneLive(s_workArea* p,sTownOverlay* o){return e021Linked(p)&&o==gCurrentTownOverlay&&o==&overlay;}
static int half=200;static bool done{};static int townIsCutsceneDone(){return done;}static int townGetCutsceneHalfPosition(){assert(e021Linked(gCutsceneTask));return half;}
static std::array<u8,4096> cram;static unsigned copies{},logs{};
static u8* getVdp2Cram(u32 at){return cram.data()+at;}
static void asyncDmaCopy(u8* src,u8* dst,u32 n,u32 mode){assert(!mode&&n==32);++copies;std::copy_n(src,n,dst);}
namespace lagi::platform::logging{void writef(const char*){++logs;}}
struct sKernelScriptFunctions{struct Named{s32(*func)(s32);const char* name;};std::map<u32,Named> m_oneArg;};
#include "../src/integration/lagi_e021_palette_task.inc"
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<u8> bytes(std::istreambuf_iterator<char>(f),{});overlay={bytes.data(),bytes.size(),0x06054000};
    sKernelScriptFunctions funcs;lagiBindE021PaletteScriptFunctions(funcs);auto start=funcs.m_oneArg.at(0x0605796e).func;
    assert(start(0)==-1&&!created);
    int sceneOwner;
    for(unsigned address:{0x06061974u,0x06061a00u,0x06061a8cu,0x06061b18u,0x06061ba4u}){
        auto token=lagi::e021NativePlayback.begin(&sceneOwner);assert(token.owner);
        half=200;copies=0;assert(start(address)==0);auto* t=static_cast<E021PaletteTask*>(created);auto* def=t->getTypedTaskDefinition();assert(!def->init&&!def->update&&def->draw&&!def->del);
        def->draw(t);assert(copies==1);const auto& first=t->plan.frames[0];assert(std::equal(bytes.begin()+(first.source-overlay.m_base),bytes.begin()+(first.source-overlay.m_base)+32,cram.begin()+t->plan.destination));
        for(int i=0;i<100;++i)def->draw(t);
        assert(copies==1);
        for(half=199;half>=0&&!t->task.finished;--half)def->draw(t);
        if(t->plan.oneShot)assert(copies==15&&t->task.finished);else{assert(copies>15&&!t->task.finished);townVar0=&foreign;def->draw(t);townVar0=&grid;assert(t->task.finished);}
        assert(t->token.generation==token.generation);
        assert(lagi::e021NativePlayback.hasChildFault(token)==!t->plan.oneShot);
        auto n=copies;def->draw(t);assert(copies==n);disposer(created);created=nullptr;disposer=nullptr;
        if(lagi::e021NativePlayback.phase()!=lagi::E021ScenePhase::failed)assert(lagi::e021NativePlayback.cancel(token));
        assert(lagi::e021NativePlayback.retire(token));
    }
    auto token=lagi::e021NativePlayback.begin(&sceneOwner);assert(token.owner);
    half=100;assert(start(0x06061974)==0);auto* t=static_cast<E021PaletteTask*>(created);half=102;E021PaletteTask::Draw(t);assert(t->task.finished&&logs==1&&lagi::e021NativePlayback.hasChildFault(token));disposer(created);
    assert(lagi::e021NativePlayback.retire(token));
}
