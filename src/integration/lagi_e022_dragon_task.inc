#include "lagi/native_e022_dragon.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e021_dispatch_gate.h"
#include "lagi/e022_dragon_services.h"
namespace {
struct E022DragonTask;
struct E022DragonState {
    s_workArea* owner{};
    s_workArea* resource{};
    s_workArea* mainLogic{};
    sCutsceneTask* streamTask{};
    sStreamingFile* stream{};
    s_dragonState* dragon{};
    sTownOverlay* overlay{};
    E022DragonTask* child{};
    bool fault{},detached{},deleted{},retired{};
} e022Dragon;
bool e022DragonLinked(const void* area){
    auto* t=lagi::tasks::find_linked_work_area_task(area);return t&&!t->isFinished();
}
bool e022DragonDirect(const void* parent,const void* area){
    auto* p=lagi::tasks::find_linked_work_area_task(parent);
    auto* t=lagi::tasks::find_linked_work_area_task(area);
    if(!p||p->isFinished()||!t||t->isFinished())return false;
    for(auto* c=p->m4_pSubTask;c;c=c->m0_pNextTask)if(c==t)return true;
    return false;
}
bool e022DragonScene(s_workArea* owner,sTownOverlay* overlay){
    return owner&&owner==townDebugTask2&&overlay&&overlay==gCurrentTownOverlay&&
        overlay->m_name=="TWN_E022.PRG"&&overlay->m_base==0x06054000&&overlay->m_dataSize==49208&&overlay->m_data&&
        lagi::e021DispatchGate.ownsE022(gModuleManager,owner)&&e022DragonDirect(gModuleManager,owner);
}
bool e022DragonStreamLive(){
    return e022Dragon.streamTask&&gCutsceneTask==e022Dragon.streamTask&&
        e022DragonDirect(e022Dragon.owner,e022Dragon.mainLogic)&&
        e022DragonDirect(e022Dragon.mainLogic,e022Dragon.streamTask)&&
        e022Dragon.streamTask->m0==e022Dragon.stream;
}
bool e022DragonModelLive(){return e022Dragon.dragon&&gDragonState==e022Dragon.dragon&&e022DragonLinked(gDragonState);}
struct E022DragonTask final:s_workAreaTemplate<E022DragonTask> {
    lagi::E022DragonCueState cueState;
    static bool live(E022DragonTask* self){
        if(e022Dragon.child==self&&!e022Dragon.fault&&!e022Dragon.detached&&
           e022DragonScene(e022Dragon.owner,e022Dragon.overlay)&&
           currentResTask==e022Dragon.resource&&e022DragonDirect(e022Dragon.owner,e022Dragon.resource)&&
           e022DragonDirect(e022Dragon.resource,self)&&e022DragonStreamLive()&&e022DragonModelLive()&&
           npcData0.m70_npcPointerArray[8].workArea==self&&
           lagi::e022DragonSlotOwned(e022Dragon.stream->mC8_cutsceneEntities[0],self,&gDragonState->m28_dragon3dModel))return true;
        if(!e022Dragon.detached)e022Dragon.fault=true;
        return false;
    }
    static void Update(E022DragonTask* self){
        if(!live(self))return;
        lagi::E022DragonCue cue;
        if(!lagi::readE022DragonCue(e022Dragon.overlay->m_data,e022Dragon.overlay->m_dataSize,gDragonState->mC_dragonType,cue)||
           !lagi::e022UpdateDragonCue(gDragonState->m28_dragon3dModel,cue,self->cueState,[](int sound){playSystemSoundEffect(sound);}))e022Dragon.fault=true;
    }
    static void Draw(E022DragonTask* self){
        if(!live(self))return;
        auto* d=gDragonState;
        // Original position/rotation globals initially contain zero. The
        // owner must verify their writers before activating this adapter.
        sVec3_FP position{0,0,0},rotation{0,0,0};
        if(!lagi::e022DrawDragon(d->m28_dragon3dModel,
            [](auto* m){initMatrixToIdentity(m);},[](const auto& v,auto* m){translateMatrix(v,m);},
            [](const auto* v,auto* m){rotateMatrixZYX(v,m);},[&](auto* m){
                submitModelAndShadowModelToRendering(m,d->m14_modelIndex,d->m18_shadowModelIndex,&position,&rotation,0);
            }))e022Dragon.fault=true;
    }
    static void Delete(E022DragonTask* self){
        if(e022Dragon.child!=self)return;
        if(!e022Dragon.detached)e022Dragon.fault=true;
        // Unexpected deletion must not leave a live stream pointing at self.
        if(!e022Dragon.detached&&e022DragonStreamLive()){
            auto& slot=e022Dragon.stream->mC8_cutsceneEntities[0];
            if(slot.m4_pOwner==self&&slot.m0_compressionType==3){slot={};e022Dragon.detached=true;}
        }
        auto& npc=npcData0.m70_npcPointerArray[8];
        if(e022DragonModelLive()&&e022Dragon.detached&&
           lagi::e022DeleteDragonNpc(npc,self,&gDragonState->m28_dragon3dModel,&gDragonState->m28_dragon3dModel,true))e022Dragon.deleted=true;
        else {e022Dragon.fault=true;if(npc.workArea==self)npc.workArea=nullptr;}
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){
        static TypedTaskDefinition def={nullptr,&Update,&Draw,&Delete};return &def;
    }
};
void disposeE022Dragon(void* area){
    auto* self=static_cast<E022DragonTask*>(area);
    if(e022Dragon.child==self){
        if(!e022Dragon.deleted||!e022Dragon.detached||lagi::tasks::find_linked_work_area_task(self)||
           npcData0.m70_npcPointerArray[8].workArea==self||!e022DragonModelLive())e022Dragon.fault=true;
        e022Dragon.child=nullptr;e022Dragon.retired=true;
    }
    self->~E022DragonTask();s_workArea::operator delete(self);
}
s32 e022SetupDragon(s32 descriptor){
    if(e022Dragon.owner||descriptor!=0x0605e044||!e022DragonScene(townDebugTask2,gCurrentTownOverlay)||
       !e022DragonDirect(townDebugTask2,currentResTask)||!e022DragonDirect(townDebugTask2,twnMainLogicTask)||
       !e022DragonDirect(twnMainLogicTask,gCutsceneTask)||!gCutsceneTask->m0||
       !gDragonState||!e022DragonLinked(gDragonState)||townIsCutsceneDone()!=0)return -1;
    auto* d=gDragonState;auto& model=d->m28_dragon3dModel;auto* stream=gCutsceneTask->m0;
    auto& slot=stream->mC8_cutsceneEntities[0];auto& npc=npcData0.m70_npcPointerArray[8];lagi::E022DragonCue cue;
    if(!lagi::e022DragonPoseReady(model)||model.m3C_boneMatrices.size()<model.m12_numBones||
       !model.m34_pDefaultPose||model.m34_pDefaultPose->m0_bones.size()<model.m12_numBones||
       !lagi::readE022DragonCue(gCurrentTownOverlay->m_data,gCurrentTownOverlay->m_dataSize,d->mC_dragonType,cue)||cue.bone>=model.m12_numBones||
       slot.m0_compressionType||slot.m4_pOwner||slot.m8_p3dModel||npc.workArea)return -1;
    e022Dragon.owner=townDebugTask2;e022Dragon.resource=currentResTask;e022Dragon.mainLogic=twnMainLogicTask;
    e022Dragon.streamTask=gCutsceneTask;e022Dragon.stream=stream;e022Dragon.dragon=d;e022Dragon.overlay=gCurrentTownOverlay;
    auto* child=createSubTask<E022DragonTask>(currentResTask);
    if(!child){e022Dragon.fault=true;e022Dragon.retired=true;return -1;}
    e022Dragon.child=child;lagi::tasks::register_work_area_disposer(child,&disposeE022Dragon);
    if(!e022DragonDirect(currentResTask,child)||!lagi::e022PublishDragon(slot,npc,child,&model,&d->m28_dragon3dModel)){
        e022Dragon.fault=true;child->getTask()->markFinished();return -1;
    }
    setupModelAnimation(&model,nullptr);return 0;
}
}
void lagiBindE022DragonScriptFunctions(sKernelScriptFunctions& functions){
    functions.m_oneArg[0x060586b2]={&e022SetupDragon,"E022 borrowed dragon"};
}
bool lagiE022DragonCanDecode(sStreamingFile* stream,std::size_t payload){
    if(!stream||stream!=e022Dragon.stream||!e022Dragon.child||!E022DragonTask::live(e022Dragon.child)||payload!=384)return false;
    return lagi::e022DragonPoseReady(gDragonState->m28_dragon3dModel);
}
bool lagiDetachE022Dragon(sStreamingFile* stream){
    if(!stream||stream!=e022Dragon.stream||!e022Dragon.child||!e022DragonStreamLive())return false;
    if(e022Dragon.detached)return true;
    if(!e022DragonModelLive()||!lagi::e022ClearDragonSlot(stream->mC8_cutsceneEntities[0],e022Dragon.child,&gDragonState->m28_dragon3dModel,true)){
        e022Dragon.fault=true;return false;
    }
    e022Dragon.detached=true;e022Dragon.child->getTask()->markFinished();return true;
}
bool lagiE022DragonRetired(s_workArea* owner,bool& fault){
    if(!owner||owner!=e022Dragon.owner||!e022Dragon.retired||e022Dragon.child)return false;
    fault=e022Dragon.fault;e022Dragon={};return true;
}
bool lagiE022DragonFault(s_workArea* owner){return e022Dragon.owner&&owner==e022Dragon.owner&&e022Dragon.fault;}

bool lagiE022DragonAcquired(s_workArea* owner){return owner&&e022Dragon.owner==owner;}
