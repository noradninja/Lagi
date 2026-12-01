// 06054078 owns the two actor tasks and NPC slot 8. Construction only:
// do not connect this entry to BTL_A5_2_data until the actor/controller
// updates, draw paths, meter transitions and scripted result are integrated.
#include "lagi/garil_gigralyph_initial_targets.h"
#include "lagi/garil_gigralyph_initial_motion.h"
#include "lagi/garil_gigralyph_initial_models.h"
#include "lagi/native_task_disposal.h"
#include "commonOverlay.h"
#include "battle/battleEngine.h"
#include "battle/battleEnemyLifeMeter.h"
#include "battle/battleManager.h"
#include "battle/battleTargetable.h"
#include "mainMenuDebugTasks.h"

namespace {
struct LagiGigralyphTargetGroup {
    // Stable storage: never move a registered group, or resize its arrays.
    // Native +2F0/+300/+310 are separate buffers; +320 holds their count.
    std::array<sBattleTargetable,6> records{};
    std::array<sVec3_FP,6> positions{};
    std::array<s16,6> hitValues{};
    lagi::GigralyphInitialTargetGroup data{};
    unsigned registered{};
    bool retired{};

    bool validate(const s_3dModel& model,const lagi::GigralyphInitialTargetGroup& group) const {
        if(registered || retired || group.count>records.size() || !model.m40)return false;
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
        model.m54_targetables=records.data();
        model.m58_targetablePositions=positions.data();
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

struct LagiGigralyphShared {
    // Named, typed equivalents of controller +EE/F0..FB. Large meter
    // writes the controller's HP; the smaller actor has independent HP.
    s16 largeHP{};
    sVec3_FP focus{};
    u8 introPhase{},command{},signal{},form{},quadrant{};
    u8 fa=1,fb=2;
};

struct LagiGigralyphLargeActor : s_workAreaTemplateWithCopy<LagiGigralyphLargeActor> {
    LagiGigralyphShared* shared{};
    std::vector<s_3dModel> models;
    std::array<LagiGigralyphTargetGroup,4> groups{};
    std::array<sVec3_FP,4> groupLocal{},groupScale{};
    lagi::GigralyphInitialMotion motion{};
    sVec3_FP world{};
    u32 flags{};
    u8 mode{};
    sVec3_FP meterAnchor{};
    sEnemyLifeMeterTask* meter{};
    u8 modelForm=1,modelVariant=2;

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
    // 0605B068 passes +74 (meter anchor) and controller +EE.
    bool attachInitialMeter() {
        if(!shared || meter)return false;
        meter=createEnemyLifeMeterTask(&meterAnchor,0,&shared->largeHP,24);
        return meter!=nullptr;
    }
    static void Delete(LagiGigralyphLargeActor* self) {
        for(auto& group:self->groups)group.retire();
        if(self->meter){self->meter->getTask()->markFinished();self->meter=nullptr;}
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,nullptr,nullptr,&Delete};
        return &definition;
    }
};

struct LagiGigraSmallActor : s_workAreaTemplateWithCopy<LagiGigraSmallActor> {
    LagiGigralyphShared* shared{};
    s_3dModel model{};
    LagiGigralyphTargetGroup targets{};
    sVec3_FP meterAnchor{};
    s16 health=600;
    lagi::GigraInitialMotion motion{};
    sVec3_FP rotation{},desiredRotation{};
    u8 mode{};
    sEnemyLifeMeterTask* meter{};
    void initializeMotion(s_battleEngine& engine) {
        motion=lagi::initialGigraMotion(readGigralyphVector(engine.mC_battleCenter));
        meterAnchor=writeGigralyphVector(motion.world);
        rotation=desiredRotation=writeGigralyphVector(motion.rotation);
        mode=1;
    }
    // 060586E4..06058702: no initial meter in controller form 0.
    // This adapter retains the conditional for the later authored activation.
    bool attachInitialMeter() {
        if(!shared)return false;
        if(shared->form!=1)return true;
        if(meter)return false;
        meter=createEnemyLifeMeterTask(&meterAnchor,0,&health,23);
        return meter!=nullptr;
    }
    static void Delete(LagiGigraSmallActor* self) {
        self->targets.retire();
        if(self->meter){self->meter->getTask()->markFinished();self->meter=nullptr;}
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,nullptr,nullptr,&Delete};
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
    bool failed{};

    bool initialize(s_battleEngine& engine) {
        if(!gCommonFile || unsigned(engine.m22C_dragonCurrentQuadrant)>=4)return false;
        if(!lagiAcquireGigralyphResources(this,rig,resource) ||
           !lagi::readGigralyphInitialTargets(rig,[](u32 ea){return readSaturnU32(g_BTL_A5_2->getSaturnPtr(ea));},targetData))return false;
        shared.quadrant=engine.m22C_dragonCurrentQuadrant;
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
        return small->attachInitialMeter();
    }
    static void Update(LagiGigralyphConstruction* self) {
        // Incomplete construction path is never dispatched. Hold the
        // formation count if exercised by a diagnostic; no fake victory.
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        ++engine->m3B2_numBattleFormationRunning;
        if(self->failed && self->resource) {
            self->resource->getTask()->markFinished();
            self->resource=nullptr;
        }
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,nullptr,nullptr};
        return &definition;
    }
};

// Internal construction seam, not the public overlay factory. Do not call
// until both complete actor update/draw paths and controller modes exist.
[[maybe_unused]] LagiGigralyphConstruction* createGigralyphConstructionTasks(s_workAreaCopy* owner) {
    if(!owner || !gBattleManager || !gBattleManager->m10_battleOverlay ||
       !gBattleManager->m10_battleOverlay->m4_battleEngine)return nullptr;
    auto* task=createSubTaskWithCopy<LagiGigralyphConstruction>(owner);
    if(!task)return nullptr;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigralyphConstruction*>(p);});
    task->failed=!task->initialize(*gBattleManager->m10_battleOverlay->m4_battleEngine);
    if(task->failed && task->resource) {
        task->resource->getTask()->markFinished();
        task->resource=nullptr;
    }
    return task;
}
}
