// E021 camera/light script services. Existing townCamera draw/update and
// static-mode fades retain the shared native implementations.
#include "lagi/e021_scene_preflight.h"
#include "lagi/native_task_disposal.h"
namespace {
bool e021CameraLive(){
    auto* task=lagi::tasks::find_linked_work_area_task(cameraTaskPtr);
    return task&&!task->isFinished()&&gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG";
}
s32 e021SetupCameraLight(s32 angles,s32 light){
    if(!e021CameraLive()||angles!=0x06060da0||light!=0x06060da8)return -1;
    auto& overlay=*gCurrentTownOverlay;
    const lagi::E021Bytes bytes{overlay.m_data,overlay.m_dataSize,overlay.m_base};
    if(!bytes.span(angles,8)||!bytes.span(light,12))return -1;
    const auto direction=overlay.getSaturnPtr(angles),colors=overlay.getSaturnPtr(light);
    // 0605C4A0: Y rotation then X; extract column2 (Z direction).
    sMatrix4x3 matrix;initMatrixToIdentity(&matrix);
    rotateMatrixShiftedY(readSaturnS32(direction+4),&matrix);
    rotateMatrixShiftedX(readSaturnS32(direction),&matrix);
    auto* camera=cameraTaskPtr;
    camera->m8_colorData=colors;
    for(unsigned i=0;i<3;++i)camera->m14[i]=matrix.m[i][2];
    camera->m10=readSaturnRGB8(colors);camera->m30_colorIntensity=0x8000;
    generateLightFalloffMap(readSaturnRGB8(colors+3).toU32(),readSaturnRGB8(colors+6).toU32(),readSaturnRGB8(colors+9).toU32());
    camera->m_UpdateMethod=townCamera_update;camera->m_DrawMethod=townCamera_draw;
    if(static_cast<s8>(g_fadeControls.m_4D)>=static_cast<s8>(g_fadeControls.m_4C)){
        vdp2Controls.m20_registers[0].m112_CLOFSL=0x10;
        vdp2Controls.m20_registers[1].m112_CLOFSL=0x10;
        vdp2Controls.m_isDirty=true;
    }
    resetProjectVector();camera->m2=0;camera->m0_colorMode=0;
    return 0;
}
s32 e021CameraFadeIn(s32 duration){
    // The only E021 setup path is static directional lighting (mode0).
    // Do not invoke time-of-day interpolation for an untraced camera mode.
    if(!e021CameraLive()||duration<0||cameraTaskPtr->m0_colorMode!=0||
       cameraTaskPtr->m8_colorData.m_file!=gCurrentTownOverlay||cameraTaskPtr->m8_colorData.m_offset!=0x06060da8)return -1;
    return TwnFadeIn(duration);
}
s32 e021CameraFadeOut(s32 duration){
    if(!e021CameraLive()||duration<0)return -1;
    return TwnFadeOut(duration);
}
}
void lagiBindE021CameraScriptFunctions(sKernelScriptFunctions& functions){
    functions.m_twoArg[0x0605c4a0]={&e021SetupCameraLight,"E021 directional light"};
    functions.m_oneArg[0x0605c708]={&e021CameraFadeIn,"E021 fade in"};
    functions.m_oneArg[0x0605c780]={&e021CameraFadeOut,"E021 fade out"};
}
