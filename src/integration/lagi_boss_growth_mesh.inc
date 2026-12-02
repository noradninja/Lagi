#include "lagi/garil_boss_growth_mesh.h"
#include "lagi/lagi_render_bridge.h"
#include "processModel.h"

bool lagiPrepareBossGrowthMeshes(s_fileBundle* output,s_fileBundle* current,s_fileBundle* transition,
    unsigned currentLevel,lagi::BossGrowthMeshPlan<sProcessed3dModel>& plan) {
    if(!output || !current || !transition || output==current || output==transition || currentLevel>=5)return false;
    const auto& row=gDragonMorphDataPerLevel[currentLevel];
    // COMMON 002065E8 row +8/+A: current and output keys; +50/+52: C keys.
    const auto& base=row.m_m8[0];const auto& change=row.m_m8[6];
    return lagi::prepareBossGrowthMeshPlan(output->getModelHierarchy(base.m0_modelIndex),
        current->getModelHierarchy(base.m0_modelIndex),transition->getModelHierarchy(change.m0_modelIndex),
        output->getModelHierarchy(base.m2_shadowModelIndex),current->getModelHierarchy(base.m2_shadowModelIndex),
        transition->getModelHierarchy(change.m2_shadowModelIndex),plan);
}
bool lagiApplyBossGrowthMeshes(const lagi::BossGrowthMeshPlan<sProcessed3dModel>& plan,std::int32_t weight) {
    return lagi::applyBossGrowthMeshPlan(plan,weight,[](sProcessed3dModel* mesh){lagi::azel_bridge::retire_native_model(mesh);});
}
