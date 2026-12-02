#include "lagi/native_boss_growth_model.h"
#include "lagi/garil_boss_growth_bundle.h"
#include "lagi/native_task_disposal.h"
#include "lagi/native_boss_growth_texture.h"

namespace {
struct GrowthRetireMesh {
    void operator()(sProcessed3dModel* mesh) const {lagi::azel_bridge::retire_native_model(mesh);}
};
using GrowthBundle=lagi::BossGrowthOwnedBundle<s_fileBundle,sModelHierarchy,sStaticPoseData,GrowthRetireMesh>;
}
struct LagiBossGrowthModelContext {
    lagi::BossGrowthTextureLease texture;
    GrowthBundle output,transition;
    lagi::BossGrowthMeshPlan<sProcessed3dModel> meshPlan;
    lagi::BossGrowthPoseSnapshot pose;
    std::vector<s_hotpointDefinition> privatePoints;
    s_dragonState* dragon{};
    s_fileBundle* originalBundle{};
    std::vector<s_hotpointDefinition>* originalPoints{};
    bool bound{};
    ~LagiBossGrowthModelContext() {
        if(bound && lagi::tasks::find_linked_work_area_task(dragon)) {
            auto& model=dragon->m28_dragon3dModel;
            if(model.m4_pModelFile==output.get()) {
                model.m4_pModelFile=originalBundle;
                if(model.m2C_poseData.size()==pose.currentPose.size())
                    for(std::size_t i=1;i<pose.currentPose.size();++i)for(unsigned axis=0;axis<3;++axis)
                        model.m2C_poseData[i].m0_translation[axis]=pose.currentPose[i][axis];
            }
            if(model.m40==&privatePoints)model.m40=originalPoints;
        }
        // Unbind, retire decoded mesh snapshots, then release VRAM.
        meshPlan.clear();output.reset();transition.reset();texture.reset();
    }
};
LagiBossGrowthModelContext* lagiBeginBossGrowthModel(s_dragonState* dragon,
    const lagi::BossGrowthResources& resources) {
    using Stage=lagi::BossGrowthResources::Stage;
    if(!dragon || dragon!=gDragonState || !lagi::tasks::find_linked_work_area_task(dragon) ||
       resources.stage()!=Stage::SourceReady || resources.currentLevel()>=5 ||
       dragon->mC_dragonType!=s32(resources.currentLevel()))return nullptr;
    auto& model=dragon->m28_dragon3dModel;
    if(!model.m4_pModelFile || model.m4_pModelFile!=dragon->m0_pDragonModelBundle ||
       model.m4_pModelFile!=gDragonModel)return nullptr;
    auto context=std::unique_ptr<LagiBossGrowthModelContext>(new LagiBossGrowthModelContext);
    const unsigned level=resources.currentLevel();
    const auto& row=gDragonMorphDataPerLevel[level];
    const auto& base=row.m_m8[0];const auto& change=row.m_m8[6];
    if(dragon->m14_modelIndex!=base.m0_modelIndex || dragon->m18_shadowModelIndex!=base.m2_shadowModelIndex ||
       !context->texture.prepare(resources.current().cgb,level) ||
       !context->output.prepare(resources.current().mcb,context->texture.vdp1Units(),base.m0_modelIndex,base.m2_shadowModelIndex) ||
       !context->transition.prepare(resources.transition().mcb,0,change.m0_modelIndex,change.m2_shadowModelIndex,
           change.m4_poseModelIndex,model.m12_numBones) ||
       !lagiPrepareBossGrowthMeshes(context->output.get(),model.m4_pModelFile,context->transition.get(),level,context->meshPlan) ||
       !lagiPrepareBossGrowthPose(&model,context->transition.get(),level,context->pose,context->privatePoints))return nullptr;
    // First pulse starts at weight one: copy the ACTUAL active geometry,
    // not the unmodified base MCB, before exposing the output bundle.
    if(!lagiApplyBossGrowthMeshes(context->meshPlan,0x10000))return nullptr;
    context->dragon=dragon;context->originalBundle=model.m4_pModelFile;context->originalPoints=model.m40;
    model.m4_pModelFile=context->output.get();model.m40=&context->privatePoints;
    context->bound=true;
    return context.release();
}
bool lagiStepBossGrowthModel(LagiBossGrowthModelContext* context,std::int32_t weight) {
    if(!context || !context->bound || context->dragon!=gDragonState ||
       !lagi::tasks::find_linked_work_area_task(context->dragon))return false;
    auto& model=context->dragon->m28_dragon3dModel;
    if(model.m4_pModelFile!=context->output.get() || model.m40!=&context->privatePoints)return false;
    return lagiApplyBossGrowthMeshes(context->meshPlan,weight) &&
        lagiApplyBossGrowthPose(&model,context->privatePoints,context->pose,weight);
}
void lagiEndBossGrowthModel(LagiBossGrowthModelContext*& context) {
    delete context;context=nullptr;
}
