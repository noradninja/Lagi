// Shared ground actor drawing. Native CARA06073E08/80/F4.
#include "lagi/native_town_npc_draw.h"
#include "lagi/lagi_render_bridge.h"

void sEdgeTask::Draw(sEdgeTask* pThis)
{
    lagiDrawTownNpcNormal(pThis);
}

void lagiDrawTownNpcRootMotion(sNPC* npc)
{
    auto& model=npc->m34_3dModel;
    if(model.m2C_poseData.empty() || !model.m18_drawFunction)return;
    // Native reads model+2C (uninterpolated root pose) and publishes it to E8.
    npc->mE8.m0_position=model.m2C_poseData.front().m0_translation;
    lagi::azel_bridge::begin_view_relative_submission_scope();
    model.m18_drawFunction(&model);
    // Native draws the ground shadow only at or below Y=0x2000. Unlike the
    // normal draw, this shadow is translated only in X and Z, separately.
    const auto& root=model.m2C_poseData.front().m0_translation;
    if(root[1]<=0x2000){
        pushCurrentMatrix();
        sVec3_FP offset{};
        offset.zeroize();offset[0]=root[0];translateCurrentMatrix(offset);
        offset.zeroize();offset[2]=root[2];translateCurrentMatrix(offset);
        const u16 shadowOffset=readSaturnU16(npc->m30_animationTable+2);
        lagi::azel_bridge::submit_native_town_shadow(
            dramAllocatorEnd[0].mC_fileBundle->m0_fileBundle->get3DModel(shadowOffset),shadowOffset);
        popMatrix();
    }
    lagi::azel_bridge::end_view_relative_submission_scope();
}

void lagiDrawTownNpcTransformed(sNPC* npc)
{
    auto& model=npc->m34_3dModel;
    if(!model.m18_drawFunction)return;
    lagi::azel_bridge::begin_view_relative_submission_scope();
    pushCurrentMatrix();
    translateCurrentMatrix(npc->mE8.m0_position);
    rotateCurrentMatrixYXZ(npc->mE8.mC_rotation);
    model.m18_drawFunction(&model);
    popMatrix();
    lagi::azel_bridge::end_view_relative_submission_scope();
}
