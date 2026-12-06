#include "lagi/e021_native_playback.h"
#include "lagi/native_e021_stream_close.h"
#include <cassert>
#include <array>
#include <string>
using u16=unsigned short;using u32=unsigned;
struct s_workArea{};
struct Task{Task* m0_pNextTask{};Task* m4_pSubTask{};s_workArea* work{};bool finished{};s_workArea* getWorkArea(){return work;}void markFinished(){finished=true;}};
#include "lagi/native_linked_task_lookup.h"
static s_workArea town,script,actor,foreign;
static s_workArea* townDebugTask2=&town;
struct Overlay{std::string m_name="TWN_E021.PRG";} overlay;
static Overlay* gCurrentTownOverlay=&overlay;
struct sVdp2StringControl{u32 m0_index{};u16* m8{};unsigned m15{};sVdp2StringControl* pPrevious{};sVdp2StringControl* pNext{};} base,font,other;
static sVdp2StringControl* pVdp2StringControl=&base;
struct GfsHn{void* fHandle{};};
struct sStreamingFile{
    struct{int m0{},m1C{},m20_vdp2StringIndex{};unsigned m50{},m84_frameIndex{};} m28;
    struct{GfsHn m0_gfsHandle;unsigned m8_readIsPending{};} m198;
    struct Entity{int m0_compressionType{};s_workArea* m4_pOwner{};void* model{};};
    std::array<Entity,16> mC8_cutsceneEntities;
} stream,wrong;
struct Cutscene:s_workArea{sStreamingFile* m0{};} cutscene;
static Cutscene* gCutsceneTask=&cutscene;
static Task townTask,scriptTask,streamTask,actorTask,foreignTask;
namespace lagi::tasks{Task* find_linked_work_area_task(const void* area){return findLinkedWorkArea(&townTask,area);}}
static unsigned closes{},stops{},unloads{},frees{},clears{};
static int handle;
static u16 payload[4];
static void GFS_Close(GfsHn h){assert(h.fHandle==&handle);++closes;}
static void lagiStopCutscenePCM(sStreamingFile* s){assert(s==&stream);++stops;}
static void clearVdp2TextArea(){++clears;}
static void unloadFnt(){assert(pVdp2StringControl==&font);pVdp2StringControl=&base;++unloads;}
static void freeHeap(u16* p){assert(p==payload);++frees;}
#include "../src/integration/lagi_e021_stream_close.inc"
int main(){
    using namespace lagi;
    townTask={&foreignTask,&scriptTask,&town,false};scriptTask={&streamTask,&actorTask,&script,false};streamTask={nullptr,nullptr,&cutscene,false};actorTask={nullptr,nullptr,&actor,false};foreignTask={nullptr,nullptr,&foreign,false};
    cutscene.m0=&stream;
    auto begin=[](){auto token=e021NativePlayback.begin(&town);assert(token.owner);return token;};
    // Failed Init without parsed metadata or handle, never touch an unrelated font.
    auto token=begin();assert(!e021NativePlayback.attach(&town,&stream,-1));stream.m28.m0=-1;
    assert(e021StopOwnedStream(&stream)&&stream.m28.m0==5&&!closes&&!unloads&&!frees&&e021NativePlayback.phase()==E021ScenePhase::failed);
    assert(lagiQuiesceE021Cutscene(&town)&&e021NativePlayback.retire(token));
    // Before parsed metadata, a valid mounted handle can exist. Close once,
    // preserve the observed clock, and do not retire unrelated actor owners.
    token=begin();assert(e021NativePlayback.attach(&town,&stream,2));stream.m28={2,0,0,1,17};stream.m198={{&handle},1};
    stream.mC8_cutsceneEntities[0]={1,&actor,nullptr};stream.mC8_cutsceneEntities[1]={1,&foreign,nullptr};
    assert(!e021StopOwnedStream(&wrong));assert(!lagiQuiesceE021Cutscene(&foreign));
    assert(lagiQuiesceE021Cutscene(&town)&&actorTask.finished&&!foreignTask.finished&&closes==1&&stream.m28.m84_frameIndex==17&&stream.m28.m0==5&&!stream.m198.m8_readIsPending);
    assert(e021StopOwnedStream(&stream)&&closes==1&&e021NativePlayback.phase()==E021ScenePhase::cancelled&&e021NativePlayback.retire(token));
    // Normal authored completion owns exactly one font and one payload.
    token=begin();assert(e021NativePlayback.attach(&town,&stream,2));stream.m28={4,1,0,0,6900};stream.m198={{&handle},0};
    font={1,payload,0,&base,nullptr};pVdp2StringControl=&font;
    assert(e021RecordFont(&stream,payload,1)&&!e021RecordFont(&stream,payload,1));
    e021NativePlayback.naturalEnd(&stream,4,5850808,6900,5850808,6898,6900);
    assert(lagiQuiesceE021Cutscene(&town)&&clears==1&&unloads==1&&frees==1&&closes==2&&pVdp2StringControl==&base);
    assert(e021StopOwnedStream(&stream)&&unloads==1&&frees==1&&closes==2&&e021NativePlayback.acceptScript(&town)&&e021NativePlayback.retire(token));
    // Font superseded by a foreign owner: no wrong font free, no completion.
    token=begin();assert(e021NativePlayback.attach(&town,&stream,2));stream.m28={4,0,0,0,6900};stream.m198={{&handle},0};
    pVdp2StringControl=&font;assert(e021RecordFont(&stream,payload,1));pVdp2StringControl=&other;
    e021NativePlayback.naturalEnd(&stream,4,5850808,6900,5850808,6898,6900);
    assert(!lagiQuiesceE021Cutscene(&town)&&!e021StreamRetirementReady()&&e021NativePlayback.phase()==E021ScenePhase::failed&&!e021NativePlayback.acceptScript(&town));
    assert(unloads==1&&frees==1&&closes==3);pVdp2StringControl=&font;
    assert(lagiQuiesceE021Cutscene(&town)&&e021StreamRetirementReady()&&unloads==2&&frees==2&&closes==3&&e021NativePlayback.retire(token));
    // A foreign linked stream cannot be quiesced by this town owner.
    token=begin();townTask.m4_pSubTask=&scriptTask;scriptTask.m0_pNextTask=nullptr;foreignTask.m4_pSubTask=&streamTask;
    assert(!lagiQuiesceE021Cutscene(&town));assert(e021NativePlayback.cancel(token)&&e021NativePlayback.retire(token));
}
