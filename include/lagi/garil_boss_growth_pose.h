#pragma once
#include "lagi/garil_boss_growth_mesh.h"
#include <array>

namespace lagi {
using BossGrowthTranslation=std::array<std::int32_t,3>;
struct BossGrowthPoseSnapshot {
    std::vector<BossGrowthTranslation> currentPose,transitionPose;
    std::vector<std::vector<BossGrowthTranslation>> currentPoints,transitionPoints;
};
template<class Vec> BossGrowthTranslation captureBossGrowthTranslation(const Vec& source) {
    return {static_cast<std::int32_t>(source[0]),static_cast<std::int32_t>(source[1]),static_cast<std::int32_t>(source[2])};
}
// 0600B7CA snapshots each live pose translation. 0600B84C snapshots
// the current hotpoint table; the temporary output must not share that table.
// Build the entire snapshot before publishing either owner.
template<class Model,class Pose,class Hotpoints> bool prepareBossGrowthPose(const Model& model,
    const Pose& transition,const Hotpoints* transitionPoints,unsigned pointBones,
    BossGrowthPoseSnapshot& out,Hotpoints& privatePoints) {
    const unsigned bones=model.m12_numBones;
    if(!bones || bones>256 || !out.currentPose.empty() || !privatePoints.empty() ||
        !model.m40 || model.m40==&privatePoints || model.m40->size()!=bones ||
        model.m2C_poseData.size()!=bones || transition.m0_bones.size()!=bones || pointBones>bones ||
        (pointBones && (!transitionPoints || transitionPoints->size()<pointBones)))return false;
    BossGrowthPoseSnapshot snapshot;
    for(unsigned i=0;i<bones;++i) {
        snapshot.currentPose.push_back(captureBossGrowthTranslation(model.m2C_poseData[i].m0_translation));
        snapshot.transitionPose.push_back(captureBossGrowthTranslation(transition.m0_bones[i].m0_translation));
    }
    snapshot.currentPoints.resize(pointBones);snapshot.transitionPoints.resize(pointBones);
    for(unsigned i=0;i<pointBones;++i) {
        const auto& a=(*model.m40)[i];const auto& b=(*transitionPoints)[i];
        if(a.m0.size()!=a.m4_count || b.m0.size()!=b.m4_count || a.m4_count!=b.m4_count)return false;
        for(unsigned j=0;j<a.m4_count;++j) {
            snapshot.currentPoints[i].push_back(captureBossGrowthTranslation(a.m0[j].m4));
            snapshot.transitionPoints[i].push_back(captureBossGrowthTranslation(b.m0[j].m4));
        }
    }
    privatePoints=*model.m40;
    out=std::move(snapshot);return true;
}
// 0601503C starts at bone1. 0600B928 blends hotpoint +4 coordinates
// only, not +0 flags or +10 radius. Rotation/scale/animation stay intact.
// The owner must first bind the model to the private hotpoint table.
template<class Model,class Hotpoints> bool applyBossGrowthPose(Model& model,Hotpoints& privatePoints,
    const BossGrowthPoseSnapshot& snapshot,std::int32_t weight) {
    const auto bones=snapshot.currentPose.size(),pointBones=snapshot.currentPoints.size();
    if(weight<0 || weight>0x10000 || !bones || model.m40!=&privatePoints ||
        model.m12_numBones!=bones || model.m2C_poseData.size()!=bones || privatePoints.size()!=bones ||
        snapshot.transitionPose.size()!=bones || pointBones>bones || snapshot.transitionPoints.size()!=pointBones)return false;
    for(std::size_t i=0;i<pointBones;++i) {
        const auto n=snapshot.currentPoints[i].size();
        if(snapshot.transitionPoints[i].size()!=n || privatePoints[i].m4_count!=n || privatePoints[i].m0.size()!=n)return false;
    }
    for(std::size_t i=1;i<bones;++i)for(unsigned axis=0;axis<3;++axis)
        model.m2C_poseData[i].m0_translation[axis]=bossMorphPair32(snapshot.currentPose[i][axis],snapshot.transitionPose[i][axis],weight);
    for(std::size_t i=0;i<pointBones;++i)for(std::size_t j=0;j<snapshot.currentPoints[i].size();++j)
        for(unsigned axis=0;axis<3;++axis)privatePoints[i].m0[j].m4[axis]=bossMorphPair32(
            snapshot.currentPoints[i][j][axis],snapshot.transitionPoints[i][j][axis],weight);
    return true;
}
}
struct s_3dModel;
struct s_hotpointDefinition;
bool lagiPrepareBossGrowthPose(const s_3dModel* model,s_fileBundle* transition,unsigned currentLevel,
    lagi::BossGrowthPoseSnapshot& snapshot,std::vector<s_hotpointDefinition>& privatePoints);
bool lagiApplyBossGrowthPose(s_3dModel* model,std::vector<s_hotpointDefinition>& privatePoints,
    const lagi::BossGrowthPoseSnapshot& snapshot,std::int32_t weight);
