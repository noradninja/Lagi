#include "lagi_hidden_hotpoints.inc"
static void lagiGigralyphInterpolatedDraw(s_3dModel* model) {
    if(!model->m40){playAnimationGenericSub1(model);return;}
    if(model->m8&1){playAnimationGenericSub0(model);return;}
    unsigned bone=0;
    lagiHiddenInterpolatedNode(model->m4_pModelFile->getModelHierarchy(model->mC_modelIndexOffset),*model,bone);
}

static void lagiGigralyphDrawBodyModel(s_3dModel& model) {
    if((model.m8&1) || !model.m40 || model.m18_drawFunction==&lagiGigralyphInterpolatedDraw) {
        model.m18_drawFunction(&model);return;
    }
    unsigned bone=0;
    lagiHiddenPoseNode(model.m4_pModelFile->getModelHierarchy(model.mC_modelIndexOffset),model,bone);
}
