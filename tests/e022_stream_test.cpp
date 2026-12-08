#include "lagi/native_e022_overlay.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <unordered_map>
using s32=std::int32_t;using u16=std::uint16_t;
struct s_task {void* area{};void* getWorkArea(){return area;}s_task* m4_pSubTask{},*m0_pNextTask{};bool finished{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea {s_task task; s_task* getTask(){return &task;}static void* operator new(std::size_t n){return ::operator new(n);}static void operator delete(void* p){::operator delete(p);}};
struct sMainLogic:s_workArea{};
struct Slot{unsigned m0_compressionType{};s_workArea* m4_pOwner{};void* m8_p3dModel{};};
struct sStreamingFile {struct {unsigned m10_totalFrames=3890;} metadata;decltype(metadata)* m194=&metadata;
    struct {int m0=2,m20_vdp2StringIndex=4,m1C{};unsigned m28{},m88{},m84_frameIndex{},m50{};} m28;
    struct {unsigned m18_fileSize=3500208,m8_readIsPending{};struct{void* fHandle{};}m0_gfsHandle;}m198;
    std::array<Slot,16> mC8_cutsceneEntities{};
};
struct sCutsceneTask:s_workArea{sStreamingFile* m0{};};
struct sTownOverlay{std::string m_name="TWN_E022.PRG";unsigned m_base=0x6054000,m_dataSize=49208;const unsigned char* m_data{};};
static unsigned char raw;static sTownOverlay overlay{"TWN_E022.PRG",0x6054000,49208,&raw};static auto* gCurrentTownOverlay=&overlay;
static s_workArea manager,owner,dragon,actor,foreign;static auto* gModuleManager=&manager;static auto* townDebugTask2=&owner;
static sMainLogic logic;static auto* twnMainLogicTask=&logic;
static sCutsceneTask* gCutsceneTask{};static sStreamingFile stream,otherStream;
static struct {int mF0{},mF4{};} npcData0;
struct sVdp2StringControl{unsigned m0_index{};u16* m8{};sVdp2StringControl* pPrevious{},*pNext{};unsigned m15{};};
static u16 payload[4];static sVdp2StringControl base,font;static auto* pVdp2StringControl=&base;
static unsigned stops{},clears{},unloads{},frees{},closes{},records{};static bool detachOK=true,attachOK=true;
static std::unordered_map<const void*,s_task*> linked;static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks{
s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* p,WorkAreaDisposer d){assert(disposers.emplace(p,d).second);}
}
static void attach(s_workArea* a,s_workArea* parent=nullptr){linked[a]=&a->task;a->task={};a->task.area=a;if(parent){a->task.m0_pNextTask=parent->task.m4_pSubTask;parent->task.m4_pSubTask=&a->task;}}
static s32 createEPKPlayer(s32 arg){assert(arg==0x60542a5);gCutsceneTask=new sCutsceneTask;attach(gCutsceneTask,&logic);gCutsceneTask->m0=&stream;npcData0.mF4=1;return 0;}
bool lagiAttachE022ControlStream(s_workArea* p,sStreamingFile* s){assert(p==&owner&&s==&stream);return attachOK;}
bool lagiRecordE022ControlClose(s_workArea* p,sStreamingFile* s){assert(p==&owner&&s==&stream&&s->m28.m0==5&&!s->m198.m0_gfsHandle.fHandle&&!s->m198.m8_readIsPending);for(auto& e:s->mC8_cutsceneEntities)assert(!e.m0_compressionType&&!e.m4_pOwner&&!e.m8_p3dModel);++records;return true;}
bool lagiDetachE022Dragon(sStreamingFile* s){assert(s==&stream);if(!detachOK)return false;s->mC8_cutsceneEntities[0]={};dragon.task.markFinished();return true;}
static void lagiStopCutscenePCM(sStreamingFile* s){assert(s==&stream);++stops;}
static void clearVdp2TextArea(){++clears;}
static void unloadFnt(){assert(pVdp2StringControl==&font);pVdp2StringControl=&base;++unloads;}
static void freeHeap(u16* p){assert(p==payload);++frees;}
static void GFS_Close(decltype(stream.m198.m0_gfsHandle) h){assert(h.fHandle==&raw);++closes;}
#include "../src/integration/lagi_e022_stream.inc"
static void reset(){e022Stream={};linked.clear();attach(&manager);attach(&owner,&manager);attach(&logic,&owner);attach(&actor,&owner);attach(&dragon,&owner);attach(&foreign,&manager);stream={};stream.m194=&stream.metadata;gCutsceneTask=nullptr;npcData0={};pVdp2StringControl=&base;stops=clears=unloads=frees=closes=records=0;detachOK=attachOK=true;}
static void dispose(){auto* t=gCutsceneTask;assert(t&&t->task.finished);assert(lagiE022StopOwnedStream(t->m0));logic.task.m4_pSubTask=nullptr;linked.erase(t);auto d=disposers.at(t);disposers.erase(t);gCutsceneTask=nullptr;d(t);}
static void endpoint(){stream.m28.m0=4;stream.m28.m28=3500208;stream.m28.m88=3888;stream.m28.m84_frameIndex=3890;}
int main(){reset();lagi::E022ScriptServices s;lagiBindE022Stream(s);assert(s.openStream(0x60542a5)==-1);auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    auto begin=[&]{reset();assert(s.openStream(0)==-1);assert(s.openStream(0x60542a5)==0);assert(s.openStream(0x60542a5)==-1);};
    begin();stream.mC8_cutsceneEntities[0]={3,&dragon,&raw};stream.mC8_cutsceneEntities[1]={1,&actor,&raw};assert(lagi::e022Actors.publish(&stream,1,&actor,&raw));stream.m198.m0_gfsHandle.fHandle=&raw;stream.m28.m1C=1;font={5,payload,&base,nullptr,0};pVdp2StringControl=&font;assert(lagiE022RecordFont(&stream,payload,5));endpoint();assert(!lagiE022StreamNaturalEnd(&otherStream));assert(lagiE022StreamNaturalEnd(&stream));assert(lagiE022StopOwnedStream(&stream));assert(stops==1&&clears==1&&unloads==1&&frees==1&&closes==1&&records==1&&dragon.task.finished&&actor.task.finished);assert(stream.m28.m84_frameIndex==3890&&!gCutsceneTask->task.finished);assert(s.closeStream()==0);bool fault=true;assert(!lagiE022StreamRetired(&owner,fault));dispose();assert(!lagiE022StreamRetired(&owner,fault));assert(lagi::e022Actors.forget(&actor));assert(lagiE022StreamRetired(&owner,fault)&&!fault&&stops==1);
    begin();endpoint();stream.m28.m88=3886;assert(!lagiE022StreamNaturalEnd(&stream)&&lagiE022StreamFault(&owner));assert(lagiE022StopOwnedStream(&stream)&&s.closeStream()==-1);assert(lagiQuiesceE022Stream(&owner));dispose();assert(lagiE022StreamRetired(&owner,fault)&&fault);
    begin();endpoint();stream.mC8_cutsceneEntities[1]={1,&foreign,&raw};assert(lagiE022StreamNaturalEnd(&stream));assert(lagiE022StopOwnedStream(&stream)&&lagiE022StreamFault(&owner)&&stops==0&&!foreign.task.finished);stream.mC8_cutsceneEntities[1]={};assert(lagiE022StopOwnedStream(&stream));assert(lagiQuiesceE022Stream(&owner));dispose();assert(lagiE022StreamRetired(&owner,fault)&&fault);
    begin();endpoint();stream.mC8_cutsceneEntities[0]={3,&dragon,&raw};detachOK=false;assert(lagiE022StreamNaturalEnd(&stream));assert(lagiE022StopOwnedStream(&stream)&&lagiE022StreamFault(&owner)&&stops==0);detachOK=true;assert(lagiE022StopOwnedStream(&stream));assert(lagiQuiesceE022Stream(&owner));dispose();assert(lagiE022StreamRetired(&owner,fault)&&fault);
    begin();endpoint();npcData0.mF0=1;assert(!lagiE022StreamNaturalEnd(&stream));assert(lagiE022StopOwnedStream(&stream)&&lagiE022StreamFault(&owner));assert(lagiQuiesceE022Stream(&owner));dispose();assert(lagiE022StreamRetired(&owner,fault)&&fault);
    begin();endpoint();font={5,payload,&base,nullptr,0};pVdp2StringControl=&font;assert(lagiE022RecordFont(&stream,payload,5));pVdp2StringControl=&base;assert(lagiE022StreamNaturalEnd(&stream));assert(!lagiQuiesceE022Stream(&owner)&&unloads==0&&frees==0);pVdp2StringControl=&font;assert(lagiQuiesceE022Stream(&owner));dispose();assert(lagiE022StreamRetired(&owner,fault)&&fault&&unloads==1&&frees==1);
    assert(disposers.empty());std::cout<<"E022 stream open, natural-end and closure lifecycle: PASS\n";
}
