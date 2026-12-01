// BTL_A5 06058B68: per-actor child, not a formation-wide effect.
#include "lagi/garil_pgoraias_auxiliary.h"
#include "lagi/native_task_disposal.h"
#include "lagi/native_battle_projectiles.h"
#include "battle/particleEffect.h"
#include "kernel/graphicalObject.h"
#include "kernel/vdp1Allocator.h"
#include "mainMenuDebugTasks.h"

namespace {
struct LagiPgoraiasAuxiliary : s_workAreaTemplateWithCopy<LagiPgoraiasAuxiliary> {
    s_3dModel model{};
    const sVec3_FP* actorWorld{};
    const s_3dModel* actorModel{};
    LagiPgoraiasAuxiliary** handle{};
    const std::vector<sVdp1Quad>* particleQuad{};
    lagi::PgoraiasAuxiliaryFrame frame{};
    bool ready{};

    static lagi::PgoraiasAuxiliaryPosition toArray(const sVec3_FP& v) {
        return {v[0].asS32(),v[1].asS32(),v[2].asS32()};
    }
    static sVec3_FP toVec(const lagi::PgoraiasAuxiliaryPosition& v) {
        sVec3_FP result;
        for(unsigned axis=0;axis<3;++axis)result[axis].m_value=v[axis];
        return result;
    }
    static bool hasAnchors(const s_3dModel& source) {
        return source.m44_hotpointData.size()>5 &&
            !source.m44_hotpointData[3].empty() &&
            !source.m44_hotpointData[5].empty();
    }

    static void Update(LagiPgoraiasAuxiliary* self) {
        // Borrowed references live in the actor, which owns this child.
        if(!self->actorWorld || !self->actorModel ||
           !hasAnchors(*self->actorModel)) {
            self->getTask()->markFinished();
            return;
        }
        // 060589C0 / 060589D8: 06036038 with camera EA 0604B088,
        // the current inverse camera (also used by BTL_X0 06063566).
        // Source model +44 is the per-bone hotpoint pointer table;
        // +0C and +14 select bones 3 and 5, respectively.
        sVec3_FP lower,upper;
        transformAndAddVec(self->actorModel->m44_hotpointData[3][0],
            lower,cameraProperties2.m28[0]);
        transformAndAddVec(self->actorModel->m44_hotpointData[5][0],
            upper,cameraProperties2.m28[0]);
        self->frame=lagi::stepPgoraiasAuxiliary(toArray(*self->actorWorld),
            toArray(lower),toArray(upper),[](){return randomNumber();});
        self->ready=true;
        if(!self->frame.emit)return;

        // 06058A68..06058A8E calls 06077E78 under NPC slot 6.
        // Lifetime 16 makes the native particle service advance a random
        // number of animation frames, matching the extra RNG call there.
        // Resolve the resource at spawn; never retain another task's pointer.
        if(dramAllocatorEnd.size()<=6)return;
        auto* resource=dramAllocatorEnd[6].mC_fileBundle;
        if(!resource || !resource->m4_vd1Allocation)return;
        auto position=toVec(self->frame.particlePosition);
        auto velocity=toVec(self->frame.particleVelocity);
        createParticleEffect(resource,self->particleQuad,&position,
            &velocity,nullptr,0xc000,nullptr,16);
    }
    static void drawAt(s_3dModel& model,const lagi::PgoraiasAuxiliaryPosition& p,
                       s32 x,s32 y,s32 z) {
        pushCurrentMatrix();
        translateCurrentMatrix(toVec(p));
        scaleCurrentMatrixRow0(x);
        scaleCurrentMatrixRow1(y);
        scaleCurrentMatrixRow2(z);
        model.m18_drawFunction(&model);
        popMatrix();
    }
    static void Draw(LagiPgoraiasAuxiliary* self) {
        if(!self->ready)return;
        // 06058AC8: same static model at all three anchors.
        drawAt(self->model,self->frame.body,0x4ccc,0x10000,0x9999);
        drawAt(self->model,self->frame.lower,0x1999,0x1999,0x1999);
        drawAt(self->model,self->frame.upper,0x1999,0x1999,0x1999);
    }
    static void Delete(LagiPgoraiasAuxiliary* self) {
        // The original generic deletion entry 060A3C88 has no registered
        // targetables for this model. Native typed storage is disposed by
        // the scheduler after children and Delete. Only clear our generation.
        if(self->handle && *self->handle==self)*self->handle=nullptr;
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,&Delete};
        return &definition;
    }
};

bool lagiCreatePgoraiasAuxiliary(s_workAreaCopy* actor,npcFileDeleter* resource,
    const sVec3_FP& world,const s_3dModel& source,LagiPgoraiasAuxiliary*& handle) {
    if(!actor || !resource || !resource->m0_fileBundle || handle ||
       !g_BTL_A5 || !LagiPgoraiasAuxiliary::hasAnchors(source))return false;
    // 06058B68 descriptor 060ADD9C, work area size 84 hex. Uses the
    // slot-24 bundle, model index 8, static pose index 3C, no animation,
    // no color animation and no hotpoint/targetable registration.
    auto* bundle=resource->m0_fileBundle;
    auto* hierarchy=bundle->getModelHierarchy(8);
    if(!hierarchy)return false;
    auto* pose=bundle->getStaticPose(0x3c,hierarchy->countNumberOfBones());
    if(!pose)return false;
    auto* quad=lagiNativeBattleParticleQuad(g_BTL_A5->getSaturnPtr(0x060B056C));
    if(!quad || quad->empty())return false;
    auto* task=createSubTaskWithCopy<LagiPgoraiasAuxiliary>(actor);
    if(!task)return false;
    lagi::tasks::register_work_area_disposer(task,
        [](void* p){delete static_cast<LagiPgoraiasAuxiliary*>(p);});
    task->m0_fileBundle=bundle;
    task->m4_vd1Allocation=resource->m4_vd1Allocation;
    if(!init3DModelRawData(task,&task->model,0,bundle,8,nullptr,pose,nullptr,nullptr)) {
        task->getTask()->markFinished();
        return false;
    }
    stepAnimation(&task->model);
    task->actorWorld=&world;
    task->actorModel=&source;
    task->particleQuad=quad;
    task->handle=&handle;
    handle=task;
    return true;
}
}
