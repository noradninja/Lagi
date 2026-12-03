#include "lagi/native_boss_growth_camera.h"
#include "lagi/garil_boss_growth_camera_playback.h"
#include "lagi/native_task_disposal.h"
#include "battle/battleGenericData.h"
#include "battle/battleGrid.h"
#include "battle/battleIntro.h"

namespace {
sBattleOverlayTask* liveGrowthCameraOverlay() {
    if(!gBattleManager || !lagi::tasks::find_linked_work_area_task(gBattleManager))return nullptr;
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay || !lagi::tasks::find_linked_work_area_task(overlay))return nullptr;
    return overlay;
}
lagi::BossGrowthCameraVec growthCameraVec(const sVec3_FP& v) {
    return {v[0].asS32(),v[1].asS32(),v[2].asS32()};
}
struct LagiBossGrowthCameraTask : s_workAreaTemplate<LagiBossGrowthCameraTask> {
    lagi::BossGrowthCameraPlayback playback;
    s_battleEngine* engine{};
    s_battleGrid* grid{};
    bool ownsCamera() const {
        auto* overlay=liveGrowthCameraOverlay();
        return overlay && overlay->m4_battleEngine==engine && overlay->m8_gridTask==grid &&
            lagi::tasks::find_linked_work_area_task(engine) &&
            lagi::tasks::find_linked_work_area_task(grid) && engine->m3D0==this;
    }
    static void Update(LagiBossGrowthCameraTask* self) {
        if(!self->ownsCamera()) {self->getTask()->markFinished();return;}
        auto& e=*self->engine;auto& g=*self->grid;
        if(e.m3D4_pCurrentCameraPosition!=&e.m3E8 ||
           e.m3D8_pDesiredCameraPosition!=&e.m3F4_cameraPositionWhileShooting ||
           g.m1B8_pCameraTranslationSource!=&e.m3E8) {
            self->getTask()->markFinished();return;
        }
        const bool ok=self->playback.step(growthCameraVec(e.m104_dragonPosition),
            growthCameraVec(g.m1C),growthCameraVec(g.m28),growthCameraVec(e.m1A0_battleAutoScrollDelta),
            [&](const lagi::BossGrowthCameraFrame& frame) {
                for(unsigned i=0;i<3;++i) {
                    e.m3E8[i]=frame.eye[i];
                    e.m3F4_cameraPositionWhileShooting[i]=frame.target[i];
                }
                // 0605F5D8 writes +6C, then 0607AEB8 resets
                // interpolation, then 0607ABE8 zeros both roll fields.
                g.m64_cameraRotationTarget[2]=frame.roll;
                battleEngine_resetCameraInterpolation();
                g.mB4_cameraRotation[2]=0;g.m64_cameraRotationTarget[2]=0;
                return true;
            });
        if(!ok || self->playback.finished())self->getTask()->markFinished();
    }
    static void Delete(LagiBossGrowthCameraTask* self) {
        // Original growth path disables camera Delete restoration.
        // Clear only our mailbox, not another task's camera or flags.
        if(self->ownsCamera())self->engine->m3D0=nullptr;
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,nullptr,&Delete};
        return &definition;
    }
};
}
s_workArea* lagiStartBossGrowthCamera(s_workArea* parent,const std::vector<std::uint8_t>& bytes) {
    auto* overlay=liveGrowthCameraOverlay();
    if(!parent || !lagi::tasks::find_linked_work_area_task(parent) || !overlay || !g_BTL_GenericData)return nullptr;
    auto* engine=overlay->m4_battleEngine;auto* grid=overlay->m8_gridTask;
    if(!engine || !grid || !lagi::tasks::find_linked_work_area_task(engine) ||
       !lagi::tasks::find_linked_work_area_task(grid) || engine->m3D0)return nullptr;
    lagi::BossGrowthCameraPlayback playback;
    if(!playback.prepare(bytes))return nullptr;
    auto* task=createSubTask<LagiBossGrowthCameraTask>(parent);
    if(!task)return nullptr;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiBossGrowthCameraTask*>(p);});
    task->engine=engine;task->grid=grid;task->playback=std::move(playback);
    // Original factory 0605F7EE installs engine vectors, enables
    // attack camera, selects preset1 and publishes its camera mailbox.
    battleEngine_setDesiredCameraPositionPointer(&engine->m3F4_cameraPositionWhileShooting);
    battleEngine_setCurrentCameraPositionPointer(&engine->m3E8);
    battleEngine_enableAttackCamera();
    grid->m1=1;
    grid->m134_desiredCameraPosition=readSaturnVec3(g_BTL_GenericData->getSaturnPtr(0x060ac478)+0x24);
    grid->m140_desiredCameraTarget=readSaturnVec3(g_BTL_GenericData->getSaturnPtr(0x060ac484)+0x24);
    engine->m3D0=task;
    return task;
}
bool lagiStopBossGrowthCamera(s_workArea*& camera) {
    auto* overlay=liveGrowthCameraOverlay();
    auto* engine=overlay?overlay->m4_battleEngine:nullptr;
    if(!camera || !engine || !lagi::tasks::find_linked_work_area_task(engine) || engine->m3D0!=camera)return false;
    auto* task=lagi::tasks::find_linked_work_area_task(camera);
    if(!task || task->isFinished())return false;
    engine->m3D0=nullptr;task->markFinished();camera=nullptr;
    return true;
}
