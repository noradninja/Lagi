#include "lagi/native_e021_stream_actor.h"
#include "lagi/native_task_disposal.h"
namespace {
struct E021ActorRecord {LagiE021StreamActor actor;s_workArea* child{};s_task* childTask{};};
std::array<E021ActorRecord,2> e021ActorRecords{};
std::uint64_t e021ActorSerial{};
bool e021ActorCurrent(const LagiE021StreamActor& a){
    if(!a.serial||!a.stream||!a.task||!a.owner||!a.model||a.entity>=2||
       !e021Linked(gCutsceneTask)||gCutsceneTask->m0!=a.stream||!gCurrentTownOverlay||gCurrentTownOverlay->m_name!="TWN_E021.PRG")return false;
    const auto& entry=a.stream->mC8_cutsceneEntities[a.entity];
    if(entry.m0_compressionType!=1||entry.m4_pOwner!=a.owner||entry.m8_p3dModel!=a.model||
       lagi::tasks::find_linked_work_area_task(a.owner)!=a.task||a.task->isFinished())return false;
    return a.model->m0_pOwnerTask==a.owner&&a.model->m12_numBones==32&&a.model->mC_modelIndexOffset==4&&
        a.model->m2C_poseData.size()==32&&a.model->m4_pModelFile&&a.model->m4_pModelFile->getRawBuffer()==a.bytes;
}
bool e021ActorMatches(const LagiE021StreamActor& a,const LagiE021StreamActor& b){
    return a.serial&&a.serial==b.serial&&a.stream==b.stream&&a.owner==b.owner&&a.task==b.task&&a.model==b.model&&a.entity==b.entity;
}
}
bool lagiPublishE021StreamActor(sStreamingFile* stream,unsigned entity,s_workArea* owner,
    s_3dModel* model,const std::uint8_t* bytes,std::size_t modelBytes,std::size_t textureBytes,unsigned textureUnits){
    if(entity>=2||!bytes||modelBytes!=15964||(textureBytes!=13440&&textureBytes!=13472)||
       textureUnits>0xffff||textureBytes>0x80000-textureUnits*8u)return false;
    LagiE021StreamActor a{stream,owner,lagi::tasks::find_linked_work_area_task(owner),model,bytes,modelBytes,textureBytes,textureUnits,entity,++e021ActorSerial};
    if(!e021ActorCurrent(a))return false;
    e021ActorRecords[entity]={a,nullptr,nullptr};return true;
}
void lagiForgetE021StreamActor(s_workArea* owner){
    for(auto& r:e021ActorRecords)if(r.actor.owner==owner)r={};
}
bool lagiQueryE021StreamActor(unsigned entity,LagiE021StreamActor& out){
    if(entity>=2||!e021ActorCurrent(e021ActorRecords[entity].actor))return false;
    out=e021ActorRecords[entity].actor;return true;
}
bool lagiClaimE021StreamDraw(const LagiE021StreamActor& actor,s_workArea* child){
    LagiE021StreamActor current;
    if(!lagiQueryE021StreamActor(actor.entity,current)||!e021ActorMatches(actor,current))return false;
    auto& r=e021ActorRecords[actor.entity];
    auto* task=lagi::tasks::find_linked_work_area_task(child);
    if(r.child||!task||task->isFinished())return false;
    bool direct=false;for(auto* t=current.task->m4_pSubTask;t;t=t->m0_pNextTask)if(t==task){direct=true;break;}
    if(!direct)return false;
    r.child=child;r.childTask=task;return true;
}
void lagiReleaseE021StreamDraw(const LagiE021StreamActor& actor,s_workArea* child){
    if(actor.entity>=2)return;
    auto& r=e021ActorRecords[actor.entity];
    if(e021ActorMatches(actor,r.actor)&&child==r.child){r.child=nullptr;r.childTask=nullptr;}
}
bool lagiE021StreamDrawClaimed(s_workArea* owner){
    for(const auto& r:e021ActorRecords)if(r.actor.owner==owner&&r.child&&e021ActorCurrent(r.actor)){
        auto* task=lagi::tasks::find_linked_work_area_task(r.child);
        return task&&task==r.childTask&&!task->isFinished();
    }
    return false;
}
