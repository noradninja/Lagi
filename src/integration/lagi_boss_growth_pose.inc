#include "lagi/garil_boss_growth_pose.h"

bool lagiPrepareBossGrowthPose(const s_3dModel* model,s_fileBundle* transition,unsigned currentLevel,
    lagi::BossGrowthPoseSnapshot& snapshot,std::vector<s_hotpointDefinition>& privatePoints) {
    if(!model || !transition || !model->m12_numBones || currentLevel>=5)return false;
    const auto& row=gDragonMorphDataPerLevel[currentLevel];
    const auto& change=row.m_m8[6];
    const auto* pose=transition->getStaticPose(change.m4_poseModelIndex,model->m12_numBones);
    if(!pose || (row.m4_numHotPoints && !change.m8_hotPoints))return false;
    const auto* points=row.m4_numHotPoints?change.m8_hotPoints->getData(model->m12_numBones):nullptr;
    return lagi::prepareBossGrowthPose(*model,*pose,points,row.m4_numHotPoints,snapshot,privatePoints);
}
bool lagiApplyBossGrowthPose(s_3dModel* model,std::vector<s_hotpointDefinition>& privatePoints,
    const lagi::BossGrowthPoseSnapshot& snapshot,std::int32_t weight) {
    return model && lagi::applyBossGrowthPose(*model,privatePoints,snapshot,weight);
}
