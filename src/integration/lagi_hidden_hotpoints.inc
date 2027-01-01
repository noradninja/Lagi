// MAIN06021C24 hidden branch060219F8: update hotpoints, submit no geometry.
static void lagiHiddenInterpolatedNode(sModelHierarchy* node,s_3dModel& model,unsigned& bone) {
    while(node) {
        const auto index=bone++;
        auto& pose=model.m48_poseDataInterpolation[index];
        pushCurrentMatrix();translateCurrentMatrix(pose.m0_translation);
        rotateCurrentMatrixZYX(pose.mC_rotation);
        scaleCurrentMatrixRow0(pose.m18_scale[0]);scaleCurrentMatrixRow1(pose.m18_scale[1]);scaleCurrentMatrixRow2(pose.m18_scale[2]);
        const auto& points=(*model.m40)[index];
        for(unsigned p=0;p<points.m4_count;++p)
            transformAndAddVecByCurrentMatrix(&points.m0[p].m4,&model.m44_hotpointData[index][p]);
        if(node->m4_subNode)lagiHiddenInterpolatedNode(node->m4_subNode,model,bone);
        popMatrix();node=node->m8_nextNode;
    }
}
// Hidden current-pose counterpart of modelDrawFunction4/6. Native MAIN
// 06020FEC traverses scaled poses; the unscaled path uses translation/ZYX
// only. Both retain hierarchy order and hotpoint writes without submissions.
static void lagiHiddenPoseNode(sModelHierarchy* node,s_3dModel& model,unsigned& bone) {
    while(node) {
        const auto index=bone++;
        const auto& pose=model.m2C_poseData[index];
        pushCurrentMatrix();translateCurrentMatrix(pose.m0_translation);
        rotateCurrentMatrixZYX(pose.mC_rotation);
        if(model.mA_animationFlags&0x20) {
            scaleCurrentMatrixRow0(pose.m18_scale[0]);
            scaleCurrentMatrixRow1(pose.m18_scale[1]);
            scaleCurrentMatrixRow2(pose.m18_scale[2]);
        }
        const auto& points=(*model.m40)[index];
        for(unsigned p=0;p<points.m4_count;++p)
            transformAndAddVecByCurrentMatrix(&points.m0[p].m4,&model.m44_hotpointData[index][p]);
        if(node->m4_subNode)lagiHiddenPoseNode(node->m4_subNode,model,bone);
        popMatrix();node=node->m8_nextNode;
    }
}
