// Staged E022 script callbacks: no registration until native scene assembly.
#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
namespace {
bool e022CameraLive(){
    if(!lagi::e021DispatchGate.ownsE022(gModuleManager,townDebugTask2)||
       !gCurrentTownOverlay||gCurrentTownOverlay->m_name!="TWN_E022.PRG"||
       gCurrentTownOverlay->m_base!=0x06054000||gCurrentTownOverlay->m_dataSize!=49208||
       !gCurrentTownOverlay->m_data||!cameraTaskPtr)return false;
    auto* root=lagi::tasks::find_linked_work_area_task(townDebugTask2);
    auto* task=lagi::tasks::find_linked_work_area_task(cameraTaskPtr);
    if(!root||root->isFinished()||!task||task->isFinished())return false;
    for(auto* child=root->m4_pSubTask;child;child=child->m0_pNextTask)if(child==task)return true;
    return false;
}
s32 e022SetupCameraLight(s32 angles,s32 light){
    if(!e022CameraLive()||angles!=0x0605e048||light!=0x0605e050)return -1;
    const auto direction=gCurrentTownOverlay->getSaturnPtr(angles),colors=gCurrentTownOverlay->getSaturnPtr(light);
    sMatrix4x3 matrix;initMatrixToIdentity(&matrix);
    rotateMatrixShiftedY(readSaturnS32(direction+4),&matrix);
    rotateMatrixShiftedX(readSaturnS32(direction),&matrix);
    auto* camera=cameraTaskPtr;camera->m8_colorData=colors;
    for(unsigned i=0;i<3;++i)camera->m14[i]=matrix.m[i][2];
    camera->m10=readSaturnRGB8(colors);camera->m30_colorIntensity=0x8000;
    generateLightFalloffMap(readSaturnRGB8(colors+3).toU32(),readSaturnRGB8(colors+6).toU32(),readSaturnRGB8(colors+9).toU32());
    camera->m_UpdateMethod=townCamera_update;camera->m_DrawMethod=townCamera_draw;
    if(static_cast<s8>(g_fadeControls.m_4D)>=static_cast<s8>(g_fadeControls.m_4C)){
        vdp2Controls.m20_registers[0].m112_CLOFSL=0x10;
        vdp2Controls.m20_registers[1].m112_CLOFSL=0x10;vdp2Controls.m_isDirty=true;
    }
    resetProjectVector();camera->m2=0;camera->m0_colorMode=0;return 0;
}
s32 e022CameraFadeIn(s32 duration){
    if(!e022CameraLive()||duration!=60||cameraTaskPtr->m0_colorMode!=0||
       cameraTaskPtr->m8_colorData.m_file!=gCurrentTownOverlay||cameraTaskPtr->m8_colorData.m_offset!=0x0605e050)return -1;
    return TwnFadeIn(duration);
}
s32 e022CameraFadeOut(s32 duration){
    if(!e022CameraLive()||(duration!=1&&duration!=60))return -1;
    return TwnFadeOut(duration);
}
}
void lagiBindE022CameraScriptFunctions(sKernelScriptFunctions& functions){
    functions.m_twoArg[0x0605bbb8]={&e022SetupCameraLight,"E022 directional light"};
    functions.m_oneArg[0x0605be20]={&e022CameraFadeIn,"E022 fade in"};
    functions.m_oneArg[0x0605be98]={&e022CameraFadeOut,"E022 fade out"};
}
