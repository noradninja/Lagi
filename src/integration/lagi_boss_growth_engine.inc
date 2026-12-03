#include "lagi/native_boss_growth_engine.h"
#include "lagi/native_boss_growth_parent.h"
#include "battle/battleDebug.h"

namespace {
bool growthEngineLinked(const void* area) {
    auto* task=lagi::tasks::find_linked_work_area_task(area);
    return task && !task->isFinished();
}
bool growthEngineLive(sBattleOverlayTask& overlay) {
    return liveGrowthCameraOverlay()==&overlay && growthEngineLinked(&overlay) &&
        growthEngineLinked(overlay.m4_battleEngine) && growthEngineLinked(overlay.m8_gridTask) &&
        growthEngineLinked(overlay.m10_inBattleDebug);
}
bool prepareGrowthCamera(sBattleOverlayTask& overlay) {
    if(!growthEngineLive(overlay))return false;
    auto& engine=*overlay.m4_battleEngine;
    // Prior result camera may still be linked. Its Delete callback must
    // not restore a preset over the new growth camera's mailbox.
    if(engine.m3D0) {
        auto* task=lagi::tasks::find_linked_work_area_task(engine.m3D0);
        if(!task || task->isDeleting())return false;
        engine.m3D0->clearDeleteMethod();task->markFinished();engine.m3D0=nullptr;
    }
    return true;
}
bool beginGrowthEngine(sBattleOverlayTask& overlay) {
    if(!growthEngineLive(overlay))return false;
    auto& engine=*overlay.m4_battleEngine;
    if(!growthEngineLinked(engine.m3D0))return false;
    // 06060ECC..06060EE4: clear heading, call 0606BA44 (Azel InitSub2),
    // clear grid+1C0. The parent plays the authored sound afterwards.
    engine.m440_battleDirectionAngle=0;
    battleEngine_InitSub2(&engine);
    overlay.m8_gridTask->m1BC_cameraRotationStep[1]=0;
    return true;
}
bool restoreGrowthCamera(sBattleOverlayTask& overlay) {
    if(!growthEngineLive(overlay) || overlay.m4_battleEngine->m3D0)return false;
    auto& grid=*overlay.m8_gridTask;
    // 060611D4..0606122C, after the parent stops its camera child.
    battleEngine_resetBattleCameraPreset();
    grid.mE4_currentCameraReferenceCenter=grid.m134_desiredCameraPosition;
    grid.mF0_currentCameraReferenceForward=grid.m140_desiredCameraTarget;
    grid.m108_deltaCameraPosition.zeroize();grid.m114_deltaCameraTarget.zeroize();
    battleEngine_restoreCameraDefault();
    battleGrid_setCameraFov(0x0238e38e);
    return true;
}
void containGrowthEngineFault(sBattleOverlayTask& overlay,bool ownsCamera) {
    if(!ownsCamera || !growthEngineLive(overlay) || overlay.m4_battleEngine->m3D0)return;
    // Host fault containment only: restore default view, but do not
    // publish completion or begin the authored exit FOV transition.
    auto& grid=*overlay.m8_gridTask;
    battleEngine_resetBattleCameraPreset();
    grid.mE4_currentCameraReferenceCenter=grid.m134_desiredCameraPosition;
    grid.mF0_currentCameraReferenceForward=grid.m140_desiredCameraTarget;
    grid.m108_deltaCameraPosition.zeroize();grid.m114_deltaCameraTarget.zeroize();
    battleEngine_restoreCameraDefault();
}
}
void lagiBindBossGrowthEngineServices(LagiBossGrowthServices& services) {
    services.prepareCamera=&prepareGrowthCamera;
    services.beginEngineGrowth=&beginGrowthEngine;
    services.restoreCamera=&restoreGrowthCamera;
    services.containFault=&containGrowthEngineFault;
}
