#include "lagi/native_boss_growth_parent.h"
#include "lagi/garil_boss_growth_timeline.h"
#include "lagi/garil_boss_growth_effect_lifetime.h"
#include "lagi/garil_boss_result_route.h"
#include "lagi/native_boss_growth_camera.h"
#include "lagi/native_task_disposal.h"
#include "lagi/native_dragon_publication.h"
#include "lagi/disc_image.h"
#include "audio/systemSounds.h"
#include "battle/battleEnd.h"

namespace {
s_workArea* activeBossGrowthParent{};
struct LagiBossGrowthParent : s_workAreaTemplate<LagiBossGrowthParent> {
    lagi::BossGrowthTimeline timeline;
    lagi::BossGrowthResources resources;
    LagiBossGrowthServices services;
    std::vector<std::uint8_t> cameraBytes;
    LagiBossGrowthModelContext* model{};
    s_workArea* camera{};
    s_workArea* growthEffect{};
    lagi::BossGrowthEffectLifetime effectLifetime;
    sBattleOverlayTask* overlay{};
    s_battleEngine* engine{};
    s_battleGrid* grid{};
    s_dragonState* sourceDragon{};
    s_dragonState* replacementDragon{};
    s_task* replacementTask{};
    unsigned sourceLevel{};
    std::uint64_t retentionSerial{};
    bool faultContained{},cameraNeedsRestore{},replacementCommitted{};

    ~LagiBossGrowthParent() {
        cancelRetention();
        lagiEndBossGrowthModel(model);
        if(activeBossGrowthParent==this)activeBossGrowthParent=nullptr;
    }
    bool linkedLive(const void* area) const {
        auto* task=lagi::tasks::find_linked_work_area_task(area);
        return task && !task->isFinished();
    }
    bool liveOverlay() const {
        return overlay && liveGrowthCameraOverlay()==overlay && linkedLive(overlay) &&
            overlay->m4_battleEngine==engine && overlay->m8_gridTask==grid && linkedLive(engine) && linkedLive(grid);
    }
    bool liveSource() const {return sourceDragon==gDragonState && linkedLive(sourceDragon) && lagiCanonicalDragonOwns(sourceDragon);}
    bool liveReplacement() const {
        if(!replacementCommitted || !replacementDragon || replacementDragon!=gDragonState)return false;
        auto* task=lagi::tasks::find_linked_work_area_task(replacementDragon);
        return task && task==replacementTask && !task->isFinished() &&
            lagiCanonicalDragonOwns(replacementDragon) && replacementDragon->mC_dragonType==timeline.stagedLevel;
    }
    bool cameraOwned() const {
        auto* engine=overlay->m4_battleEngine;
        return cameraNeedsRestore && (!engine->m3D0 || engine->m3D0==camera) &&
            engine->m3D4_pCurrentCameraPosition==&engine->m3E8 &&
            engine->m3D8_pDesiredCameraPosition==&engine->m3F4_cameraPositionWhileShooting;
    }
    bool cameraLive() const {
        return camera && linkedLive(camera) && overlay->m4_battleEngine->m3D0==camera && cameraOwned();
    }
    bool beginChangeResource() {
        std::uint32_t size=0;
        return lagi::disc::file_size("MDLCHG.MCB",size) && size && size<=0x1400 &&
            lagi::disc::read_file("MDLCHG.MCB",cameraBytes) && cameraBytes.size()==size;
    }
    bool changeResourceReady(){return !cameraBytes.empty();}
    bool prepareNextDragon(){return liveSource() && lagi::prepareNativeBossGrowthResources(resources,sourceLevel);}
    bool nextDragonReady(){return resources.sourceReady();}
    bool beginCameraAndMorph(){
        if(!services.prepareCamera(*overlay))return false;
        camera=lagiStartBossGrowthCamera(this,cameraBytes);
        if(!camera)return false;
        cameraNeedsRestore=true;
        if(!services.beginEngineGrowth(*overlay))return false;
        // For the supported transition levels the original sound helper
        // selects sound19, not the level8 special sound20.
        playSystemSoundEffect(0x19);
        return true;
    }
    void morph(int weight){
        if(!liveSource()){timeline.fault=true;return;}
        // 0600B748 allocates/binds the temporary model at the first
        // actual pulse (frame3), not at camera creation in phase2.
        if(!model)model=lagiBeginBossGrowthModel(sourceDragon,resources);
        if(!model || !lagiStepBossGrowthModel(model,weight))timeline.fault=true;
    }
    void requestFrameRetention(){
        if(!liveSource() || retentionSerial){timeline.fault=true;return;}
        retentionSerial=services.requestFrameRetention(*sourceDragon);
        if(!retentionSerial)timeline.fault=true;
    }
    void cancelRetention(){
        if(retentionSerial)services.cancelFrameRetention(retentionSerial);
        retentionSerial=0;
    }
    bool acceptRetention(){
        if(!retentionSerial)return true;
        const auto serial=retentionSerial;retentionSerial=0;
        const bool accepted=services.takeFrameRetention(serial);
        if(!accepted)services.cancelFrameRetention(serial);
        return accepted;
    }
    void triggerDragonEffect(){if(!services.triggerDragonEffect(*overlay))timeline.fault=true;}
    void playPulseSound(){playSystemSoundEffect(0x19);}
    bool beginGrowthEffect(){
        if(effectLifetime.state!=lagi::BossGrowthEffectLifetime::State::NotStarted)return false;
        auto* effect=services.beginGrowthEffect(this);
        auto* effectTask=lagi::tasks::find_linked_work_area_task(effect);
        if(!effectTask || effectTask->isFinished())return false;
        for(auto* child=getTask()->m4_pSubTask;child;child=child->m0_pNextTask){
            if(child==effectTask){
                growthEffect=effect;
                return effectLifetime.start();
            }
        }
        return false;
    }
    s_task* linkedGrowthEffect() {
        auto* linked=lagi::tasks::find_linked_work_area_task(growthEffect);
        if(!linked)return nullptr;
        for(auto* child=getTask()->m4_pSubTask;child;child=child->m0_pNextTask)
            if(child==linked)return linked;
        return nullptr;
    }
    bool completeGrowthEffect(s_workArea* effect){
        auto* task=linkedGrowthEffect();
        return !timeline.fault && effect==growthEffect && task && !task->isFinished() && effectLifetime.complete();
    }
    bool observeGrowthEffect(){
        auto* task=linkedGrowthEffect();
        if(!effectLifetime.observe(task!=nullptr,task && task->isFinished()))return false;
        if(effectLifetime.replacementAllowed())growthEffect=nullptr;
        return true;
    }
    bool beginReplacement(){return model && resources.beginReplacement();}
    bool replacementReady(){
        if(!observeGrowthEffect()){timeline.fault=true;return false;}
        const bool ready=resources.replacementReady();
        return ready && effectLifetime.replacementAllowed();
    }
    void clearDragonChangeFlag(){if(!services.clearDragonChangeFlag(*overlay))timeline.fault=true;}
    bool commitDragon(unsigned level){
        if(!liveSource() || !model || !effectLifetime.replacementAllowed() ||
           linkedGrowthEffect() || resources.stage()!=lagi::BossGrowthResources::Stage::ReplacementReady ||
            resources.nextFileLevel()!=level)return false;
        if(!services.commitDragon(*overlay,level,resources,model) || model || !linkedLive(gDragonState) ||
           gDragonState->mC_dragonType!=static_cast<s32>(level))return false;
        replacementDragon=gDragonState;replacementTask=lagi::tasks::find_linked_work_area_task(replacementDragon);
        replacementCommitted=true;sourceDragon=nullptr;return liveReplacement();
    }
    void playGrowthCompleteSound(){playSystemSoundEffect(0x1b);}
    bool specialResultFollowup(){return liveReplacement() && services.specialResultFollowup(this,*overlay);}
    bool restoreCamera(){
        if(!cameraLive() || !lagiStopBossGrowthCamera(camera))return false;
        if(!services.restoreCamera(*overlay))return false;
        cameraNeedsRestore=false;return true;
    }
    void advanceExitAngle(int delta){
        auto& angle=overlay->m8_gridTask->m1BC_cameraRotationStep[1];
        angle=lagi::formationAdd(angle.asS32(),delta);
    }
    bool beginBattleEnd(){
        // BattleEnd is appended as our sibling by the existing native
        // service. Do not cascade-retire a newly created exit task.
        if(!liveReplacement() || model || camera || cameraNeedsRestore || getTask()->m4_pSubTask)return false;
        auto* tail=getTask();while(tail->m0_pNextTask)tail=tail->m0_pNextTask;
        createBattleEndTask(this,0);
        return tail->m0_pNextTask!=nullptr;
    }
    void releaseChangeResource(){resources.reset();cameraBytes.clear();}
    void containFault(){
        if(!faultContained){
            faultContained=true;
            cancelRetention();
            const bool owned=cameraOwned();
            if(cameraLive())lagiStopBossGrowthCamera(camera);
            for(auto* child=getTask()->m4_pSubTask;child;child=child->m0_pNextTask)child->markFinished();
            camera=nullptr;
            services.containFault(*overlay,owned);
            cameraNeedsRestore=false;
            PDS_Log("[GarilGrowth] fault phase=%u subphase=%u frame=%d; no victory handoff\n",
                timeline.phase,timeline.subphase,int(timeline.frame));
        }
        // The scheduler deletes children in two passes. Retain the model
        // and staged bytes until all child borrowers have been unlinked.
        if(!getTask()->m4_pSubTask){lagiEndBossGrowthModel(model);releaseChangeResource();}
    }
    static void Update(LagiBossGrowthParent* self){
        if(!self->liveOverlay()){self->cancelRetention();self->getTask()->markFinished();return;}
        if(!self->timeline.fault){
            // The producer waited for the exact authored frame outside runTasks.
            // Never advance the timeline on an unpresented retention request.
            if(!self->acceptRetention())self->timeline.fault=true;
            if(!self->observeGrowthEffect())self->timeline.fault=true;
            if(self->replacementCommitted ? !self->liveReplacement() : !self->liveSource())self->timeline.fault=true;
            if(self->timeline.phase==3 && !self->cameraLive())self->timeline.fault=true;
            if(!self->timeline.fault)lagi::stepBossGrowthTimeline(self->timeline,*self);
        }
        if(self->timeline.fault){self->containFault();return;}
        if(self->timeline.finished)self->getTask()->markFinished();
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){
        static TypedTaskDefinition definition={nullptr,&Update,nullptr,nullptr};return &definition;
    }
};
}
s_workArea* lagiCreateBossGrowthParent(s_workArea* resultTask,const LagiBossGrowthServices& services){
    auto* overlay=liveGrowthCameraOverlay();
    auto* result=lagi::tasks::find_linked_work_area_task(resultTask);
    auto* dragon=lagi::tasks::find_linked_work_area_task(gDragonState);
    if(lagi::tasks::find_linked_work_area_task(activeBossGrowthParent) ||
       !services.complete() || !result || result->isFinished() || !overlay || !dragon || dragon->isFinished() ||
       !lagiCanonicalDragonOwns(gDragonState) || lagiCanonicalDragonHasBorrower(gDragonState) ||
       gBattleManager->m2_currentBattleOverlayId!=0x11 || gBattleManager->m6_subBattleId!=0 ||
       gDragonState->mC_dragonType<0 || gDragonState->mC_dragonType>=5)return nullptr;
    auto* task=createSiblingTask<LagiBossGrowthParent>(resultTask);
    if(!task)return nullptr;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiBossGrowthParent*>(p);});
    task->overlay=overlay;task->engine=overlay->m4_battleEngine;task->grid=overlay->m8_gridTask;
    task->sourceDragon=gDragonState;task->sourceLevel=unsigned(gDragonState->mC_dragonType);
    task->timeline.stagedLevel=static_cast<std::uint8_t>(lagi::bossResultStagedDragonLevel(static_cast<std::int8_t>(task->sourceLevel)));
    task->services=services;activeBossGrowthParent=task;return task;
}
