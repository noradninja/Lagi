#include "lagi/native_e022_stream.h"
#include "lagi/native_e022_control.h"
#include "lagi/native_e022_overlay.h"
#include "lagi/native_e022_dragon.h"
#include "lagi/native_task_disposal.h"
#include "lagi/native_linked_task_lookup.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/e022_actor_registry.h"
namespace {
struct E022StreamState {
    s_workArea* owner{};
    sMainLogic* logic{};
    sTownOverlay* overlay{};
    sCutsceneTask* task{};
    sStreamingFile* stream{};
    sVdp2StringControl* font{};
    u16* payload{};
    bool natural{},closed{},requested{},fault{},retired{};
} e022Stream;
bool e022StreamChild(const void* parent,const void* area){
    auto* p=lagi::tasks::find_linked_work_area_task(parent);
    auto* t=lagi::tasks::find_linked_work_area_task(area);
    if(!p||p->isFinished()||!t||t->isFinished())return false;
    for(auto* c=p->m4_pSubTask;c;c=c->m0_pNextTask)if(c==t)return true;
    return false;
}
bool e022StreamScene(){
    const auto& s=e022Stream;
    return s.owner&&s.owner==townDebugTask2&&lagi::e021DispatchGate.ownsE022(gModuleManager,s.owner)&&
        e022StreamChild(gModuleManager,s.owner)&&s.overlay==gCurrentTownOverlay&&s.overlay&&
        s.overlay->m_name=="TWN_E022.PRG"&&s.logic==twnMainLogicTask&&e022StreamChild(s.owner,s.logic);
}
bool e022StreamLive(){const auto& s=e022Stream;return e022StreamScene()&&s.task&&s.task==gCutsceneTask&&e022StreamChild(s.logic,s.task)&&s.stream&&s.task->m0==s.stream;}
bool e022FontMatches(){
    const auto& s=e022Stream;
    return s.font&&s.payload&&pVdp2StringControl==s.font&&s.font->m8==s.payload&&
        s.font->m0_index==static_cast<unsigned>(s.stream->m28.m20_vdp2StringIndex+1)&&
        s.font->pPrevious&&!s.font->pNext&&!(s.font->m15&1);
}
bool e022CloseResources(){
    auto& s=e022Stream;
    if(s.closed)return true;
    if(!e022StreamLive())return false;
    auto* stream=s.stream;
    // Validate all identities before mutating any actor slots. The native
    // actor allocator must register type-1 children under the scene tree.
    auto* root=lagi::tasks::find_linked_work_area_task(s.owner);
    for(unsigned i=0;i<stream->mC8_cutsceneEntities.size();++i){
        const auto& e=stream->mC8_cutsceneEntities[i];
        if(!e.m0_compressionType){if(e.m4_pOwner||e.m8_p3dModel)return false;continue;}
        if(i==0){if(e.m0_compressionType!=3||!e.m4_pOwner||!e.m8_p3dModel)return false;}
        else if(i>3||e.m0_compressionType!=1||!e.m4_pOwner||!e.m8_p3dModel||
            !lagi::e022Actors.owns(stream,i,e.m4_pOwner,e.m8_p3dModel)||
            !lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,e.m4_pOwner))return false;
    }
    if((s.font||s.payload)&&!e022FontMatches())return false;
    // The engine-thread stop hook prevents further decoding; no shared stop
    // call is made here (it would rewrite the clock and free borrowed state).
    if(stream->mC8_cutsceneEntities[0].m0_compressionType&&!lagiDetachE022Dragon(stream))return false;
    lagiStopCutscenePCM(stream);
    if(stream->m28.m1C){clearVdp2TextArea();stream->m28.m1C=0;}
    if(s.font){auto* payload=s.payload;unloadFnt();freeHeap(payload);s.font=nullptr;s.payload=nullptr;}
    for(auto& e:stream->mC8_cutsceneEntities){
        if(e.m0_compressionType==1)lagi::tasks::findLinkedWorkArea(root->m4_pSubTask,e.m4_pOwner)->markFinished();
        e={};
    }
    if(stream->m198.m0_gfsHandle.fHandle){GFS_Close(stream->m198.m0_gfsHandle);stream->m198.m0_gfsHandle={};}
    stream->m198.m8_readIsPending=0;stream->m28.m50=0;stream->m28.m0=5;
    s.closed=true;
    if(!lagiRecordE022ControlClose(s.owner,stream))s.fault=true;
    return true;
}
void disposeE022Stream(void* area){
    auto* task=static_cast<sCutsceneTask*>(area);auto& s=e022Stream;
    if(s.task==task){if(!s.closed||!s.requested||lagi::tasks::find_linked_work_area_task(task))s.fault=true;s.task=nullptr;s.stream=nullptr;s.retired=true;}
    task->~sCutsceneTask();s_workArea::operator delete(task);
}
s32 e022OpenStream(s32 arg){
    auto& s=e022Stream;
    if(s.owner||arg!=0x060542a5||!townDebugTask2||!gCurrentTownOverlay||gCutsceneTask||
       !lagi::e021DispatchGate.ownsE022(gModuleManager,townDebugTask2)||!e022StreamChild(gModuleManager,townDebugTask2)||
       gCurrentTownOverlay->m_name!="TWN_E022.PRG"||gCurrentTownOverlay->m_base!=0x06054000||
       gCurrentTownOverlay->m_dataSize!=49208||!gCurrentTownOverlay->m_data||!e022StreamChild(townDebugTask2,twnMainLogicTask))return -1;
    s.owner=townDebugTask2;s.overlay=gCurrentTownOverlay;s.logic=twnMainLogicTask;
    // Native factory runs Init synchronously; retain even a partial task.
    const auto result=createEPKPlayer(arg);s.task=gCutsceneTask;
    if(!s.task){s.fault=true;s.retired=true;return -1;}
    if(!e022StreamChild(s.logic,s.task)){s.fault=true;return -1;}
    lagi::tasks::register_work_area_disposer(s.task,&disposeE022Stream);
    s.stream=s.task->m0;
    if(result||!s.stream||!lagiAttachE022ControlStream(s.owner,s.stream)){s.fault=true;return -1;}
    return 0;
}
s32 e022CloseStream(){
    auto& s=e022Stream;
    if(!e022StreamLive()||s.requested||s.fault||!s.natural){s.fault=true;return -1;}
    if(!e022CloseResources()||s.fault){s.fault=true;return -1;}
    s.requested=true;npcData0.mF4=0;s.task->getTask()->markFinished();return 0;
}
}
void lagiBindE022Stream(lagi::E022ScriptServices& services){services.openStream=&e022OpenStream;services.closeStream=&e022CloseStream;}
bool lagiE022RecordFont(sStreamingFile* stream,u16* payload,int index){
    auto& s=e022Stream;
    if(stream!=s.stream||!e022StreamLive()||s.closed||s.font||s.payload)return false;
    s.font=pVdp2StringControl;s.payload=payload;
    if(!e022FontMatches()||index!=stream->m28.m20_vdp2StringIndex+1){s.fault=true;return false;}return true;
}
bool lagiE022StreamNaturalEnd(sStreamingFile* stream){
    auto& s=e022Stream;
    if(!stream||stream!=s.stream||!e022StreamLive()||s.closed||s.fault||npcData0.mF0)return false;
    if(!stream->m194||stream->m28.m0!=4||stream->m198.m18_fileSize!=3500208||stream->m194->m10_totalFrames!=3890||
       stream->m28.m28!=3500208||stream->m28.m88!=3888||stream->m28.m84_frameIndex!=3890){s.fault=true;return false;}
    s.natural=true;return true;
}
bool lagiE022StopOwnedStream(sStreamingFile* stream){
    auto& s=e022Stream;
    if(!stream||stream!=s.stream)return false;
    if(!s.natural)s.fault=true;
    if(!e022CloseResources())s.fault=true;
    return true;
}
bool lagiQuiesceE022Stream(s_workArea* owner){
    auto& s=e022Stream;
    if(!owner||owner!=s.owner)return false;
    if(s.retired)return !s.task&&!s.stream&&!s.font&&!s.payload;
    if(s.requested)return s.closed&&!s.font&&!s.payload; // wait for actual task unlink, never reopen
    // An owner must quiesce before marking the stream or its ancestors finished.
    if(!e022StreamLive())return false;
    if(!s.requested)s.fault=true;
    if(!e022CloseResources())return false;
    s.requested=true;npcData0.mF4=0;s.task->getTask()->markFinished();return true;
}
bool lagiE022StreamFault(s_workArea* owner){return owner&&owner==e022Stream.owner&&e022Stream.fault;}
bool lagiE022StreamAccepted(s_workArea* owner){
    const auto& s=e022Stream;
    return owner&&owner==s.owner&&s.natural&&s.closed&&s.requested&&!s.fault&&!s.font&&!s.payload;
}
bool lagiE022StreamRetired(s_workArea* owner,bool& fault){
    auto& s=e022Stream;if(!owner||owner!=s.owner||!s.retired||s.task||s.stream||s.font||s.payload||!lagi::e022Actors.empty())return false;
    fault=s.fault||!s.natural||!s.closed||!s.requested;s={};return true;
}

bool lagiE022StreamAcquired(s_workArea* owner){return owner&&e022Stream.owner==owner;}
