// 06054078 owns the two actor tasks and NPC slot 8. Native dispatch
// uses the authored row only; source activation is not hardware acceptance.
#include "lagi/garil_gigralyph_initial_targets.h"
#include "lagi/garil_gigralyph_factory.h"
#include "lagi/garil_gigralyph_form_targets.h"
#include <memory>
#include "lagi/native_two_model_morph.h"
#include "lagi/lagi_render_bridge.h"
#include "processModel.h"
#include "lagi/garil_gigralyph_pose_runtime.h"
#include "lagi/garil_gigra_waypoints.h"
#include "lagi/garil_gigralyph_ambient.h"
#include "lagi/garil_gigralyph_hit_effect.h"
#include "lagi/garil_gigra_damage_runtime.h"
#include "lagi/garil_gigralyph_damage_runtime.h"
#include "lagi/garil_gigralyph_commands.h"
#include "lagi/garil_gigralyph_volley_motion.h"
#include "battle/battleGrid.h"
#include "battle/interpolators/vec2FPInterpolator.h"
#include "battle/battleDragon.h"
#include "battle/battleIntro.h"
#include "battle/particleEffect.h"
#include "battle/battleFormationIntroEffect.h"
#include "battle/battleDamageDisplay.h"
#include "audio/systemSounds.h"
#include "kernel/vdp1Allocator.h"
#include "lagi/garil_gigralyph_initial_models.h"
#include "lagi/native_task_disposal.h"
#include "lagi/native_linked_task_lookup.h"
#include "lagi/native_gigralyph_fault_cleanup.h"
#include "lagi/native_gigralyph_meter_transition.h"
#include "lagi/platform.h"
#include "lagi/native_battle_target_storage.h"
#include "heap.h"
#include "commonOverlay.h"
#include "battle/battleEngine.h"
#include "battle/battleEnemyLifeMeter.h"
#include "battle/battleManager.h"
#include "battle/battleTargetable.h"
#include "battle/battleOverlay_C.h"
#include "3dEngine.h"
#include "3dModels.h"
#include "trigo.h"
#include "mainMenuDebugTasks.h"

void setupConditionalLightColor(int);
void clearLightColor();
void playAnimationGenericSub0(s_3dModel*);
void playAnimationGenericSub1(s_3dModel*);
u32 updateAndInterpolateAnimation(s_3dModel*);

namespace {
template<std::size_t Count>
using GigralyphBattleTargets=lagi::BattleTargetStorage<sBattleTargetable,sVec3_FP,Count>;
template<std::size_t Count>
GigralyphBattleTargets<Count>* allocateGigralyphBattleTargets() {
    auto* overlay=gBattleManager?gBattleManager->m10_battleOverlay:nullptr;
    return lagi::allocateBattleTargetStorage<GigralyphBattleTargets<Count>>(overlay,
        [](s_workArea* owner,std::size_t bytes){return allocateHeapForTask(owner,static_cast<u32>(bytes));});
}
struct LagiGigralyphTargetGroup {
    // Gun/laser/cursor tasks borrow these addresses outside the actor tree.
    // Retain both records and positions until the overlay task heap drains.
    // Native +2F0/+300/+310 are separate buffers; +320 holds their count.
    sBattleTargetable* records{};
    sVec3_FP* positions{};
    std::array<s16,6> hitValues{};
    lagi::GigralyphInitialTargetGroup data{};
    unsigned registered{};
    bool retired{};

    bool validate(const s_3dModel& model,const lagi::GigralyphInitialTargetGroup& group) const {
        if(registered || records || retired || group.count>6 || !model.m40)return false;
        for(unsigned i=0;i<group.count;++i) {
            const auto& t=group.entries[i];
            if(t.bone>=model.m40->size() || t.bone>=model.m44_hotpointData.size())return false;
            const auto& bone=(*model.m40)[t.bone];
            if(t.point>=bone.m4_count || t.point>=bone.m0.size() ||
               t.point>=model.m44_hotpointData[t.bone].size())return false;
            const auto& p=bone.m0[t.point];
            if(u32(p.m0)!=t.flags || u32(p.m10)!=t.radiusBits)return false;
        }
        return true;
    }
    bool registerTargets(s_workAreaCopy* actor,s_battleEngine& engine,s_3dModel& model,
                         const lagi::GigralyphInitialTargetGroup& group,bool large) {
        if(!validate(model,group))return false;
        auto* storage=allocateGigralyphBattleTargets<6>();
        if(!storage)return false;
        records=storage->records.data();positions=storage->positions.data();
        data=group;
        for(unsigned i=0;i<data.count;++i) {
            const auto& t=data.entries[i];
            // Small actor has no separate randomized hit-value buffer.
            if(large)hitValues[i]=lagi::gigralyphInitialHitValue(
                [](){return randomNumber();},[](u32 a,u32 b){return performModulo2(a,b);});
            initTargetable(&records[i],actor,&positions[i],s32(t.radiusBits),t.flags,
                large?0:1,0,large?10:20);
            bool inserted=false;
            for(const auto& e:engine.m49C_enemies)
                if(e.m0_isActive!=-1 && e.m4_targetable==&records[i]){inserted=true;break;}
            if(!inserted)return false;
            ++registered;
        }
        model.m50_targetBoneCount=model.m12_numBones;
        model.m52_targetableCount=static_cast<u16>(registered);
        model.m54_targetables=records;
        model.m58_targetablePositions=positions;
        return true;
    }
    bool refresh(const s_3dModel& model) {
        if(retired || registered!=data.count)return false;
        for(unsigned i=0;i<registered;++i) {
            const auto& t=data.entries[i];
            if(t.bone>=model.m44_hotpointData.size() ||
               t.point>=model.m44_hotpointData[t.bone].size())return false;
        }
        for(unsigned i=0;i<registered;++i) {
            const auto& t=data.entries[i];
            positions[i]=model.m44_hotpointData[t.bone][t.point];
        }
        return true;
    }
    void retire() {
        if(retired)return;
        retired=true;
        for(unsigned i=0;i<registered;++i)deleteTargetable(&records[i]);
    }
};

lagi::GigralyphVec readGigralyphVector(const sVec3_FP& v) {
    return {v[0].asS32(),v[1].asS32(),v[2].asS32()};
}
sVec3_FP writeGigralyphVector(const lagi::GigralyphVec& v) {
    return {v[0],v[1],v[2]};
}

#include "lagi_gigralyph_hit_effect.inc"
#include "lagi_gigralyph_interpolated_draw.inc"

struct LagiGigralyphShared {
    // Named, typed equivalents of controller +EE/F0..FB. Large meter
    // writes the controller's HP; the smaller actor has independent HP.
    s16 largeHP{},cumulativeDamage{};
    s_workAreaCopy* controller{};
    sVec3_FP focus{};
    u8 introPhase{},command{},route{},signal{},holdSignal{},form{},quadrant{};
    u8 fa=1,fb=2,fc{},fd{},fe{},ff{},f5{},f6{},f7{},f8{};
    bool constructionReady{},fault{},smallRetired{};
};

bool spawnGigraParticle(s_workAreaCopy* owner,const lagi::GigraParticleSeed& seed);

struct LagiGigralyphLargeActor;
bool spawnGigralyphProjectile(LagiGigralyphLargeActor*,const sVec3_FP*,sBattleTargetable*,unsigned);
bool spawnGigralyphFallingObject(LagiGigralyphLargeActor*,const sVec3_FP*,unsigned);
bool spawnGigralyphVolley(LagiGigralyphLargeActor*,unsigned);

struct LagiGigralyphLargeActor : s_workAreaTemplateWithCopy<LagiGigralyphLargeActor> {
    LagiGigralyphShared* shared{};
    std::vector<s_3dModel> models;
    std::array<LagiGigralyphTargetGroup,4> groups{};
    std::array<std::unique_ptr<sHotpointBundle>,4> formHotpoints{};
    std::array<sVec3_FP,4> groupLocal{},groupScale{};
    lagi::GigralyphInitialMotion motion{};
    sVec3_FP world{};
    lagi::GigralyphVec rotation{},rotationVelocity{},rotationOffset{};
    u32 bobPhase{};
    s32 morphWeight=0x10000; // 0605A994/0605A996
    s16 tweenFrame{},tweenDuration{};
    sVec2FPInterpolator altitudeTween{};
    s32 turnRollPhase{},turnRollIncrement{},turnRollAmplitude{};
    u32 flags{};
    u8 mode{};
    sVec3_FP meterAnchor{};
    sEnemyLifeMeterTask* meter{};
    u32 nativeFrame{}; // Native +280, not formation running count.
    u8 modelForm=1,modelVariant=2; // Native +3BE current form / +3BF morph destination.
    s16 pendingDamage{};
    s16 reactionTimer{},reactionHold{};
    std::array<u32,4> groupFlags{};
    std::array<s16,4> formTimers{};
    sEnemyLifeMeterTask* auxiliaryMeter{};
    lagi::GigralyphCommand13 command13{};
    sVec3_FP cameraEyeRotation{},cameraTargetRotation{},cameraEyeVelocity{},cameraTargetVelocity{};
    sVec3_FP reactionPosition{};
    u8 completedProjectiles{}; // Native +3FD, shared by commands 8/11.
    s32 cameraEyeOffsetVelocity{}; // Native camera offset +428 Y velocity.
    const char* failureStage{}; // static diagnostic literals, not task-owned memory
    bool largeFailure(const char* stage) {
        if(!failureStage)failureStage=stage;
        return false;
    }
    void logLargeTransition(const char* event) const {
        lagi::platform::logging::writef("[GarilGigralyph] %s frame=%u form=%u modelForm=%u command=%u phase=%u signal=%u timer=%d hp=%d flags=%08X meters=%u/%u weight=%08X\n",
            event,unsigned(nativeFrame),unsigned(shared->form),unsigned(modelForm),unsigned(shared->command),
            unsigned(command13.phase),unsigned(shared->signal),int(formTimers[0]),int(shared->largeHP),unsigned(flags),
            unsigned(meter!=nullptr),unsigned(auxiliaryMeter!=nullptr),unsigned(morphWeight));
    }

    bool registerInitialTargets(s_battleEngine& engine,const lagi::GigralyphInitialTargets& data) {
        if(models.size()!=5 || unsigned(engine.m22C_dragonCurrentQuadrant)>=4)return false;
        for(unsigned i=0;i<groups.size();++i)
            if(!groups[i].validate(models[i+1],data.large[i]))return false;
        for(unsigned i=0;i<groups.size();++i)
            if(!groups[i].registerTargets(this,engine,models[i+1],data.large[i],true))return false;
        // 06059D60 occurs after all 19 registrations/RNG calls.
        for(unsigned i=0;i<groups.size();++i) {
            const auto weight=lagi::gigralyphInitialWeight(i,engine.m22C_dragonCurrentQuadrant,
                [](u32 ea){return readSaturnU8(g_BTL_A5_2->getSaturnPtr(ea));});
            for(unsigned j=0;j<groups[i].registered;++j)groups[i].records[j].m60=weight;
        }
        return true;
    }
    // Initial branch of 06059DEC with F9=0: no bob amplitude or phase step.
    bool initializeMotion(s_battleEngine& engine) {
        if(!shared || models.empty() || models[0].m2C_poseData.empty())return false;
        flags|=0x80;
        lagi::stepGigralyphInitialMotion(motion,readGigralyphVector(engine.mC_battleCenter),
            readGigralyphVector(models[0].m2C_poseData[0].m0_translation));
        world=writeGigralyphVector(motion.world);
        meterAnchor=writeGigralyphVector(motion.anchor);
        shared->focus=meterAnchor;
        mode=1;
        for(unsigned q=0;q<4;++q)engine.m45C_perQuadrantDragonSpeed[q]=
            readSaturnS32(g_BTL_A5_2->getSaturnPtr(0x060B08A4+16*modelForm+4*q));
        return true;
    }
    // Accounting seam for 0605C4E4, after the native per-hit callbacks.
    // Keep controller HP at its stable address for the dragon-owned meter.
    void accountHit(s16 damage) {
        lagi::GigralyphDamageState state{pendingDamage,shared->cumulativeDamage,shared->largeHP};
        lagi::accountGigralyphHit(state,damage);
        pendingDamage=state.pending;
        shared->cumulativeDamage=state.cumulative;
        shared->largeHP=state.hp;
    }
    lagi::GigralyphDamageDecision pendingDecision(bool displayGate) const {
        const auto ea=lagi::gigralyphThresholdEA(modelForm);
        const auto threshold=ea?readSaturnS16(gCommonFile->getSaturnPtr(ea)):s16(0);
        return lagi::gigralyphPendingDamage(
            {pendingDamage,shared->cumulativeDamage,shared->largeHP},
            flags,displayGate,modelForm,threshold);
    }
#include "lagi_gigralyph_damage.inc"
#include "lagi_gigralyph_meter_transition.inc"
#include "lagi_gigralyph_animation.inc"
#include "lagi_gigralyph_morph.inc"
#include "lagi_gigralyph_form_state.inc"
#include "lagi_gigralyph_command13.inc"
#include "lagi_gigralyph_command14.inc"
#include "lagi_gigralyph_command2.inc"
#include "lagi_gigralyph_command3.inc"
#include "lagi_gigralyph_command5.inc"
#include "lagi_gigralyph_command4.inc"
#include "lagi_gigralyph_command1.inc"
#include "lagi_gigralyph_command6.inc"
#include "lagi_gigralyph_command12.inc"
#include "lagi_gigralyph_command15.inc"
#include "lagi_gigralyph_projectile_commands.inc"
#include "lagi_gigralyph_form_transition1.inc"
#include "lagi_gigralyph_form_transition2.inc"

    // 0605A2E0 uses world target positions from the previous engine pass.
    // The actual mode-1 Update must call this after its command handler.
    bool stepAmbientEffects() {
        return lagi::stepGigralyphAmbient(modelForm,shared->command,
            [&](unsigned group){return groups[group].registered;},
            [&](unsigned group,unsigned index){return readGigralyphVector(groups[group].records[index].m10_position);},
            [](){return randomNumber();},[](u32 n,u32 r){return performModulo2(n,r);},
            [&](const lagi::GigraParticleSeed& seed){return spawnGigraParticle(this,seed);});
    }
    // Common tail of 0605B0A2. The caller must run the actual command
    // and damage/movement callbacks in their authored order before/after
    // this transform step. Not a substitute for actor mode dispatch.
    bool stepBodyPose(s_battleEngine& engine) {
        if(!shared || models.size()!=5 || models[0].m2C_poseData.empty())return false;
        lagi::stepGigralyphBody(motion,bobPhase,shared->form,
            readGigralyphVector(engine.mC_battleCenter),
            readGigralyphVector(models[0].m2C_poseData[0].m0_translation),
            [](u32 phase){return getSin(phase).asS32();});
        world=writeGigralyphVector(motion.world);
        meterAnchor=writeGigralyphVector(motion.anchor);
        shared->focus=meterAnchor;
        lagi::stepGigralyphRotation(rotation,rotationVelocity,
            readGigralyphVector(engine.m18),rotationOffset);
        return true;
    }
#include "lagi_gigralyph_large_update.inc"

    // 0605B654/0605B216: translate by +74 anchor, rotate by +80,
    // then per-group position and scales. +230 core is a pose driver,
    // NOT a fifth visible model. Refresh targets only after the body draws.
    static void Draw(LagiGigralyphLargeActor* self) {
        if(!self->shared || !self->shared->constructionReady || self->shared->fault ||
           self->models.size()!=5 || self->modelForm>4)return;
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* engine=overlay->m4_battleEngine;
        const auto rot=writeGigralyphVector(self->rotation);
        const bool flash=(self->flags&0x800000u)!=0;
        if(flash)setupConditionalLightColor(readSaturnU8(g_BTL_A5_2->getSaturnPtr(
            0x060B0854+16*self->modelForm+unsigned(engine->m22C_dragonCurrentQuadrant))));
        pushCurrentMatrix();
        translateCurrentMatrix(self->meterAnchor);
        rotateCurrentMatrixYXZ(rot);
        for(unsigned i=0;i<self->groups.size();++i) {
            pushCurrentMatrix();
            translateCurrentMatrix(self->groupLocal[i]);
            scaleCurrentMatrixRow0(self->groupScale[i][0].asS32());
            scaleCurrentMatrixRow1(self->groupScale[i][1].asS32());
            scaleCurrentMatrixRow2(self->groupScale[i][2].asS32());
            auto& model=self->models[i+1];
            lagiGigralyphDrawBodyModel(model);
            popMatrix();
        }
        popMatrix();
        // 0605C3B8 copies the newly drawn view-space hotpoints.
        for(unsigned i=0;i<self->groups.size();++i)
            if(!self->groups[i].refresh(self->models[i+1])) {
                self->shared->fault=true;self->logLargeTransition("draw.hotpoints");
            }
        if(flash){self->flags&=~0x800000u;clearLightColor();}
        // 0605B2C8: floor - 5000 is the authored visibility gate.
        // Static shadow hierarchies must not overwrite live hotpoints.
        if(self->shared->fault || !overlay->mC_targetSystem ||
           self->meterAnchor[1].asS32()<=lagi::formationSubtract(
               overlay->mC_targetSystem->m204_cameraMaxAltitude,0x5000))return;
        for(unsigned i=0;i<self->groups.size();++i) {
            auto key=lagi::gigralyphShadowModel(i,self->modelForm,
                [](u32 ea){return readSaturnU16(g_BTL_A5_2->getSaturnPtr(ea));},
                [](u32 ea){return readSaturnU32(g_BTL_A5_2->getSaturnPtr(ea));});
            if(!key.hierarchy || !key.pose){self->shared->fault=true;self->logLargeTransition("draw.shadow");return;}
            sVec3_FP pos;
            for(unsigned axis=0;axis<3;++axis)pos[axis].m_value=lagi::formationAdd(
                self->meterAnchor[axis].asS32(),self->groupLocal[i][axis].asS32());
            pos[1]=0;
            pushCurrentMatrix();
            translateCurrentMatrix(pos);
            scaleCurrentMatrixRow1(0);
            rotateCurrentMatrixYXZ(rot);
            LCSItemBox_DrawType0Sub0(self->m0_fileBundle,key.hierarchy,key.pose);
            popMatrix();
        }
    }
    // 0605B068 passes +74 (meter anchor) and controller +EE.
    bool attachInitialMeter() {
        if(!shared || meter)return false;
        meter=createEnemyLifeMeterTask(&meterAnchor,0,&shared->largeHP,24);
        return meter!=nullptr;
    }
    static void Delete(LagiGigralyphLargeActor* self) {
        for(auto& group:self->groups)group.retire();
        lagi::tasks::cancelLinkedWorkArea(self->meter,lagi::tasks::find_linked_work_area_task);
        lagi::tasks::cancelLinkedWorkArea(self->auxiliaryMeter,lagi::tasks::find_linked_work_area_task);
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,&Delete};
        return &definition;
    }
};

// 06055F18: shared actor-sibling effects, using slot 8. Types 1/11
// (also 2/12) use animation completion, 6..8 use a ballistic timer, 13 uses both
// ballistic integration and animation advancement (timer owns retirement).
struct LagiGigraParticle : s_workAreaTemplateWithCopy<LagiGigraParticle> {
    lagi::GigraParticleMotion motion{};
    sAnimatedQuad quad{};
    s32 scale=0x10000;
    bool timed{},animated{};
    static void Update(LagiGigraParticle* self) {
        bool done=false;
        if(self->timed) {
            lagi::integrateGigraParticle(self->motion);
            if(self->animated)sGunShotTask_UpdateSub4(&self->quad);
            done=lagi::retireGigraTimedParticle(self->motion);
        } else {
            done=(sGunShotTask_UpdateSub4(&self->quad)&2)!=0;
            lagi::integrateGigraParticle(self->motion);
        }
        if(done)self->getTask()->markFinished();
    }
    static void Draw(LagiGigraParticle* self) {
        auto pos=writeGigralyphVector(self->motion.position);
        vdp1DrawQuadScaled(&self->quad,&pos,self->scale);
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,nullptr};
        return &definition;
    }
};
// Return false only for missing required resource/descriptor. Original task
// allocation failure skips the particle and its factory RNG, not the hit.
bool spawnGigraParticle(s_workAreaCopy* owner,const lagi::GigraParticleSeed& seed) {
    const auto config=lagi::gigraParticleConfig(seed.type);
    if(!config.quad || !owner || !owner->m4_vd1Allocation || !g_BTL_A5_2)return false;
    auto* quad=lagiNativeBattleParticleQuad(g_BTL_A5_2->getSaturnPtr(config.quad));
    if(!quad || quad->empty() || (!config.animated && quad->size()!=1))return false;
    auto* task=createSiblingTaskWithCopy<LagiGigraParticle>(owner);
    if(!task)return true;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigraParticle*>(p);});
    const auto init=lagi::initGigraParticle(seed,[](){return randomNumber();},
        [](u32 n,u32 r){return performModulo2(n,r);});
    task->motion=init.motion;task->scale=init.scale;
    task->timed=config.timed;task->animated=config.animated;
    particleInitSub(&task->quad,owner->m4_vd1Allocation->m4_vdp1Memory,quad);
    return true;
}

#include "lagi_gigralyph_projectile.inc"
#include "lagi_gigralyph_falling_object.inc"
#include "lagi_gigralyph_volley_projectile.inc"
#include "lagi_gigralyph_volley.inc"

struct LagiGigraSmallActor : s_workAreaTemplateWithCopy<LagiGigraSmallActor> {
    LagiGigralyphShared* shared{};
    s_3dModel model{};
    LagiGigralyphTargetGroup targets{};
    sVec3_FP meterAnchor{};
    lagi::GigraDamageState damage{};
    lagi::GigraInitialMotion motion{};
    lagi::GigraWaypointState waypoint{};
    s16 effectTimer{},holdTimer{};
    sVec3_FP flashPosition{};
    sVec3_FP rotation{},desiredRotation{};
    lagi::GigralyphVec rotationVelocity{},desiredRotationVelocity{};
    u32 flags{},bobPhase{};
    u16 meshFrame{};
    u8 mode{};
    sEnemyLifeMeterTask* meter{};
    void initializeMotion(s_battleEngine& engine) {
        motion=lagi::initialGigraMotion(readGigralyphVector(engine.mC_battleCenter));
        meterAnchor=writeGigralyphVector(motion.world);
        rotation=desiredRotation=writeGigralyphVector(motion.rotation);
        mode=1;
    }
    // 060591EA: called from mode 1 after the signal/timed-hold gate.
    void stepWaypoint() {
        lagi::stepGigraWaypoint(waypoint,motion.local,shared->form,shared->command,shared->route,
            [](u32 ea){return readSaturnU32(g_BTL_A5_2->getSaturnPtr(ea));},
            [](u32 count){return performModulo2(count,randomNumber());},
            [](u32 phase){return getCos(phase).asS32();});
    }
    bool emitParticles(s_battleEngine& engine,const sVec3_FP& position,bool command,bool burst,unsigned count) {
        for(unsigned i=0;i<count;++i) {
            const auto seed=lagi::sampleGigraParticle(readGigralyphVector(position),
                readGigralyphVector(engine.m1A0_battleAutoScrollDelta),command,burst,
                [](){return randomNumber();},[](u32 n,u32 r){return performModulo2(n,r);});
            if(!spawnGigraParticle(this,seed))return false;
        }
        return true;
    }
    // 0605921A: two command-2 effects each pass, or one ambient
    // effect when OLD signed counter >2. Both use the prior world pose.
    bool stepEffects(s_battleEngine& engine) {
        if(shared->form>1)return true;
        if(shared->command==2)return emitParticles(engine,meterAnchor,true,false,2);
        const auto old=effectTimer;
        effectTimer=lagi::gigraSignedWord(effectTimer+1);
        if(old<=2)return true;
        effectTimer=0;
        return emitParticles(engine,meterAnchor,false,false,1);
    }
    // 06058920..060589E4. Caller invokes the command's actual local
    // motion first, then this common pose tail, then damage and frame tick.
    bool stepBodyPose(s_battleEngine& engine,s32 floor) {
        if(!shared)return false;
        motion.world=lagi::stepGigraWorld(motion.local,readGigralyphVector(engine.mC_battleCenter),
            floor,bobPhase,[](u32 phase){return getSin(phase).asS32();});
        meterAnchor=writeGigralyphVector(motion.world);
        auto r=readGigralyphVector(rotation),d=readGigralyphVector(desiredRotation);
        lagi::GigralyphVec base{};
        for(unsigned i=0;i<3;++i)base[i]=readSaturnS32(g_BTL_A5_2->getSaturnPtr(0x060B0800+4*i));
        lagi::stepGigraRotation(r,d,rotationVelocity,desiredRotationVelocity,base);
        rotation=writeGigralyphVector(r);desiredRotation=writeGigralyphVector(d);
        return true;
    }
    // 060589EA increments and wraps the mesh index AFTER damage processing.
    void advanceMeshFrame() { if(++meshFrame>=40)meshFrame=0; }
    static void Draw(LagiGigraSmallActor* self) {
        if(!self->shared || !self->shared->constructionReady || self->shared->fault)return;
        if(self->meshFrame>=40){self->shared->fault=true;return;}
        const bool flash=(self->flags&0x800000u)!=0;
        if(flash)setupConditionalLightColor(20);
        pushCurrentMatrix();
        translateCurrentMatrix(self->meterAnchor);
        rotateCurrentMatrixYXZ(self->rotation);
        self->model.mC_modelIndexOffset=readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFC64+2*self->meshFrame));
        self->model.m18_drawFunction(&self->model);
        popMatrix();
        if(!self->targets.refresh(self->model))self->shared->fault=true;
        if(flash){self->flags&=~0x800000u;clearLightColor();}
        if(self->shared->fault)return;
        auto pos=self->meterAnchor;pos[1]=0;
        pushCurrentMatrix();
        translateCurrentMatrix(pos);
        scaleCurrentMatrixRow1(0);
        rotateCurrentMatrixYXZ(self->rotation);
        LCSItemBox_DrawType0Sub0(self->m0_fileBundle,
            readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFAB4)),
            readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFAB8)));
        popMatrix();
    }
    // 060586E4..06058702: no initial meter in controller form 0.
    // This adapter retains the conditional for the later authored activation.
    bool attachInitialMeter() {
        if(!shared)return false;
        if(shared->form!=1)return true;
        if(meter)return false;
        meter=createEnemyLifeMeterTask(&meterAnchor,0,&damage.hp,23);
        return meter!=nullptr;
    }
    // 06058BDA: preserve target traversal, effect RNG, impact, sound,
    // signed HP accounting and the controller/meter handoff in that order.
    bool updateDamage(s_battleEngine& engine) {
        using A=lagi::GigraDamageAction;
        if(lagi::gigraDamageBlocked(flags))return true;
        bool hit=false;
        for(unsigned i=0;i<targets.registered;++i) {
            auto& target=targets.records[i];
            if(!lagi::gigraAcceptHit(flags,target.m50_flags))continue;
            hit=true;
            const auto e=lagi::beginGigraHit(damage,target.m50_flags,u8(target.m5E_impactForce),shared->form);
            if(e.burst && !emitParticles(engine,target.m28,false,true,30))return false;
            if(e.particle) {
                // 0607B7DC type 1, overlay !=1 -> table index 4 in
                // 060B4514. The generic hit effect belongs to slot 0.
                if(dramAllocatorEnd.empty())return false;
                auto* resource=dramAllocatorEnd[0].mC_fileBundle;
                auto* quad=lagiNativeBattleParticleQuad(readSaturnEA(g_BTL_A5_2->getSaturnPtr(0x060B4514+16)));
                if(!resource || !resource->m4_vd1Allocation || !quad || quad->empty())return false;
                createParticleEffect(resource,quad,&target.m28,nullptr,nullptr,0x10000,nullptr,0);
            }
            if(e.flash) {flags|=0x800000u;flashPosition=*target.m4_pPosition;}
            for(unsigned axis=0;axis<3;++axis)desiredRotation[axis].m_value=lagi::formationAdd(
                desiredRotation[axis].asS32(),lagi::gigraImpactAngle(target.m34_impactVector[axis].asS32()));
            playSystemSoundEffect(0x6f);
            lagi::accountGigraHit(damage,target.m58);
            if(e.hitNumber)createHitSparkEffect(this,target,0);
        }
        if(hit && shared->form==1) {
            if(!meter)return false;
            meter->m31|=2;
        }
        const auto action=lagi::gigraPendingDamage(damage,flags,bool(engine.m188_flags.m1000),shared->form);
        if(action==A::RecreateMeter) {
            // 06058EAE: this is an actor/controller transition, not defeat.
            if(meter || !gCommonFile)return false;
            shared->signal=7;
            damage.hp=readSaturnS16(gCommonFile->getSaturnPtr(0x00201852));
            meter=createEnemyLifeMeterTask(&meterAnchor,0,&damage.hp,23);
            if(!meter)return false;
            playSystemSoundEffect(0x6d);
        } else if(action==A::Display || action==A::DisplayAndSignal) {
            createDamageDisplayTask(this,damage.pending,&meterAnchor,1);
            if(action==A::DisplayAndSignal) {
                if(!meter)return false;
                shared->signal=1;flags|=0x80000000u;
                // Dragon-owned meter retires independently after awarding
                // the native reward. Do not retain a stale task pointer.
                static s16 defeatedHP=0;
                meter->m24=&defeatedHP;meter->m10=meterAnchor;meter->m0=nullptr;
                meter->m31|=9;meter=nullptr;
            }
        }
        lagi::finishGigraPendingDamage(damage,action);
        return true;
    }
    static void Update(LagiGigraSmallActor* self) {
        if(!self->shared || !self->shared->constructionReady || self->shared->fault)return;
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* engine=overlay->m4_battleEngine;
        if(!overlay->mC_targetSystem){self->shared->fault=true;return;}
        if(self->mode==1) {
            if(self->shared->signal==5) {
                self->mode=5;
                lagi::platform::logging::writef("[GarilGigralyph] Gigra consumption signal=5 targets=%u\n",unsigned(self->targets.registered));
                for(unsigned i=0;i<self->targets.registered;++i)
                    if(!self->emitParticles(*engine,*getBattleTargetablePosition(self->targets.records[i]),false,true,30)) {
                        lagi::platform::logging::writef("[GarilGigralyph] Gigra consumption particle failure target=%u\n",i);
                        self->shared->fault=true;return;
                    }
            } else {
                bool hold=false;
                if(self->flags&0x20000000u) {
                    const auto old=self->holdTimer;
                    self->holdTimer=lagi::gigraSignedWord(old-1);
                    hold=old>=0;
                    if(!hold){self->flags&=~0x20000000u;self->shared->holdSignal=0;}
                }
                if(!hold) {
                    self->stepWaypoint();
                    if(!self->stepEffects(*engine)){self->shared->fault=true;return;}
                }
            }
        } else if(self->mode==5) {
            self->getTask()->markFinished();
        } else if(self->mode!=0 && self->mode!=3 && self->mode!=4) {
            self->shared->fault=true;return;
        }
        if(!self->stepBodyPose(*engine,overlay->mC_targetSystem->m204_cameraMaxAltitude) ||
           !self->updateDamage(*engine)) {self->shared->fault=true;return;}
        self->advanceMeshFrame();
    }
    static void Delete(LagiGigraSmallActor* self) {
        self->targets.retire();
        if(self->shared)self->shared->smallRetired=true;
        lagi::tasks::cancelLinkedWorkArea(self->meter,lagi::tasks::find_linked_work_area_task);
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,&Delete};
        return &definition;
    }
};

struct LagiGigralyphConstruction : s_workAreaTemplateWithCopy<LagiGigralyphConstruction> {
    lagi::GigralyphInitialRig rig{};
    lagi::GigralyphInitialTargets targetData{};
    LagiGigralyphShared shared{};
    npcFileDeleter* resource{};
    LagiGigralyphLargeActor* large{};
    LagiGigraSmallActor* small{};
    bool failed{},failureContained{};
    sVec3_FP introEyeOffset{},introEyeVelocity{},introEyeRotation{},introEyeAngularVelocity{};
    sVec3_FP introTargetOffset{},introTargetVelocity{},introTargetRotation{},introTargetAngularVelocity{};
    s16 introTimers[2]{};
    sFormationIntroEffectTask* introDialogue{};
    u32 formationArgument{}; // native +64
    u8 formationIndex{}; // native +18
    u8 mode{}; // native controller +70
#include "lagi_gigralyph_controller_completion.inc"
#include "lagi_gigralyph_controller_form1.inc"
#include "lagi_gigralyph_controller_form2.inc"
#include "lagi_gigralyph_controller_form3.inc"
#include "lagi_gigralyph_controller_form4.inc"
#include "lagi_gigralyph_controller_intro.inc"
#include "lagi_gigralyph_controller_update.inc"

    bool initialize(s_battleEngine& engine) {
        if(!gCommonFile || unsigned(engine.m22C_dragonCurrentQuadrant)>=4)return false;
        if(!lagiAcquireGigralyphResources(this,rig,resource) ||
           !lagi::readGigralyphInitialTargets(rig,[](u32 ea){return readSaturnU32(g_BTL_A5_2->getSaturnPtr(ea));},targetData))return false;
        shared.controller=this;
        shared.f7=shared.quadrant=engine.m22C_dragonCurrentQuadrant; // native +F7 at 060540EE
        // 060540FC loads word at 00201858+2; the large meter later sets
        // this to COMMON enemy 24's HP. Do not invent a starting HP here.
        shared.largeHP=readSaturnS16(gCommonFile->getSaturnPtr(0x0020185A));
        unsigned needed=targetData.small.count,enabled=targetData.small.count;
        for(const auto& group:targetData.large) {
            needed+=group.count;
            for(unsigned i=0;i<group.count;++i)enabled+=(group.entries[i].flags&1)==0;
        }
        unsigned free=0;
        for(const auto& e:engine.m49C_enemies)free+=e.m0_isActive==-1;
        if(free<needed || unsigned(engine.m498_numEnemies)+enabled>engine.m49C_enemies.size())return false;
        // Both actors are descendants of the resource task on Vita, so
        // actor Delete runs before the slot-8 bundle is released.
        large=createSubTaskWithCopy<LagiGigralyphLargeActor>(resource);
        if(!large)return false;
        lagi::tasks::register_work_area_disposer(large,[](void* p){delete static_cast<LagiGigralyphLargeActor*>(p);});
        large->shared=&shared;
        if(!lagiInitGigralyphLargeModels(large,resource,rig,large->models))return false;
        for(unsigned i=0;i<large->groupLocal.size();++i) {
            for(unsigned axis=0;axis<3;++axis)
                large->groupLocal[i][axis].m_value=lagi::formationSignedBits(rig.groups[i].localPositionBits[axis]);
            large->groupScale[i]={0x10000,0x10000,0x10000};
        }
        if(!large->registerInitialTargets(engine,targetData) ||
           !large->initializeMotion(engine) || !large->attachInitialMeter())return false;
        // 0605B078 -> 06064B12 sets all danger quadrants, then 06059A1A
        // copies the initial form altitude table before the small factory.
        battleEngine_FlagQuadrantBitForDanger(0xf);
        for(unsigned q=0;q<4;++q)engine.m364_perQuadrantDragonAltitude[q]=
            readSaturnS32(g_BTL_A5_2->getSaturnPtr(0x060AFDDC+4*q));
        small=createSubTaskWithCopy<LagiGigraSmallActor>(resource);
        if(!small)return false;
        lagi::tasks::register_work_area_disposer(small,[](void* p){delete static_cast<LagiGigraSmallActor*>(p);});
        small->shared=&shared;
        if(!lagiInitGigraInitialModel(small,resource,rig,small->model) ||
           !small->targets.registerTargets(small,engine,small->model,targetData.small,false))return false;
        small->initializeMotion(engine);
        if(!small->targets.refresh(small->model))return false;
        if(!small->attachInitialMeter())return false;
        shared.constructionReady=true;
        return true;
    }
    static void Update(LagiGigralyphConstruction* self) {
        auto* overlay=gBattleManager?gBattleManager->m10_battleOverlay:nullptr;
        auto* engine=overlay?overlay->m4_battleEngine:nullptr;
        if(!engine)return; // overlay teardown owns this task tree
        if(self->failed)self->shared.fault=true;
        const auto previousCommand=self->shared.command;
        const auto previousForm=self->shared.form;
        const auto okay=self->stepControllerNativeFrame(*engine);
        if((previousCommand==6 || previousCommand==7 || self->shared.command==6 || self->shared.command==7) &&
           (previousCommand!=self->shared.command || previousForm!=self->shared.form))
            lagi::platform::logging::writef("[GarilGigralyph] controller command=%u->%u form=%u->%u mode=%u signal=%u f5=%u hp=%d attackDone=%u\n",
                unsigned(previousCommand),unsigned(self->shared.command),unsigned(previousForm),unsigned(self->shared.form),
                unsigned(self->mode),unsigned(self->shared.signal),unsigned(self->shared.f5),int(self->shared.largeHP),
                unsigned(engine->m188_flags.m100_attackAnimationFinished));
        if(!okay) {
            self->failed=self->shared.fault=true;
            lagi::containGigralyphFault(self->failureContained,
                [&] {
                    if(overlay->m8_gridTask && overlay->m10_inBattleDebug &&
                       lagi::gigralyphOwnsFaultCamera(*engine,self->mode,self->shared.introPhase)) {
                        battleEngine_restoreCameraDefault();
                        battleEngine_resetBattleCameraPreset();
                        self->resetControllerCameraReferences(*overlay->m8_gridTask);
                    }
                },
                [&] {lagi::tasks::cancelLinkedWorkArea(self->introDialogue,lagi::tasks::find_linked_work_area_task);},
                [&] {lagi::tasks::cancelLinkedWorkArea(self->resource,lagi::tasks::find_linked_work_area_task);},
                [&] {lagi::platform::logging::writef("[GarilGigralyph] initialization/runtime failure mode=%u form=%u command=%u intro=%u; holding encounter without victory\n",
                    unsigned(self->mode),unsigned(self->shared.form),unsigned(self->shared.command),unsigned(self->shared.introPhase));});
        }
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,nullptr,nullptr};
        return &definition;
    }
};

} // internal task types

s_workAreaCopy* lagiCreateGigralyphFormation(s_workAreaCopy* owner,u32 argument,u32 rowIndex) {
    if(!owner || !gBattleManager || !gBattleManager->m10_battleOverlay ||
       !gBattleManager->m10_battleOverlay->m4_battleEngine)return nullptr;
    auto* task=createSubTaskWithCopy<LagiGigralyphConstruction>(owner);
    if(!task)return nullptr;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigralyphConstruction*>(p);});
    task->formationArgument=argument;
    task->formationIndex=static_cast<u8>(rowIndex);
    auto& engine=*gBattleManager->m10_battleOverlay->m4_battleEngine;
    // Failure still creates a scheduled controller to retain activity.
    const bool valid=g_BTL_A5_2 && engine.m3B0_subBattleId==0 && engine.m3CC &&
        lagi::gigralyphFactoryArgumentsValid(argument,rowIndex,
            [](u32 ea){return readSaturnU32(g_BTL_A5_2->getSaturnPtr(ea));});
    task->failed=!valid || !task->initialize(engine);
    if(task->failed)
        lagi::tasks::cancelLinkedWorkArea(task->resource,lagi::tasks::find_linked_work_area_task);
    return task;
}
