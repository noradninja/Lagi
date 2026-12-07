// MAIN0600BA00, scoped to the native Gigralyph result growth parent.
#include "lagi/native_checked_dragon_factory.h"
#include "lagi/native_dragon_publication.h"
#include "lagi/garil_boss_growth_stats.h"
#include "lagi/garil_boss_growth_canonical_texture.h"
#include "lagi/battle_graphics.h"
#include "mainMenuDebugTasks.h"
#include "lagi/native_texture_cache_compat.h"
void loadDragonSoundBank(e_dragonLevel);

namespace {
bool growthDragonDirectChild(s_task* parent,s_task* task){
    if(!parent || !task)return false;
    for(auto* child=parent->m4_pSubTask;child;child=child->m0_pNextTask)
        if(child==task)return true;
    return false;
}
bool growthRiderBorrows(const s_loadRiderWorkArea* rider,const s_fileBundle* bundle){
    // A finished but still linked rider may still run its Delete callback.
    return lagi::tasks::find_linked_work_area_task(rider) && rider->m0_riderBundle==bundle;
}
bool commitGrowthDragon(sBattleOverlayTask& overlay,unsigned level,
    const lagi::BossGrowthResources& resources,LagiBossGrowthModelContext*& context){
    using Stage=lagi::BossGrowthResources::Stage;
    if(!growthEngineLive(overlay) || !growthEngineLinked(overlay.m18_dragon) ||
       gBattleManager->m2_currentBattleOverlayId!=0x11 || gBattleManager->m6_subBattleId!=0 ||
       resources.stage()!=Stage::ReplacementReady || resources.currentLevel()>=5 ||
       level!=resources.currentLevel()+1 || level!=resources.nextFileLevel() || !context)return false;
    auto* source=gDragonState;
    auto* sourceTask=lagi::tasks::find_linked_work_area_task(source);
    if(!sourceTask || sourceTask->isFinished() || sourceTask->m4_pSubTask ||
       !lagiCanonicalDragonOwns(source) || lagiCanonicalDragonHasBorrower(source) ||
       source->mC_dragonType!=s32(resources.currentLevel()) || source->m0_pDragonModelBundle!=gDragonModel ||
       !context->bound || context->dragon!=source || context->originalBundle!=gDragonModel ||
       source->m28_dragon3dModel.m4_pModelFile!=context->output.get() ||
       source->m28_dragon3dModel.m40!=&context->privatePoints ||
       growthRiderBorrows(pRider1State,gDragonModel) || growthRiderBorrows(pRider2State,gDragonModel))return false;
    auto* parent=source->m8_parentTask;
    auto* parentTask=lagi::tasks::find_linked_work_area_task(parent);
    if(!parentTask || parentTask->isFinished() || !growthDragonDirectChild(parentTask,sourceTask))return false;

    // All operations are synchronous on the scheduler thread. Preserve the
    // original asset-write, level/cursor setup, native factory and stat order,
    // but keep the old state/model alive until candidate creation succeeds.
    lagi::BossGrowthStatsTransaction<s_gameStats> stats(mainGameState.gameStats);
    if(!stats.stage(resources.currentLevel(),level))return false;
    lagi::BossGrowthCanonicalTextureTransaction texture([](std::size_t offset,std::size_t bytes){
        invalidateVdp1TextureRange(static_cast<u32>(offset),static_cast<u32>(bytes));
    });
    if(!texture.apply(getVdp1Pointer(0x25C12000),lagi::bossGrowthCanonicalTextureCapacity,
        resources.replacement().cgb))return false;
    auto* candidate=lagiCreateCheckedCanonicalDragon(parent,level,resources.replacement());
    if(!candidate)return false; // RAII rolls back stats and texture bytes
    auto* candidateTask=lagi::tasks::find_linked_work_area_task(candidate);
    auto fail=[&](){if(candidateTask)candidateTask->markFinished();return false;};
    if(!candidateTask || candidateTask->isFinished() || candidate==source ||
       !growthDragonDirectChild(parentTask,candidateTask) || !lagiCanonicalDragonOwns(candidate) ||
       candidate->mC_dragonType!=s32(level) || gDragonState!=source ||
       gDragonModel!=context->originalBundle || candidate->m0_pDragonModelBundle==gDragonModel)return fail();
    // The existing native stat routine only reads/writes gameStats; no
    // global dragon publication is needed to recalculate its maxima.
    // All conditions of StatsTransaction::commit are now established.
    // Rebase the field's saved canonical CGB only at this commit boundary,
    // never during a failed model/heap candidate or an earlier texture write.
    if(unsigned(mainGameState.gameStats.m1_dragonLevel)!=level ||
       !lagiPreserveBattleDragonTexture(dragonFilenameTable[level].m_base.CGB,
           resources.replacement().cgb.size()))return fail();
    const bool statsCommitted=stats.commit(*candidate,[]{updateDragonStatsFromLevel();});
    assert(statsCommitted);(void)statsCommitted;
    // No fallible operation after the commit point. The existing factory's
    // sound-bank hook is still the authored native service (currently a no-op).
    loadDragonSoundBank(static_cast<e_dragonLevel>(level));
    const bool committed=texture.commit();assert(committed);(void)committed;
    lagiEndBossGrowthModel(context); // unbind old temporary morph output first
    sourceTask->markFinished();
    gDragonModel=candidate->m0_pDragonModelBundle;gDragonState=candidate;
    return true;
}
}
void lagiBindBossGrowthReplacementServices(LagiBossGrowthServices& services){services.commitDragon=&commitGrowthDragon;}
