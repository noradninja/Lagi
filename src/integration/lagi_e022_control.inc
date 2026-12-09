#include "lagi/native_e022_control.h"
#include "lagi/native_e022_overlay.h"
#include "lagi/native_e022_dragon.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e021_dispatch_gate.h"
#include <cstdint>
namespace {
struct E022Controls {
    s_workArea* owner{};
    sTownOverlay* overlay{};
    sMainLogic* logic{};
    decltype(sMainLogic::m_UpdateMethod) update{};
    decltype(sMainLogic::m_DrawMethod) draw{};
    sCutsceneTask* task{};
    sStreamingFile* stream{};
    bool configured{},started{},suspended{},closed{},restored{},fault{};
} e022Controls;
bool e022ControlChild(const void* parent,const void* area,bool finished=false){
    auto* p=lagi::tasks::find_linked_work_area_task(parent);auto* t=lagi::tasks::find_linked_work_area_task(area);
    if(!p||p->isFinished()||!t||(!finished&&t->isFinished()))return false;
    for(auto* c=p->m4_pSubTask;c;c=c->m0_pNextTask)if(c==t)return true;
    return false;
}
bool e022ControlScene(){
    const auto& c=e022Controls;
    return c.owner&&c.owner==townDebugTask2&&lagi::e021DispatchGate.ownsE022(gModuleManager,c.owner)&&
        e022ControlChild(gModuleManager,c.owner)&&c.overlay&&c.overlay==gCurrentTownOverlay&&
        c.overlay->m_name=="TWN_E022.PRG"&&c.overlay->m_base==0x06054000&&c.overlay->m_dataSize==49208&&c.overlay->m_data&&
        c.logic&&c.logic==twnMainLogicTask&&e022ControlChild(c.owner,c.logic);
}
s32 e022ControlReject(){if(e022Controls.owner&&e022Controls.owner==townDebugTask2)e022Controls.fault=true;return -1;}
bool e022ControlStream(bool finished=false){
    const auto& c=e022Controls;
    return e022ControlScene()&&!c.fault&&!c.closed&&c.task&&c.task==gCutsceneTask&&c.stream&&
        e022ControlChild(c.logic,c.task,finished)&&c.task->m0==c.stream;
}
bool e022ControlMetadata(){
    const auto* m=e022Controls.stream->m194;
    return m&&m->mC_frameRate==60&&m->m10_totalFrames==3890&&e022Controls.stream->m28.m84_frameIndex<=3890;
}
s32 e022ConfigureStream(s32 value){
    auto& c=e022Controls;
    if(value!=0||!e022ControlStream()||c.configured||c.started)return e022ControlReject();
    // Original 06058420 writes CLOFSL, not an EPK configuration field.
    if(static_cast<std::int8_t>(g_fadeControls.m_4D)>=static_cast<std::int8_t>(g_fadeControls.m_4C)){
        vdp2Controls.m20_registers[0].m112_CLOFSL=0;
        vdp2Controls.m20_registers[1].m112_CLOFSL=0;vdp2Controls.m_isDirty=true;
    }
    c.configured=true;return 0;
}
s32 e022StartStream(){
    auto& c=e022Controls;
    if(!e022ControlStream()||!c.configured||c.started||npcData0.mF0||
       (c.stream->m28.m0!=2&&c.stream->m28.m0!=3)||!lagiE022DragonCanDecode(c.stream,384))return e022ControlReject();
    if(townStartCutscenePlayback()!=0||c.stream->m28.m4!=1)return e022ControlReject();
    c.started=true;return 0;
}
s32 e022SuspendMainLogic(){
    auto& c=e022Controls;
    if(!e022ControlStream()||!c.started||c.suspended||c.restored||
       c.logic->m_UpdateMethod!=c.update||c.logic->m_DrawMethod!=c.draw)return e022ControlReject();
    c.logic->m_UpdateMethod=nullptr;c.logic->m_DrawMethod=nullptr;c.suspended=true;return 0;
}
s32 e022StreamDone(){
    const auto& c=e022Controls;
    if(!e022ControlScene()||c.fault||!c.started||npcData0.mF0)return e022ControlReject();
    if(c.closed)return 1;
    if(!e022ControlStream(true))return e022ControlReject();
    const int state=c.stream->m28.m0;
    if(state<1||state>5)return e022ControlReject();
    return townIsCutsceneDone();
}
s32 e022StreamRemaining(){
    const auto& c=e022Controls;
    if(!e022ControlScene()||c.fault||!c.started||npcData0.mF0)return e022ControlReject();
    if(c.closed)return 0;
    if(!e022ControlStream(true))return e022ControlReject();
    const int state=c.stream->m28.m0;
    if(state<1||state>5||((state==1||state>=4)&&!e022ControlMetadata()))return e022ControlReject();
    return townGetCutsceneHalfPosition();
}
s32 e022RestoreMainLogic(){
    auto& c=e022Controls;
    if(!e022ControlScene()||c.fault||!c.closed||!c.suspended||c.restored||
       c.logic->m_UpdateMethod||c.logic->m_DrawMethod)return e022ControlReject();
    // Restore the E022 creator's actual authored pair, not E021's pair.
    c.logic->m_UpdateMethod=c.update;c.logic->m_DrawMethod=c.draw;c.restored=true;return 0;
}
}
bool lagiBeginE022Controls(s_workArea* owner,sTownOverlay* overlay){
    if(e022Controls.owner||!owner||!overlay||!twnMainLogicTask||!e022ControlChild(owner,twnMainLogicTask)||
       !twnMainLogicTask->m_UpdateMethod||!twnMainLogicTask->m_DrawMethod)return false;
    e022Controls.owner=owner;e022Controls.overlay=overlay;e022Controls.logic=twnMainLogicTask;
    if(!e022ControlScene()){e022Controls={};return false;}
    e022Controls.update=twnMainLogicTask->m_UpdateMethod;e022Controls.draw=twnMainLogicTask->m_DrawMethod;return true;
}
bool lagiAttachE022ControlStream(s_workArea* owner,sStreamingFile* stream){
    auto& c=e022Controls;
    if(!e022ControlScene()||c.fault||owner!=c.owner||c.stream||c.closed||!stream||!gCutsceneTask||
       !e022ControlChild(c.logic,gCutsceneTask)||gCutsceneTask->m0!=stream||stream->m28.m0!=2||stream->m198.m18_fileSize!=3500208)return false;
    c.task=gCutsceneTask;c.stream=stream;return true;
}
bool lagiRecordE022ControlClose(s_workArea* owner,sStreamingFile* stream){
    auto& c=e022Controls;
    if(!e022ControlScene()||owner!=c.owner||!stream||stream!=c.stream||c.closed||
       !e022ControlChild(c.logic,c.task,true)||c.task->m0!=stream||stream->m28.m0!=5||
       stream->m198.m0_gfsHandle.fHandle||stream->m198.m8_readIsPending)return false;
    for(const auto& e:stream->mC8_cutsceneEntities)if(e.m0_compressionType||e.m4_pOwner||e.m8_p3dModel)return false;
    c.closed=true;c.task=nullptr;c.stream=nullptr;return true;
}
bool lagiE022ControlFault(s_workArea* owner){return !owner||owner!=e022Controls.owner||e022Controls.fault||!e022ControlScene();}
bool lagiE022ControlComplete(s_workArea* owner){
    const auto& c=e022Controls;
    return owner&&owner==c.owner&&e022ControlScene()&&!c.fault&&c.configured&&c.started&&c.suspended&&c.closed&&c.restored&&
        !c.task&&!c.stream&&c.logic->m_UpdateMethod==c.update&&c.logic->m_DrawMethod==c.draw;
}
void lagiBindE022Controls(lagi::E022ScriptServices& s){
    s.configureStream=&e022ConfigureStream;s.startStream=&e022StartStream;s.suspendMainLogic=&e022SuspendMainLogic;
    s.streamDone=&e022StreamDone;s.streamRemaining=&e022StreamRemaining;s.restoreMainLogic=&e022RestoreMainLogic;
}

bool lagiE022ControlAcquired(s_workArea* owner){return owner&&e022Controls.owner==owner;}

bool lagiE022ControlRetired(s_workArea* owner,bool& fault){
    auto& c=e022Controls;
    if(!owner||owner!=c.owner||lagi::tasks::find_linked_work_area_task(c.logic))return false;
    if(c.task&&lagi::tasks::find_linked_work_area_task(c.task))return false;
    fault=c.fault||!c.configured||!c.started||!c.suspended||!c.closed||!c.restored||c.task||c.stream;
    c={};return true;
}
