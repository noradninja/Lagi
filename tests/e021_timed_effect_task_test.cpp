#include "lagi/e021_timed_effects.h"
#include "lagi/e021_effect_model.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <fstream>
#include <iterator>
#include <map>
#include <unordered_map>
using u8=std::uint8_t;using u32=std::uint32_t;using s32=std::int32_t;
struct s_task{bool finished{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task task;s_task* getTask(){return &task;}};
template<class T>struct s_workAreaTemplate:s_workArea{
    struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};
};
static std::unordered_map<void*,void(*)(void*)> disposers;
namespace lagi::tasks{void register_work_area_disposer(void* p,void(*d)(void*)){assert(disposers.emplace(p,d).second);}}
struct sTownOverlay{u8* m_data;std::size_t m_dataSize;u32 m_base;};
static sTownOverlay overlay,foreign;static sTownOverlay* gCurrentTownOverlay=&overlay;
static struct Meta{unsigned mC_frameRate=60,m10_totalFrames=6900;} metadata;
struct sStreamingFile{struct{int m0=4;unsigned m84_frameIndex{};}m28;Meta* m194=&metadata;};
static sStreamingFile streamState,otherState;
struct sCutsceneTask:s_workArea{sStreamingFile* m0;};static sCutsceneTask stream{{},&streamState},otherStream{{},&otherState};static sCutsceneTask* gCutsceneTask=&stream;
struct Bundle{std::vector<u8> data;u8* getRawBuffer(){return data.data();}}bundle;
struct npcFileDeleter:s_workArea{Bundle* m0_fileBundle;};
static npcFileDeleter resource{{},&bundle};static npcFileDeleter* resourceOwner=&resource;
struct Entry{int m4_fileSize;};static std::array<Entry,4> dramAllocatorEnd{{{0},{0},{5824},{51616}}};
static s_workArea script,otherScript;static s_workArea* currentResTask=&script;
static bool done{};static int half=3450;static unsigned logs{},creates{},attempts{},clockReads{},rejectAt=~0u;
static std::vector<std::pair<u32,u32>> dispatched;
static bool e021Linked(s_workArea* p){return p&&!p->task.finished;}
static bool e021SceneLive(s_workArea* p,sTownOverlay* o){return e021Linked(p)&&o==&overlay&&o==gCurrentTownOverlay;}
static npcFileDeleter* e021EffectResourceOwner(){return resourceOwner;}
constexpr std::size_t e021EffectTextureBytes=51616;
static int townIsCutsceneDone(){return done;}
#ifdef LAGI_TEST_NATIVE_E021_CLOCK
static struct{unsigned m4_TVSTAT{};} VDP2Regs_;
static struct{unsigned mF0{};} npcData0;
static bool e021TownCurrent(){return gCurrentTownOverlay==&overlay;}
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* area){return area==gCutsceneTask&&e021Linked(gCutsceneTask)?gCutsceneTask->getTask():nullptr;}}
#include "e021_native_clock_query.inc"
#endif
static int townGetCutsceneHalfPosition(){
    ++clockReads;
#ifdef LAGI_TEST_NATIVE_E021_CLOCK
    // Invalid half values in the fault-injection cases are deliberate;
    // all ordinary active samples use the original native frame query.
    if(half>=0&&half<=3450){
        streamState.m28.m84_frameIndex=unsigned(6900-2*half);
        return nativeTownGetCutsceneHalfPosition();
    }
#endif
    return half;
}
static s_workArea dummy;
static s_workArea* dispatch(sTownOverlay* o,u32 a,u32 f){assert(o==&overlay);if(attempts++==rejectAt)return nullptr;dispatched.emplace_back(a,f);return &dummy;}
static s_workArea* lagiCreateE021SpriteEffect(sTownOverlay* o,u32 a){return dispatch(o,a,0x060582b2);}
static s_workArea* lagiCreateE021ModelEffect(sTownOverlay* o,u32 a){return dispatch(o,a,0x060583fa);}
static std::string lastLog;
namespace lagi::platform::logging{void writef(const char* format,...){++logs;char buf[512];va_list args;va_start(args,format);std::vsnprintf(buf,sizeof buf,format,args);va_end(args);lastLog=buf;}}
template<class T>T* createSubTask(s_workArea* p){assert(p==currentResTask);++creates;return new T;}
struct sKernelScriptFunctions{struct Named{s32(*func)(s32);const char* name;};std::map<u32,Named> m_oneArg;};
#include "../src/integration/lagi_e021_timed_effect_task.inc"
static std::vector<u8> read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static void retire(){auto* t=e021TimedEffects;assert(t&&t->task.finished);auto d=disposers.at(t);disposers.erase(t);d(t);assert(!e021TimedEffects);}
int main(int argc,char** argv){
    assert(argc==3);auto prg=read(argv[1]);bundle.data=read(argv[2]);overlay={prg.data(),prg.size(),0x06054000};
    sKernelScriptFunctions functions;lagiBindE021TimedEffectScriptFunctions(functions);auto start=functions.m_oneArg.at(0x060581dc).func;
    assert(start(0)==-1);resourceOwner=nullptr;assert(start(0x06060d3c)==-1);resourceOwner=&resource;
    auto old=bundle.data[4];bundle.data[4]=0xff;assert(start(0x06060d3c)==-1);bundle.data[4]=old;
    assert(!creates&&disposers.empty());
    std::vector<lagi::E021TimedEffect> expected;assert(lagi::decodeE021TimedEffects({prg.data(),prg.size(),overlay.m_base},0x06060d3c,expected));
    assert(expected.size()==208&&expected.front().remainingHalf==3110);
#ifdef LAGI_TEST_NATIVE_E021_CLOCK
    streamState.m28={2,0};streamState.m194=nullptr;
    assert(nativeTownGetCutsceneHalfPosition()==0);
    streamState.m28.m0=3;streamState.m194=&metadata;
    assert(nativeTownGetCutsceneHalfPosition()==0x3fffffff);
    streamState.m28.m0=4;
    assert(nativeTownGetCutsceneHalfPosition()==3450);
    streamState.m28.m84_frameIndex=680;
    assert(nativeTownGetCutsceneHalfPosition()==3110);
    streamState.m28.m84_frameIndex=0;
#endif
    int sceneOwner;
    auto begin=[&](){auto token=lagi::e021NativePlayback.begin(&sceneOwner);assert(token.owner);return token;};
    auto token=begin();
    for(int stride:{1,2,16,32,3450}){
        half=3450;attempts=0;dispatched.clear();assert(start(0x06060d3c)==0);assert(start(0x06060d3c)==-1);
        auto* t=e021TimedEffects;
        // Hardware startup: state2 without header, then state3 with the
        // native 0x3fffffff half-position sentinel. Neither may dispatch.
        clockReads=0;streamState.m28={2,0};streamState.m194=nullptr;half=0;
        for(int i=0;i<120;++i)E021TimedEffectTask::Update(t);
        streamState.m28.m0=3;streamState.m194=&metadata;half=0x3fffffff;
        for(int i=0;i<120;++i)E021TimedEffectTask::Update(t);
        assert(!clockReads&&!attempts&&!t->clockStarted&&!t->faulted&&!t->task.finished);
        assert(!lagi::e021NativePlayback.hasChildFault(token));
        streamState.m28.m0=4;half=3450;E021TimedEffectTask::Update(t);
        assert(t->clockStarted&&clockReads==1&&!attempts);
        assert(lastLog.find("clock active half=3450 frame=0 rows=208")!=std::string::npos);
        half=3111;E021TimedEffectTask::Update(t);assert(!attempts);
        half=3110;E021TimedEffectTask::Update(t);assert(attempts&&dispatched.front()==std::make_pair(expected.front().descriptor,expected.front().factory));
        const unsigned first=attempts;E021TimedEffectTask::Update(t);assert(attempts==first);
        for(;half>=0&&!t->task.finished;half-=stride){E021TimedEffectTask::Update(t);assert(!t->faulted);for(unsigned i=0;i<dispatched.size();++i)assert((dispatched[i]==std::pair<u32,u32>{expected[i].descriptor,expected[i].factory}));}
        half=0;E021TimedEffectTask::Update(t);E021TimedEffectTask::Update(t);assert(t->task.finished&&dispatched.size()==208);retire();
    }
    assert(!lagi::e021NativePlayback.hasChildFault(token));assert(lagi::e021NativePlayback.cancel(token)&&lagi::e021NativePlayback.retire(token));
    token=begin();
    logs=0;half=3450;attempts=0;dispatched.clear();rejectAt=12;assert(start(0x06060d3c)==0);half=0;auto* t=e021TimedEffects;E021TimedEffectTask::Update(t);
    assert(t->token.generation==token.generation&&lagi::e021NativePlayback.hasChildFault(token));
    assert(t->faulted&&t->cursor.index==12&&attempts==13&&dispatched.size()==12&&logs==2);
    assert(lastLog.find("factory rejected row=12 half=0")!=std::string::npos);
    for(unsigned i=0;i<100;++i)E021TimedEffectTask::Update(t);
    assert(attempts==13&&logs==2&&!t->task.finished);done=true;E021TimedEffectTask::Update(t);retire();done=false;rejectAt=~0u;
    assert(lagi::e021NativePlayback.retire(token));
    token=begin();half=3450;assert(start(0x06060d3c)==0);done=true;E021TimedEffectTask::Update(e021TimedEffects);
    assert(lagi::e021NativePlayback.hasChildFault(token));retire();done=false;assert(lagi::e021NativePlayback.retire(token));
    token=begin();half=3450;assert(start(0x06060d3c)==0);gCutsceneTask=&otherStream;E021TimedEffectTask::Update(e021TimedEffects);retire();gCutsceneTask=&stream;assert(lagi::e021NativePlayback.hasChildFault(token)&&lagi::e021NativePlayback.retire(token));
    token=begin();assert(start(0x06060d3c)==0);currentResTask=&otherScript;E021TimedEffectTask::Update(e021TimedEffects);retire();currentResTask=&script;assert(lagi::e021NativePlayback.hasChildFault(token)&&lagi::e021NativePlayback.retire(token));
    token=begin();assert(start(0x06060d3c)==0);gCurrentTownOverlay=&foreign;E021TimedEffectTask::Update(e021TimedEffects);retire();gCurrentTownOverlay=&overlay;assert(lagi::e021NativePlayback.hasChildFault(token)&&lagi::e021NativePlayback.retire(token));
    token=begin();assert(start(0x06060d3c)==0);resourceOwner=nullptr;E021TimedEffectTask::Update(e021TimedEffects);retire();resourceOwner=&resource;assert(lagi::e021NativePlayback.hasChildFault(token)&&lagi::e021NativePlayback.retire(token));
    // A valid preparation wait cannot hide faults once playback starts.
    for(int failure=0;failure<3;++failure){
        token=begin();half=3450;streamState.m28.m0=4;streamState.m194=&metadata;
        attempts=0;assert(start(0x06060d3c)==0);auto* task=e021TimedEffects;
        if(failure==0)streamState.m194=nullptr;
        else if(failure==1){E021TimedEffectTask::Update(task);streamState.m28.m0=3;}
        else streamState.m28.m0=1;
        E021TimedEffectTask::Update(task);
        assert(task->faulted&&!attempts&&lagi::e021NativePlayback.hasChildFault(token));
        done=true;E021TimedEffectTask::Update(task);retire();done=false;
        assert(lagi::e021NativePlayback.retire(token));
    }
    for(int failure=0;failure<5;++failure){
        token=begin();half=3450;streamState.m28={4,0};metadata={60,6900};streamState.m194=&metadata;
        attempts=clockReads=logs=0;assert(start(0x06060d3c)==0);auto* task=e021TimedEffects;
        if(failure==0)metadata.mC_frameRate=0;
        else if(failure==1)metadata.m10_totalFrames=6901;
        else if(failure==2)streamState.m28.m84_frameIndex=6901;
        else half=failure==3?-1:0x3fffffff;
        E021TimedEffectTask::Update(task);
        assert(task->faulted&&!attempts&&logs==1&&lagi::e021NativePlayback.hasChildFault(token));
        assert(lastLog.find(failure<3?"metadata rejected":"clock rejected")!=std::string::npos);
        assert(clockReads==unsigned(failure>=3));
        E021TimedEffectTask::Update(task);assert(logs==1&&!attempts);
        done=true;E021TimedEffectTask::Update(task);retire();done=false;
        assert(lagi::e021NativePlayback.retire(token));
    }
    assert(disposers.empty());
}
