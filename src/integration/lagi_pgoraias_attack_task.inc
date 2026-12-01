// BTL_A5 factories 06058CF2/06058D36/06058DB4 all create the
// same actor-owned emitter with a captured world-space source.
#include "lagi/garil_pgoraias_attack_runtime.h"
#include "lagi/native_formation_motion.h"
#include "lagi/native_battle_projectiles.h"
#include "lagi/native_task_disposal.h"
#include "battle/battleDragon.h"
#include "mainMenuDebugTasks.h"

namespace {
struct LagiPgoraiasAttackEmitter : s_workAreaTemplateWithCopy<LagiPgoraiasAttackEmitter> {
    lagi::PgoraiasEmitterState timing{};
    sVec3_FP position{};
    LagiPgoraiasAttackEmitter** handle{};
    bool* failed{};

    static void Update(LagiPgoraiasAttackEmitter* self) {
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* engine=overlay->m4_battleEngine;
        for(unsigned i=0;i<3;++i)
            self->position[i].m_value=lagi::formationAdd(self->position[i].asS32(),
                engine->m1A0_battleAutoScrollDelta[i].asS32());
        const auto event=lagi::stepPgoraiasEmitter(self->timing);
        if(event.fire) {
            // 06058C82: sound BEFORE RNG selection. Table 060ADDDC
            // maps the modulo-three result to dragon hotpoints 0,4,5.
            playSystemSoundEffect(0x69);
            const auto choice=performModulo2(3,randomNumber());
            const auto index=readSaturnU8(g_BTL_A5->getSaturnPtr(0x060ADDDC+choice));
            auto* dragon=overlay->m18_dragon;
            if(index>=dragon->mFC_hotpoints.size() ||
               !lagiCreateNativeBallisticQuadProjectile(self->position,
                   dragon->mFC_hotpoints[index],g_BTL_A5->getSaturnPtr(0x060ADDAC))) {
                if(self->failed)*self->failed=true;
                self->getTask()->markFinished();
                return;
            }
        }
        if(event.finish)self->getTask()->markFinished();
    }
    static void Delete(LagiPgoraiasAttackEmitter* self) {
        if(self->handle && *self->handle==self)*self->handle=nullptr;
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,nullptr,&Delete};
        return &definition;
    }
};

bool lagiCreatePgoraiasAttackEmitter(s_workAreaCopy* owner,const s_3dModel& model,
    const lagi::PgoraiasAttackCommand& command,LagiPgoraiasAttackEmitter*& handle,
    bool& failed) {
    if(!owner || handle || command.type!=3 || command.shots<1 || command.shots>2 ||
       model.m44_hotpointData.empty() ||
       command.hotpoint>=model.m44_hotpointData[0].size())return false;
    // Factory reads model +44, dereferences the FIRST bone's hotpoint
    // array, then adds 0C/24/18 bytes, respectively. These are points
    // 1/3/2 of bone 0, not bone indices. Camera +28 is inverse view.
    sVec3_FP position;
    transformAndAddVec(model.m44_hotpointData[0][command.hotpoint],
        position,cameraProperties2.m28[0]);
    auto* task=createSubTaskWithCopy<LagiPgoraiasAttackEmitter>(owner);
    if(!task)return false;
    lagi::tasks::register_work_area_disposer(task,
        [](void* p){delete static_cast<LagiPgoraiasAttackEmitter*>(p);});
    task->position=position;
    task->timing.shots=command.shots;
    task->handle=&handle;
    task->failed=&failed;
    handle=task;
    return true;
}
}
