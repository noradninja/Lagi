// MAIN06021C24 hidden branch060219F8: update hotpoints, submit no geometry.
static void lagiGigralyphHiddenInterpolatedNode(sModelHierarchy* node,s_3dModel& model,unsigned& bone) {
    while(node) {
        const auto index=bone++;
        auto& pose=model.m48_poseDataInterpolation[index];
        pushCurrentMatrix();translateCurrentMatrix(pose.m0_translation);
        rotateCurrentMatrixZYX(pose.mC_rotation);
        scaleCurrentMatrixRow0(pose.m18_scale[0]);scaleCurrentMatrixRow1(pose.m18_scale[1]);scaleCurrentMatrixRow2(pose.m18_scale[2]);
        const auto& points=(*model.m40)[index];
        for(unsigned p=0;p<points.m4_count;++p)
            transformAndAddVecByCurrentMatrix(&points.m0[p].m4,&model.m44_hotpointData[index][p]);
        if(node->m4_subNode)lagiGigralyphHiddenInterpolatedNode(node->m4_subNode,model,bone);
        popMatrix();node=node->m8_nextNode;
    }
}
static void lagiGigralyphInterpolatedDraw(s_3dModel* model) {
    if(!model->m40){playAnimationGenericSub1(model);return;}
    if(model->m8&1){playAnimationGenericSub0(model);return;}
    unsigned bone=0;
    lagiGigralyphHiddenInterpolatedNode(model->m4_pModelFile->getModelHierarchy(model->mC_modelIndexOffset),*model,bone);
}

// Hidden current-pose counterpart of modelDrawFunction4/6. Native MAIN
// 06020FEC traverses scaled poses; the unscaled path uses translation/ZYX
// only. Both retain hierarchy order and hotpoint writes without submissions.
static void lagiGigralyphHiddenPoseNode(sModelHierarchy* node,s_3dModel& model,unsigned& bone) {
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
        if(node->m4_subNode)lagiGigralyphHiddenPoseNode(node->m4_subNode,model,bone);
        popMatrix();node=node->m8_nextNode;
    }
}
static void lagiGigralyphDrawBodyModel(s_3dModel& model) {
    if((model.m8&1) || !model.m40 || model.m18_drawFunction==&lagiGigralyphInterpolatedDraw) {
        model.m18_drawFunction(&model);return;
    }
    unsigned bone=0;
    lagiGigralyphHiddenPoseNode(model.m4_pModelFile->getModelHierarchy(model.mC_modelIndexOffset),model,bone);
}
