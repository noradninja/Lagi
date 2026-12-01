// 06054078 owns the two actor tasks and NPC slot 8. Partial runtime:
// do not connect this entry to BTL_A5_2_data until the actor/controller
// updates, draw paths, meter transitions and scripted result are integrated.
#include "lagi/garil_gigralyph_initial_targets.h"
#include "lagi/garil_gigralyph_pose_runtime.h"
#include "lagi/garil_gigra_waypoints.h"
#include "lagi/garil_gigralyph_initial_models.h"
#include "lagi/native_task_disposal.h"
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
    u8 introPhase{},command{},route{},signal{},form{},quadrant{};
    u8 fa=1,fb=2;
    bool constructionReady{},fault{};
};

struct LagiGigralyphLargeActor : s_workAreaTemplateWithCopy<LagiGigralyphLargeActor> {
    LagiGigralyphShared* shared{};
    std::vector<s_3dModel> models;
    std::array<LagiGigralyphTargetGroup,4> groups{};
    std::array<sVec3_FP,4> groupLocal{},groupScale{};
    lagi::GigralyphInitialMotion motion{};
    sVec3_FP world{};
    lagi::GigralyphVec rotation{},rotationVelocity{},rotationOffset{};
    u32 bobPhase{};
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
    // 0605B654/0605B216: translate by +74 anchor, rotate by +80,
    // then per-group position and scales. +230 core is a pose driver,
    // NOT a fifth visible model. Refresh targets only after the body draws.
    static void Draw(LagiGigralyphLargeActor* self) {
        if(!self->shared || !self->shared->constructionReady || self->shared->fault ||
           self->models.size()!=5 || self->modelForm!=1)return;
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* engine=overlay->m4_battleEngine;
        const auto rot=writeGigralyphVector(self->rotation);
        const bool flash=(self->flags&0x800000u)!=0;
        if(flash)setupConditionalLightColor(lagi::gigralyphInitialWeight(0,
            engine->m22C_dragonCurrentQuadrant,
            [](u32 ea){return readSaturnU8(g_BTL_A5_2->getSaturnPtr(ea));}));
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
            model.m18_drawFunction(&model);
            popMatrix();
        }
        popMatrix();
        // 0605C3B8 copies the newly drawn view-space hotpoints.
        for(unsigned i=0;i<self->groups.size();++i)
            if(!self->groups[i].refresh(self->models[i+1]))self->shared->fault=true;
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
            if(!key.hierarchy || !key.pose){self->shared->fault=true;return;}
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
        if(self->meter){self->meter->getTask()->markFinished();self->meter=nullptr;}
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,nullptr,&Draw,&Delete};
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
    lagi::GigraWaypointState waypoint{};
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
        meter=createEnemyLifeMeterTask(&meterAnchor,0,&health,23);
        return meter!=nullptr;
    }
    static void Delete(LagiGigraSmallActor* self) {
        self->targets.retire();
        if(self->meter){self->meter->getTask()->markFinished();self->meter=nullptr;}
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,nullptr,&Draw,&Delete};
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
        if(!small->attachInitialMeter())return false;
        shared.constructionReady=true;
        return true;
    }
    static void Update(LagiGigralyphConstruction* self) {
        // Incomplete construction path is never dispatched. Hold the
        // formation count if exercised by a diagnostic; no fake victory.
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        ++engine->m3B2_numBattleFormationRunning;
        if(self->shared.fault)self->failed=true;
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
