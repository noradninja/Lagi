#include "lagi/garil_pgoraias_actor.h"
#include "lagi/native_task_disposal.h"
#include "lagi_battle_enemy_lifecycle.h"

namespace {
struct LagiPgoraiasActor : s_workAreaTemplateWithCopy<LagiPgoraiasActor> {
    LagiPgoraiasActorLink* link{};
    npcFileDeleter* resources{};
    std::vector<s_3dModel> models;
    LagiBattleModelTargetState targets;
    sEnemyLifeMeterTask* meter{};
    sVec3_FP local{},world{},rotation{};
    std::uint32_t flags{};
    std::uint8_t modelCount{};
    std::int16_t health{},pendingDamage{},lightColor{};
    bool targetsRegistered{};

    bool initialize() {
        if (!resources || !resources->m0_fileBundle || !g_BTL_A5)return false;
        m0_fileBundle=resources->m0_fileBundle;
        m4_vd1Allocation=resources->m4_vd1Allocation;
        // 0607C464 calls the native model initializer with actor +8 and one
        // model, then 060719BC to register its hotpoint targetables.
        auto descriptor=g_BTL_A5->getSaturnPtr(0x060ADEC0);
        if (!lagiCreateBattleEnemyModels(this,m0_fileBundle,modelCount,models,
            descriptor+8,1))return false;
        if (!lagiInitBattleEnemyModelTargets(this,0,models,targets,{}))return false;
        targetsRegistered=true;
        // 0607C3D0 receives the word at attack row +1C (0x40), then
        // consumes one RNG word to advance the authored animation 0..31 times.
        const auto row=g_BTL_A5->getSaturnPtr(0x060ADE78);
        const auto animation=readSaturnU16(row+0x1C);
        initAnimation(&models[0],m0_fileBundle->getAnimation(animation));
        const auto advance=randomNumber()&31u;
        for(unsigned i=0;i<advance;++i)stepAnimation(&models[0]);
        // 060688BC loads current HP from COMMON entry 21 and owns the meter
        // as a dragon child, so Delete must detach it explicitly.
        meter=createEnemyLifeMeterTask(&world,0,&health,
            readSaturnU8(descriptor));
        return meter!=nullptr;
    }
    static void Update(LagiPgoraiasActor* self) {
        if(!self->link || self->link->task!=self ||
            self->link->state!=LagiPgoraiasActorLink::State::Ready)return;
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        for(unsigned axis=0;axis<3;++axis){
            self->world[axis].m_value=lagi::formationAdd(
                engine->mC_battleCenter[axis].asS32(),self->local[axis].asS32());
            self->link->world[axis]=self->world[axis].asS32();
        }
        // The remaining 0607DC5A state machine and authored attack callbacks
        // are not dispatched until translated. Keep the loaded pose current.
        stepAnimation(&self->models[0]);
        if(!lagiGarilMultiRefreshTargets(self->models)){
            self->link->state=LagiPgoraiasActorLink::State::Failed;
            self->getTask()->markFinished();
            return;
        }
        // 0607DC5A publishes the actor's group activity each scheduler pass;
        // the controller consumes and clears this heartbeat after its mode.
        self->link->alive=true;
    }
    static void Draw(LagiPgoraiasActor* self) {
        if(self->link && self->link->task==self &&
            self->link->state==LagiPgoraiasActorLink::State::Ready)
            lagiDrawBattleEnemyModels(self->flags,self->lightColor,
                self->world,self->rotation,self->models);
    }
    static void Delete(LagiPgoraiasActor* self) {
        if(self->targetsRegistered)
            lagiRetireBattleEnemyModelTargets(self,self->flags,self->models,nullptr);
        lagiRetireBattleEnemyMeter(self->meter);
        if(self->link && self->link->task==self){
            self->link->task=nullptr;
            self->link->alive=false;
            if(self->link->state!=LagiPgoraiasActorLink::State::Failed)
                self->link->state=LagiPgoraiasActorLink::State::Retired;
        }
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,&Delete};
        return &definition;
    }
};
}

bool lagiCreatePgoraiasActor(s_workAreaCopy* formation,
    npcFileDeleter* resources,LagiPgoraiasActorLink& link,
    unsigned actorIndex,const std::array<std::int32_t,3>& position,
    std::int32_t facing) {
    if(!formation || !resources || actorIndex>=6 || link.task ||
        link.state!=LagiPgoraiasActorLink::State::Empty)return false;
    // 0607E6F0 allocates the scheduled actor beneath the NPC resource task.
    auto* actor=createSubTaskWithCopy<LagiPgoraiasActor>(resources);
    if(!actor){link.state=LagiPgoraiasActorLink::State::Failed;return false;}
    lagi::tasks::register_work_area_disposer(actor,
        [](void* p){delete static_cast<LagiPgoraiasActor*>(p);});
    actor->link=&link;actor->resources=resources;
    for(unsigned axis=0;axis<3;++axis)actor->local[axis].m_value=position[axis];
    actor->rotation[1].m_value=facing;
    if(!actor->initialize()){
        link.state=LagiPgoraiasActorLink::State::Failed;
        actor->getTask()->markFinished();return false;
    }
    link.task=actor;link.state=LagiPgoraiasActorLink::State::Ready;link.alive=true;
    return true;
}

