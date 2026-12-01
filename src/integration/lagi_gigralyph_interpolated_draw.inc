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
