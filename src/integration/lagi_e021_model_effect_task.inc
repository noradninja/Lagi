// E021060583FA/060582F6/060583D0. Keep model data and character
// allocation borrowed from the same resource-copy slot2 parent as sprites.
#include "lagi/e021_effect_model.h"
#include "lagi/e021_native_playback.h"
#include "kernel/fileBundle.h"
#include "kernel/animation.h"
namespace {
struct E021ModelEffectTask final:s_workAreaTemplateWithCopy<E021ModelEffectTask>{
    sTownOverlay* overlay{};npcFileDeleter* owner{};sCutsceneTask* stream{};
    lagi::E021SceneToken token{};
    s_3dModel model{};sVec3_FP position,rotation;
    lagi::E021ModelEffectClock clock;bool initialized{};
    static bool live(E021ModelEffectTask* self){
        if(self->initialized&&e021SceneLive(self->owner,self->overlay)&&e021EffectResourceOwner()==self->owner&&
           self->m0_fileBundle==self->owner->m0_fileBundle&&self->m4_vd1Allocation==self->owner->m4_vd1Allocation&&
           (!gCutsceneTask||gCutsceneTask==self->stream))return true;
        lagi::e021NativePlayback.reportUnexpectedChildLoss(self->token);
        self->getTask()->markFinished();return false;
    }
    static void Update(E021ModelEffectTask* self){
        if(!live(self))return;
        const bool done=!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0;
        if(!self->clock.update(done,done?0:townGetCutsceneHalfPosition(),11,[&]{return stepAnimation(&self->model);})){
            lagi::e021NativePlayback.reportChildFault(self->token);self->getTask()->markFinished();return;
        }
        if(self->clock.finished)self->getTask()->markFinished();
    }
    static void Draw(E021ModelEffectTask* self){
        if(self->getTask()->isFinished()||!live(self))return;
        pushCurrentMatrix();translateCurrentMatrix(&self->position);rotateCurrentMatrixZYX(&self->rotation);
        self->model.m18_drawFunction(&self->model);popMatrix();
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){static TypedTaskDefinition def={nullptr,&Update,&Draw,nullptr};return &def;}
};
}
s_workArea* lagiCreateE021ModelEffect(sTownOverlay* overlay,u32 address){
    auto* owner=e021EffectResourceOwner();
    if(!e021SceneLive(owner,overlay)||!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0||dramAllocatorEnd[2].m4_fileSize!=5824)return nullptr;
    lagi::E021ModelEffectPlan plan;
    if(!lagi::decodeE021ModelEffect(lagi::E021Bytes{overlay->m_data,overlay->m_dataSize,overlay->m_base},address,plan))return nullptr;
    auto* bundle=owner->m0_fileBundle;const auto* raw=bundle->getRawBuffer();if(!raw)return nullptr;
    // Validate actual resident bytes before invoking the unchecked native
    // decoder. The original 5824-byte bundle is small; no new model owner.
    if(!lagi::preflightE021EffectModel(std::vector<u8>(raw,raw+5824),e021EffectTextureBytes,plan))return nullptr;
    lagi::E021ModelEffectClock clock;if(!clock.start(townGetCutsceneHalfPosition(),plan.repeat))return nullptr;
    auto* animation=bundle->getAnimation(plan.animation);auto* pose=bundle->getStaticPose(plan.pose,1);
    if(!animation||!pose||animation->m2_numBones!=1||animation->m4_numFrames!=11||pose->m0_bones.size()!=1)return nullptr;
    auto* task=createSubTaskWithCopy<E021ModelEffectTask>(owner);
    if(!task)return nullptr;
    task->token=lagi::e021NativePlayback.captureForChild();
    lagi::tasks::register_work_area_disposer(task,[](void* area){delete static_cast<E021ModelEffectTask*>(area);});
    task->owner=owner;task->overlay=overlay;task->stream=gCutsceneTask;task->clock=clock;
    for(unsigned i=0;i<3;++i){task->position[i]=plan.position[i];task->rotation[i]=plan.rotation[i];}
    task->initialized=init3DModelRawData(task,&task->model,0,bundle,plan.hierarchy,animation,pose,nullptr,nullptr)&&task->model.m18_drawFunction;
    if(!task->initialized){task->getTask()->markFinished();return nullptr;}
    return task;
}
