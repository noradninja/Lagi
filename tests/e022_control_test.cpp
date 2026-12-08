#include "lagi/native_e022_overlay.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
#include <unordered_map>
using s32=std::int32_t;
struct s_task {s_task* m4_pSubTask{},*m0_pNextTask{};bool finished{};bool isFinished(){return finished;}};
struct s_workArea {s_task task;};
struct sMainLogic:s_workArea {void(*m_UpdateMethod)(sMainLogic*){};void(*m_DrawMethod)(sMainLogic*){};};
static void update(sMainLogic*){}static void draw(sMainLogic*){}static void foreignDraw(sMainLogic*){}
struct Slot{unsigned m0_compressionType{};void* m4_pOwner{};void* m8_p3dModel{};};
struct sStreamingFile {struct {unsigned mC_frameRate=60,m10_totalFrames=3890;} metadata;decltype(metadata)* m194=&metadata;
    struct {int m0=2,m4{};unsigned m84_frameIndex{};} m28;
    struct {unsigned m18_fileSize=3500208,m8_readIsPending{};struct{void* fHandle{};}m0_gfsHandle;}m198;
    std::array<Slot,16> mC8_cutsceneEntities;
};
struct sCutsceneTask:s_workArea{sStreamingFile* m0{};};
struct sTownOverlay{std::string m_name="TWN_E022.PRG";unsigned m_base=0x6054000,m_dataSize=49208;const std::uint8_t* m_data{};};
static sTownOverlay overlay;static auto* gCurrentTownOverlay=&overlay;
static s_workArea manager,owner,foreign;static auto* gModuleManager=&manager;static auto* townDebugTask2=&owner;
static sMainLogic logic;static auto* twnMainLogicTask=&logic;
static sCutsceneTask task;static sCutsceneTask* gCutsceneTask=&task;static sStreamingFile stream,otherStream;
static struct {int mF0{};} npcData0;
static struct {std::uint8_t m_4D{},m_4C{};} g_fadeControls;
static struct {struct {unsigned m112_CLOFSL=0x10;} m20_registers[2];bool m_isDirty{};} vdp2Controls;
static bool dragonReady=true;static int starts{},doneReads{},remainingReads{};
static s32 townStartCutscenePlayback(){++starts;stream.m28.m4=1;return 0;}
static s32 townIsCutsceneDone(){++doneReads;return stream.m28.m0==5;}
static s32 townGetCutsceneHalfPosition(){++remainingReads;return stream.m28.m0==2||stream.m28.m0==3?0x3fffffff:int(3890-stream.m28.m84_frameIndex)/2;}
bool lagiE022DragonCanDecode(sStreamingFile* s,std::size_t payload){return s==&stream&&payload==384&&dragonReady;}
static std::unordered_map<const void*,s_task*> linked;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}}
static void attach(s_workArea* a,s_workArea* parent=nullptr){linked[a]=&a->task;a->task={};if(parent){a->task.m0_pNextTask=parent->task.m4_pSubTask;parent->task.m4_pSubTask=&a->task;}}
#include "../src/integration/lagi_e022_control.inc"
static void reset(){e022Controls={};linked.clear();attach(&manager);attach(&owner,&manager);attach(&foreign,&manager);attach(&logic,&owner);attach(&task,&logic);logic.m_UpdateMethod=update;logic.m_DrawMethod=draw;task.m0=&stream;stream={};stream.m194=&stream.metadata;gCutsceneTask=&task;gCurrentTownOverlay=&overlay;npcData0.mF0=0;g_fadeControls={};vdp2Controls={};dragonReady=true;starts=doneReads=remainingReads=0;}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<std::uint8_t> p{std::istreambuf_iterator<char>(f),{}};assert(p.size()==49208);overlay.m_data=p.data();
    auto word=[&](unsigned at){return unsigned(p.at(at))*256+p.at(at+1);};
    auto lng=[&](unsigned at){return (std::uint32_t(word(at))<<16)|word(at+2);};
    // Verify original signed fade compare, both CLOFSL offsets and callback pair.
    assert(word(0x442a)==0x3323&&word(0x4432)==0x0545&&word(0x4436)==0x0545&&word(0x4440)==0x0232&&word(0x4442)==0x0112);
    assert(word(0x29b2)==0x75e8&&word(0x29b4)==0x1562&&word(0x29b8)==0x1563);
    assert(lng(0x2a20)==0x06054cfa&&lng(0x2a24)==0x060563f4);
    reset();assert(!lagiBeginE022Controls(&owner,&overlay));auto& g=lagi::e021DispatchGate;
    assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    lagi::E022ScriptServices s;lagiBindE022Controls(s);assert(!s.openStream&&!s.closeStream);
    auto begin=[&]{reset();assert(!lagiBeginE022Controls(&foreign,&overlay));assert(lagiBeginE022Controls(&owner,&overlay));assert(!lagiAttachE022ControlStream(&owner,&otherStream));assert(lagiAttachE022ControlStream(&owner,&stream));};
    begin();g_fadeControls.m_4D=0x80;g_fadeControls.m_4C=0x7f;assert(s.configureStream(0)==0&&!vdp2Controls.m_isDirty&&vdp2Controls.m20_registers[0].m112_CLOFSL==0x10);
    assert(s.startStream()==0&&starts==1);assert(s.suspendMainLogic()==0&&!logic.m_UpdateMethod&&!logic.m_DrawMethod);
    assert(s.streamRemaining()==0x3fffffff);stream.m28.m0=4;stream.m28.m84_frameIndex=3830;assert(s.streamRemaining()==30&&s.streamDone()==0);
    stream.m28.m0=5;stream.m28.m84_frameIndex=3890;assert(s.streamDone()==1);
    stream.mC8_cutsceneEntities[0].m0_compressionType=3;assert(!lagiRecordE022ControlClose(&owner,&stream));stream.mC8_cutsceneEntities[0]={};
    stream.m198.m8_readIsPending=1;assert(!lagiRecordE022ControlClose(&owner,&stream));stream.m198.m8_readIsPending=0;
    assert(lagiRecordE022ControlClose(&owner,&stream));gCutsceneTask=nullptr;assert(s.restoreMainLogic()==0&&logic.m_UpdateMethod==update&&logic.m_DrawMethod==draw&&!lagiE022ControlFault(&owner));
    begin();g_fadeControls.m_4D=0;g_fadeControls.m_4C=0xff;assert(s.configureStream(0)==0&&vdp2Controls.m_isDirty&&!vdp2Controls.m20_registers[0].m112_CLOFSL&&!vdp2Controls.m20_registers[1].m112_CLOFSL);dragonReady=false;assert(s.startStream()==-1&&starts==0&&lagiE022ControlFault(&owner));
    begin();assert(s.configureStream(0)==0&&s.startStream()==0);logic.m_DrawMethod=foreignDraw;assert(s.suspendMainLogic()==-1&&logic.m_DrawMethod==foreignDraw);
    begin();assert(s.configureStream(0)==0&&s.startStream()==0&&s.suspendMainLogic()==0);assert(s.restoreMainLogic()==-1&&!logic.m_DrawMethod);
    begin();assert(s.configureStream(0)==0&&s.startStream()==0);stream.m28.m0=4;stream.m194=nullptr;assert(s.streamRemaining()==-1&&!remainingReads&&lagiE022ControlFault(&owner));
    begin();assert(s.configureStream(0)==0&&s.startStream()==0);npcData0.mF0=1;assert(s.streamDone()==-1&&!doneReads&&lagiE022ControlFault(&owner));
    begin();assert(s.configureStream(0)==0&&s.startStream()==0);task.task.finished=true;gCutsceneTask=nullptr;assert(s.streamDone()==-1&&!doneReads&&lagiE022ControlFault(&owner));
    std::cout<<"E022 stream controls and main-logic callbacks: PASS\n";
}
