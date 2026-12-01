#include "lagi/garil_pgoraias_actor.h"
#include "lagi/native_task_disposal.h"
#include "lagi_battle_enemy_lifecycle.h"
#include "lagi/native_formation_motion.h"
#include "battle/battleTargetable.h"
#include "battle/battleDamageDisplay.h"
#include "battle/battleDebris.h"
#include "audio/systemSounds.h"
#include "lagi_pgoraias_auxiliary_task.inc"
#include "lagi_pgoraias_attack_task.inc"

void CreateDamageSpriteForCurrentBattleOverlay(sVec3_FP*,sVec3_FP*,s32,s8);
void setupConditionalLightColor(int);
void clearLightColor();

namespace {
struct LagiPgoraiasActor : s_workAreaTemplateWithCopy<LagiPgoraiasActor> {
    LagiPgoraiasActorLink* link{};
    npcFileDeleter* resources{};
    std::vector<s_3dModel> models;
    LagiBattleModelTargetState targets;
    sEnemyLifeMeterTask* meter{};
    LagiPgoraiasAuxiliary* auxiliary{};
    LagiPgoraiasAttackEmitter* emitter{};
    lagi::PgoraiasAttackCommand attackCommand{};
    bool spawnEmitter{},emitterFailed{},attackExitPending{},waitAttackReady{};
    std::uint8_t appliedRow{};
    // Native +14/+20/+2C and +38/+44/+50 are independent current,
    // desired and delta vectors. The controller will supply new desired
    // values when its combat modes are connected (2D.1E).
    sVec3_FP local{},world{},rotation{};
    sVec3_FP desiredLocal{},linearDelta{},desiredRotation{},angularDelta{};
    std::uint32_t flags{};
    std::uint8_t modelCount{};
    std::int16_t health{},pendingDamage{},lightColor{};
    bool targetsRegistered{},targetsRetired{};
    bool damageDisplayPending{},damageFlash{},defeatPending{};
    std::int32_t linearImpact{},angularImpact{};
    std::uint8_t hitSound{},deathSound{},orientation{};
    std::array<std::uint8_t,4> quadrantStrength{};

    std::uint8_t currentQuadrantStrength() const {
        const auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        const unsigned quadrant=unsigned(engine->m22C_dragonCurrentQuadrant);
        if(quadrant>=4 || orientation>=4)return 0;
        const auto relative=readSaturnU8(g_BTL_A5->getSaturnPtr(
            0x060B4420+orientation*4+quadrant));
        return relative<quadrantStrength.size()?quadrantStrength[relative]:0;
    }

    static std::int32_t signedAngle(std::int32_t value) {
        const auto bits=std::uint32_t(value)&0x0fffffffu;
        return lagi::formationSignedBits((bits&0x08000000u)
            ? bits|0xf0000000u : bits);
    }

    // BTL_A5 06071EEE: damp velocity first, then add the displacement
    // term, then integrate. The angular variant sign-extends 28 bits at
    // every indicated stage; translation uses ordinary wrapping longs.
    static void stepAxis(fixedPoint& current,fixedPoint& delta,
        const fixedPoint& desired,std::int32_t damping,
        std::int32_t spring,bool angular) {
        auto velocity=lagi::formationSubtract(delta.asS32(),
            lagi::formationMultiply(damping,delta.asS32()));
        auto displacement=lagi::formationSubtract(desired.asS32(),
            current.asS32());
        if(angular) {
            velocity=signedAngle(velocity);
            displacement=signedAngle(displacement);
        }
        velocity=lagi::formationAdd(velocity,
            lagi::formationMultiply(spring,displacement));
        if(angular)velocity=signedAngle(velocity);
        auto next=lagi::formationAdd(current.asS32(),velocity);
        if(angular)next=signedAngle(next);
        delta.m_value=velocity;
        current.m_value=next;
    }

    static std::int16_t signedWord(std::int32_t value) {
        const auto bits=std::uint32_t(value)&0xffffu;
        return std::int16_t(bits<0x8000u?std::int32_t(bits):
            std::int32_t(bits)-0x10000);
    }

    void updateIdleMotion() {
        // 0607DF16..0607DFC6: Pgoraias overlay 1/subbattle 15 uses
        // the default 1999/028F pair for both vectors. Other overlays'
        // angular coefficients are not reachable by this factory.
        for(unsigned axis=0;axis<3;++axis)
            stepAxis(local[axis],linearDelta[axis],desiredLocal[axis],
                0x1999,0x028f,false);
        for(unsigned axis=0;axis<3;++axis)
            stepAxis(rotation[axis],angularDelta[axis],desiredRotation[axis],
                0x1999,0x028f,true);
    }

    void retireTargets() {
        if(!targetsRegistered)return;
        // 0607D9E6: retire each registered hotpoint once. Do not release
        // its backing allocation until the actor's native heap is freed.
        lagiGarilMultiRetireTargets(models,targetsRetired);
        targetsRegistered=false;
    }

    void beginDefeat() {
        // 0607E31E..0607E388: report the actual lethal hit once, publish
        // slot bit 8, hand the life meter its reward/detach flags, then
        // enter death mode 6/substate 0. The meter belongs to the dragon.
        defeatPending=true;
        link->defeatPending=true;
        if(meter) {
            // Azel reads m24 even in its debug path after detaching m0.
            // HP is now permanently zero; stable storage avoids a dangling
            // pointer without adding a failure-prone allocation on defeat.
            static s16 defeatedHP=0;
            meter->m24=&defeatedHP;
            meter->m10=world;
            meter->m0=nullptr;
            lagiBattleEnemyDefeated(meter);
            meter=nullptr;
        }
    }

    void finishDefeat() {
        // 0607D9B0 clears slot attack ownership before retirement.
        if(link->attackState==LagiPgoraiasActorLink::AttackState::Requested ||
           link->attackState==LagiPgoraiasActorLink::AttackState::Running)
            link->attackState=LagiPgoraiasActorLink::AttackState::Complete;
        // Descriptor +2C is 3. 0607D9B0 substate 0 falls through to
        // substate 1/type 3 in the SAME update: retire targets, play
        // descriptor +2E, clear attack ownership (controller in 2D.1E),
        // create debris, finish.
        retireTargets();
        if(deathSound!=0xffu)playSystemSoundEffect(deathSound);
        // 0607DB48..0607DB86 -> 06062F14. R5 is NPC slot 24, not
        // the retiring actor; the debris factory attaches to that owner.
        // No impact particle descriptor or extra lifetime is specified.
        createBoneDebrisExplosion(resources,&models[0],&world,&rotation,
            nullptr,nullptr,-44,nullptr,0,0x1fffff,0,0x10000,0);
        // 0607DE28..0607DE3E publishes group activity BEFORE mode 6
        // dispatch. Preserve this last heartbeat through Delete, so the
        // controller consumes the final actor pass once before completion.
        link->alive=true;
        link->defeatPending=false;
        link->state=LagiPgoraiasActorLink::State::Defeated;
        getTask()->markFinished();
    }

    void updateDamage(bool displayWindow) {
        if(defeatPending)return;
        auto& model=models[0];
        std::int16_t damage=0;
        sBattleTargetable* lastHit=nullptr;
        // 06071B70/06071BC0: aggregate signed hit words once per actor;
        // choose the last flagged target in traversal order for impact.
        for(unsigned i=0;i<model.m52_targetableCount;++i) {
            auto& target=model.m54_targetables[i];
            if(!(target.m50_flags&0x80000u))continue;
            damage=signedWord(std::int32_t(damage)+target.m58);
            lastHit=&target;
        }
        if(lastHit) {
            damageFlash=true;
            damageDisplayPending=true;
            pendingDamage=signedWord(std::int32_t(pendingDamage)+damage);
            health=signedWord(std::int32_t(health)-damage);
            const bool lethal=health<=0;
            if(lethal)health=0;
            if(!lethal) {
                // 0607E1D4..0607E2BC: all three linear components
                // precede exactly three RNG calls for angular impulse.
                for(unsigned axis=0;axis<3;++axis)
                    linearDelta[axis].m_value=lagi::formationAdd(
                        linearDelta[axis].asS32(),lagi::formationMultiply(
                            linearImpact,lastHit->m34_impactVector[axis].asS32()));
                for(unsigned axis=0;axis<3;++axis)
                    angularDelta[axis].m_value=lagi::formationAdd(
                        angularDelta[axis].asS32(),lagi::formationMultiply(
                            angularImpact,std::int32_t(randomNumber()&0xffffu)));
            }
            // 06071BF6: nonlethal sparks, clear hit/selection bits,
            // common damage sprite for each struck hotpoint, meter bit 2.
            for(unsigned i=0;i<model.m52_targetableCount;++i) {
                auto& target=model.m54_targetables[i];
                if(!(target.m50_flags&0x80000u))continue;
                if(!lethal)createHitSparkEffect(this,target,0);
                target.m50_flags&=~0xa0000u;
                CreateDamageSpriteForCurrentBattleOverlay(
                    getBattleTargetablePosition(target),nullptr,0x30000,1);
            }
            if(lethal) {
                createDamageDisplayTask(this,pendingDamage,&world,1);
                beginDefeat();
                return;
            }
            if(meter)meter->m31|=2;
            if(hitSound!=0xffu)playSystemSoundEffect(hitSound);
        }
        if(damageDisplayPending && displayWindow) {
            createDamageDisplayTask(this,pendingDamage,&world,1);
            pendingDamage=0;
            damageDisplayPending=false;
        }
    }

    // 0607CB5A is actor mode 2 (type 3). Its substate 0 waits for
    // engine flag 2000; substate 1 invokes the selected factory after
    // the OLD zero delay, then waits for the child task to finish.
    // Type 0 (0607C700) clears the slot's active bit without firing.
    bool updateAttack(bool engineReady) {
        using State=LagiPgoraiasActorLink::AttackState;
        if(attackExitPending) {
            attackExitPending=false;
            return true; // substate 2 returns to idle, no idle tick yet
        }
        if(link->attackState==State::Requested) {
            const auto byte=[](std::uint32_t ea){return readSaturnU8(g_BTL_A5->getSaturnPtr(ea));};
            const auto word=[](std::uint32_t ea){return readSaturnU16(g_BTL_A5->getSaturnPtr(ea));};
            const auto lng=[](std::uint32_t ea){return readSaturnU32(g_BTL_A5->getSaturnPtr(ea));};
            if(!lagi::readPgoraiasAttackCommand(link->attackDescriptor,byte,word,lng,attackCommand)) {
                link->attackState=State::Failed;
                return true;
            }
            if(!attackCommand.type) {
                link->attackState=State::Complete;
                return false;
            }
            // 0607C550 acknowledges in idle mode; 0607CB5A runs
            // on the NEXT update and gates on engine flag 2000.
            emitterFailed=false;
            waitAttackReady=true;
            link->attackState=State::Running;
            return false;
        }
        if(link->attackState==State::Running) {
            if(waitAttackReady) {
                if(engineReady){waitAttackReady=false;spawnEmitter=true;}
                return true;
            }
            if(spawnEmitter) {
                spawnEmitter=false;
                if(!lagiCreatePgoraiasAttackEmitter(this,models[0],attackCommand,emitter,emitterFailed))
                    link->attackState=State::Failed;
            } else if(emitterFailed) {
                link->attackState=State::Failed;
            } else if(!emitter) {
                link->attackState=State::Complete;
                attackExitPending=true;
            }
            return true;
        }
        return link->attackState==State::Failed;
    }

    // 0607C464 invokes the row's first callback after meter creation.
    // 0607C550 replaces this child on row changes, even when the callback
    // EA is unchanged. Only a changed row index triggers replacement.
    bool replaceAuxiliary(sSaturnPtr row) {
        if(auxiliary) {
            auxiliary->getTask()->markFinished();
            auxiliary=nullptr;
        }
        const auto callback=readSaturnU32(row);
        if(!callback)return true;
        if(callback!=0x06058B68 || models.size()!=1)return false;
        return lagiCreatePgoraiasAuxiliary(this,resources,world,models[0],auxiliary);
    }

    bool initialize() {
        if (!resources || !resources->m0_fileBundle || !resources->m4_vd1Allocation || !g_BTL_A5)return false;
        m0_fileBundle=resources->m0_fileBundle;
        m4_vd1Allocation=resources->m4_vd1Allocation;
        // 0607C464 calls the native model initializer with actor +8 and one
        // model, then 060719BC to register its hotpoint targetables.
        auto descriptor=g_BTL_A5->getSaturnPtr(0x060ADEC0);
        // This is the authored Pgoraias descriptor, not a generic Urchin
        // actor. Its hit-animation and gun/laser dodge entries are zero.
        // The target-strength bytes at +28 are NOT zero (01,01,32,01).
        // Reject changed descriptors for the unsupported branches.
        if(readSaturnU16(descriptor+2)!=0 || readSaturnU16(descriptor+4)!=0 ||
            readSaturnU32(descriptor+0x10)!=0 ||
            readSaturnU32(descriptor+0x14)!=0 ||
            readSaturnU8(descriptor+0x38)!=0)return false;
        for(unsigned i=0;i<quadrantStrength.size();++i)
            quadrantStrength[i]=readSaturnU8(descriptor+0x28+i);
        linearImpact=readSaturnS32(descriptor+0x30);
        angularImpact=readSaturnS32(descriptor+0x34);
        // Only the authored Pgoraias type-3 death path is implemented.
        if(readSaturnU8(descriptor+0x2c)!=3)return false;
        hitSound=readSaturnU8(descriptor+0x2d);
        deathSound=readSaturnU8(descriptor+0x2e);
        if (!lagiCreateBattleEnemyModels(this,m0_fileBundle,modelCount,models,
            descriptor+8,1))return false;
        // The firing factories and auxiliary task borrow these anchors.
        // Validate all required positions before registering battle targets.
        if(models[0].m44_hotpointData.size()!=10 ||
           models[0].m44_hotpointData[0].size()!=4 ||
           !LagiPgoraiasAuxiliary::hasAnchors(models[0]))return false;
        if (!lagiInitBattleEnemyModelTargets(this,0,models,targets,{}))return false;
        targetsRegistered=true;
        // 0607C3D0 receives the word at attack row +1C (0x40), then
        // consumes one RNG word to advance the authored animation 0..31 times.
        const auto row=g_BTL_A5->getSaturnPtr(0x060ADE78);
        const auto animation=readSaturnU16(row+0x1C);
        auto* idleAnimation=m0_fileBundle->getAnimation(animation);
        if(!idleAnimation)return false;
        initAnimation(&models[0],idleAnimation);
        const auto advance=randomNumber()&31u;
        for(unsigned i=0;i<advance;++i)stepAnimation(&models[0]);
        // 060688BC loads current HP from COMMON entry 21 and owns the meter
        // as a dragon child, so Delete must detach it explicitly.
        meter=createEnemyLifeMeterTask(&world,0,&health,
            readSaturnU8(descriptor));
        if(!meter)return false;
        return replaceAuxiliary(row);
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
        // 0607DC5A publishes world position before integrating idle
        // motion, steps animation before mode dispatch and refreshes the
        // target positions before the post-mode damage pass.
        stepAnimation(&self->models[0]);
        if(self->defeatPending) {
            self->finishDefeat();
            return;
        }
        // The formation descriptor fixes facing to 2; copy the shared
        // facing and idle row only at the native idle/freeze boundary.
        using A=LagiPgoraiasActorLink::AttackState;
        if(!self->attackExitPending && self->link->attackState!=A::Running &&
           !engine->m188_flags.m80) {
            const auto row=self->link->row;
            if(row>=2) {
                self->link->state=LagiPgoraiasActorLink::State::Failed;
                self->getTask()->markFinished();
                return;
            }
            if(row!=self->appliedRow) {
                const auto oldRow=g_BTL_A5->getSaturnPtr(0x060ADE78+36*self->appliedRow);
                const auto newRow=g_BTL_A5->getSaturnPtr(0x060ADE78+36*row);
                // Both authored idle animation keys are 40 hex. Do not
                // restart animation or consume RNG if the key is unchanged.
                if(readSaturnU16(oldRow+0x1c)!=readSaturnU16(newRow+0x1c))
                    initAnimation(&self->models[0],self->m0_fileBundle->getAnimation(
                        readSaturnU16(newRow+0x1c)));
                if(!self->replaceAuxiliary(newRow)) {
                    self->link->state=LagiPgoraiasActorLink::State::Failed;
                    self->getTask()->markFinished();
                    return;
                }
                self->appliedRow=row;
            }
            self->orientation=self->link->orientation;
            self->desiredRotation[1].m_value=s32(u32(self->orientation)<<26);
        }
        if(!self->updateAttack(bool(engine->m188_flags.m2000)))
            self->updateIdleMotion();
        if(self->link->attackState==LagiPgoraiasActorLink::AttackState::Failed) {
            self->link->state=LagiPgoraiasActorLink::State::Failed;
            self->getTask()->markFinished();
            return;
        }
        if(!lagiGarilMultiRefreshTargets(self->models)){
            self->link->state=LagiPgoraiasActorLink::State::Failed;
            self->getTask()->markFinished();
            return;
        }
        self->updateDamage(bool(engine->m188_flags.m1000));
        // 0607E04C: group facing and the engine's current quadrant
        // select one of four authored strength bytes using 060B4420.
        // 2D.1E will publish changes to group facing.
        if(!self->defeatPending) {
            auto& model=self->models[0];
            const auto strength=self->currentQuadrantStrength();
            for(unsigned i=0;i<model.m52_targetableCount;++i)
                model.m54_targetables[i].m60=static_cast<s8>(strength);
        }
        // 0607DC5A publishes the actor's group activity each scheduler pass;
        // the controller consumes and clears this heartbeat after its mode.
        self->link->alive=true;
    }
    static void Draw(LagiPgoraiasActor* self) {
        if(self->link && self->link->task==self &&
            self->link->state==LagiPgoraiasActorLink::State::Ready) {
            // 0607E5A0 uses the same relative-quadrant strength for the
            // one-draw conditional damage light flash.
            if(self->damageFlash)
                setupConditionalLightColor(self->currentQuadrantStrength());
            lagiDrawBattleEnemyModels(self->flags,self->lightColor,
                self->world,self->rotation,self->models);
            if(self->damageFlash) {
                clearLightColor();
                self->damageFlash=false;
            }
        }
    }
    static void Delete(LagiPgoraiasActor* self) {
        self->retireTargets();
        // 0607E63C: cancel only a meter still owned by the actor.
        // A defeated meter has already detached and owns its reward.
        lagiRetireBattleEnemyMeter(self->meter);
        if(self->link && self->link->task==self){
            self->link->task=nullptr;
            self->link->defeatPending=false;
            // A completed death has already published its last heartbeat.
            // Non-defeat teardown must not masquerade as a live member.
            if(self->link->state!=LagiPgoraiasActorLink::State::Defeated) {
                self->link->alive=false;
                if(self->link->attackState==LagiPgoraiasActorLink::AttackState::Running ||
                   self->link->attackState==LagiPgoraiasActorLink::AttackState::Requested)
                    self->link->attackState=LagiPgoraiasActorLink::AttackState::Failed;
                if(self->link->state!=LagiPgoraiasActorLink::State::Failed)
                    self->link->state=LagiPgoraiasActorLink::State::Retired;
            }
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
    // Publish ownership before Init so partial initialization can clear
    // its own mailbox in Delete, even if no model or meter was created.
    link.task=actor;
    for(unsigned axis=0;axis<3;++axis)actor->local[axis].m_value=position[axis];
    actor->rotation[1].m_value=facing;
    actor->orientation=static_cast<std::uint8_t>((std::uint32_t(facing)>>26)&3u);
    link.orientation=actor->orientation;
    actor->desiredLocal=actor->local;
    actor->desiredRotation=actor->rotation;
    if(!actor->initialize()){
        link.state=LagiPgoraiasActorLink::State::Failed;
        actor->getTask()->markFinished();return false;
    }
    link.state=LagiPgoraiasActorLink::State::Ready;link.alive=true;
    return true;
}

