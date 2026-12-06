// Execute the native entry adapter with controlled native services; no
// scheduler or allocator emulation is claimed. Original entry data is read
// separately from the supplied PRG.
#include "lagi/native_e021_entry.h"
#include "lagi/e021_native_playback.h"
#include "lagi/e021_town_grid.h"
#include <cassert>
#include <string>
#include <vector>
#include <fstream>
#include <iterator>
using s32=int;
using Stage=lagi::E021EntryStage;
struct s_workArea{bool linked{};};
struct townDebugTask2Function:s_workArea{} owner,foreign;
struct sTownOverlay{std::string m_name;std::vector<int> mTownSetups;unsigned getSaturnPtr(unsigned a){return a;}} scene{"TWN_E021.PRG",{2}},previous{"TWN_RUIN.PRG",{0}};
struct s_dramAllocator{} oldDram,newDram;
struct s_vdp1Allocator{} oldVdp1,newVdp1;
struct Bundle{int bytes{};void* getRawBuffer(){return &bytes;}} bundle;
struct npcFileDeleter:s_workArea{Bundle* m0_fileBundle{};void* m4_vd1Allocation{};} slot4;
struct Entry{std::string mFileName;int m4_fileSize{},m8_refcount{};npcFileDeleter* mC_fileBundle{};};
static std::vector<Entry> dramAllocatorEnd;
static s_dramAllocator* dramAllocatorHead=&oldDram;
static s_vdp1Allocator* vdp1AllocatorHead=&oldVdp1;
static sTownOverlay* gCurrentTownOverlay=&previous;
static townDebugTask2Function* townDebugTask2=&owner;
static s_workArea script,bg,mainLogic,camera;
static s_workArea *currentResTask{},*twnMainLogicTask{},*cameraTaskPtr{};
static unsigned char townBuffer[0xb0000];
static struct {struct {int m10_nearClipDistance{},m30_oneOverNearClip{},m14_farClipDistance{},m38_oneOverFarClip{},m34_oneOverFarClip256{};} m405C;} graphicEngineStatus;
static std::vector<Stage> calls;
static Stage failure=Stage::Count;
static bool admission=true;
static unsigned prepares{};
static bool e021Linked(const s_workArea* a){return a&&a->linked;}
static sTownOverlay* lagiPrepareE021TownOverlay(){++prepares;return admission?&scene:nullptr;}
static void call(Stage s){calls.push_back(s);assert(gCurrentTownOverlay==&scene);}
static bool lagiPrepareE021StartupAudio(s_workArea* p,sTownOverlay* o){assert(p==&owner&&o==&scene&&lagi::e021NativePlayback.tokenForOwner(p).owner==p);call(Stage::Audio);return failure!=Stage::Audio;}
static int FP_Div(int a,int b){if(a==0x10000){call(Stage::Clip);assert(b==0x800);}else assert(a==0x8000&&b==0x400000);return int((static_cast<long long>(a)<<16)/b);}
static void initDramAllocator(s_workArea* p,unsigned char* b,unsigned n,const char** names){assert(p==&owner&&b==townBuffer&&n==0xb0000);call(Stage::Dram);dramAllocatorHead=&newDram;dramAllocatorEnd.clear();for(unsigned i=0;i<5;++i){assert(std::string(names[i])==lagi::e021DramNames[i]);dramAllocatorEnd.push_back({names[i],int(lagi::e021DramSizes[i]),0,nullptr});}assert(!names[5]);if(failure==Stage::Dram)--dramAllocatorEnd[4].m4_fileSize;}
static void initVdp1Ram(s_workArea* p,unsigned a,unsigned n){assert(p==&owner&&a==0x25c18800&&n==0x63800);call(Stage::Vdp1);if(failure!=Stage::Vdp1)vdp1AllocatorHead=&newVdp1;}
static void registerNpcs(const std::vector<int>& s,unsigned ea,unsigned arg){assert(&s==&scene.mTownSetups&&ea==0x6054174&&arg==7);call(Stage::Register);}
static void startScriptTask(s_workArea* p){assert(p==&owner);call(Stage::Script);currentResTask=&script;script.linked=failure!=Stage::Script;}
static s_workArea* lagiCreateE021Background(s_workArea* p,sTownOverlay* o){assert(p==&owner&&o==&scene);call(Stage::Background);bg.linked=failure!=Stage::Background;return bg.linked?&bg:nullptr;}
static s_workArea* startMainLogic(s_workArea* p){assert(p==&owner);call(Stage::MainLogic);twnMainLogicTask=&mainLogic;mainLogic.linked=failure!=Stage::MainLogic;return &mainLogic;}
static void initVDP1Projection(unsigned fov,unsigned mode){assert(fov==0x1c71c71&&!mode);call(Stage::Projection);}
static s_workArea* lagiCreateE021Camera(s_workArea* p,sTownOverlay* o){assert(p==&owner&&o==&scene);call(Stage::Camera);cameraTaskPtr=&camera;camera.linked=failure!=Stage::Camera;return &camera;}
static npcFileDeleter* allocateNPC(s_workArea* p,int i){assert(p==&owner&&i==4);call(Stage::Slot4);slot4.linked=true;slot4.m0_fileBundle=failure==Stage::Slot4?nullptr:&bundle;dramAllocatorEnd[4].mC_fileBundle=&slot4;dramAllocatorEnd[4].m8_refcount=1;return &slot4;}
#include "../src/integration/lagi_e021_entry.inc"
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> prg(std::istreambuf_iterator<char>(f),{});
    auto w=[&](unsigned a){auto i=a-0x6054000;return unsigned(prg.at(i))*256+prg.at(i+1);};
    auto l=[&](unsigned a){return (w(a)<<16)|w(a+2);};
    assert(w(0x60540f2)==0x800&&l(0x605411c)==0x400000&&l(0x6054120)==0x8000);
    assert(l(0x6054124)==0x605e55c&&l(0x6054128)==0xb0000&&l(0x605412c)==0x250000);
    assert(l(0x6054130)==0x60314e2&&l(0x6054134)==0x63800&&l(0x6054138)==0x25c18800&&l(0x605413c)==0x60316e8);
    assert(l(0x6054140)==0x6054174&&l(0x6054144)==0x605e7bc&&l(0x6054148)==0x600cbfc&&l(0x605414c)==0x603050a);
    assert(l(0x6054150)==0x6054c12&&l(0x6054154)==0x6055560&&l(0x6054158)==0x1c71c71&&l(0x605415c)==0x6057478&&w(0x60540c2)==0xe504);
    owner.linked=true;foreign.linked=true;lagi::E021TownEntry rejected;
    assert(!lagiAssembleE021TownEntry(&foreign,7,rejected)&&!prepares);
    admission=false;assert(!lagiAssembleE021TownEntry(&owner,7,rejected)&&prepares==1&&!rejected.token.owner&&gCurrentTownOverlay==&previous);admission=true;
    for(auto fail:{Stage::Audio,Stage::Dram,Stage::Vdp1,Stage::Script,Stage::Background,Stage::MainLogic,Stage::Camera,Stage::Slot4,Stage::Count}){
        failure=fail;calls.clear();lagi::E021TownEntry state;
        const auto ok=lagiAssembleE021TownEntry(&owner,7,state);assert(ok==(fail==Stage::Count)&&state.assembled()==ok);
        const unsigned n=ok?unsigned(Stage::Count):unsigned(fail)+1;
        assert(calls.size()==n&&state.attempted==(1u<<n)-1&&state.completed==(1u<<(ok?n:n-1))-1);
        for(unsigned i=0;i<n;++i)assert(unsigned(calls[i])==i);
        assert(state.token.owner==&owner&&state.overlay==&scene&&state.previousOverlay==&previous&&state.previousDram==&oldDram&&state.previousVdp1==&oldVdp1);
        assert(!lagiAssembleE021TownEntry(&owner,7,state));
        if(ok){assert(state.slot4==&slot4&&dramAllocatorEnd[2].m8_refcount==0&&dramAllocatorEnd[2].mC_fileBundle==nullptr);assert(lagi::e021NativePlayback.cancel(state.token));}
        else assert(lagi::e021NativePlayback.phase()==lagi::E021ScenePhase::failed);
        // Controlled fixture teardown only; production owner teardown is next.
        assert(lagi::e021NativePlayback.retire(state.token));gCurrentTownOverlay=&previous;dramAllocatorHead=&oldDram;vdp1AllocatorHead=&oldVdp1;
        script.linked=bg.linked=mainLogic.linked=camera.linked=slot4.linked=false;
    }
}
