#pragma once

namespace lagi {
// The boss writes camera coordinates to engine-owned 418/424 storage.
// Restore only an active boss cinematic, not a player's independent camera
// and not a partially constructed encounter which never took the camera.
template<class Engine>
bool gigralyphOwnsFaultCamera(const Engine& engine,unsigned mode,unsigned introPhase) {
    const bool cinematic=(mode==0 && introPhase>=1 && introPhase<=5) || mode==3 || mode==5;
    return cinematic && engine.m188_flags.m800 &&
        (engine.m3D4_pCurrentCameraPosition==&engine.m418 ||
         engine.m3D8_pDesiredCameraPosition==&engine.m424);
}
// Failure containment is idempotent and is NOT encounter completion.
template<class Camera,class CancelDialogue,class CancelResource,class Log>
void containGigralyphFault(bool& contained,Camera camera,CancelDialogue cancelDialogue,
    CancelResource cancelResource,Log log) {
    if(contained)return;
    contained=true;
    log();
    camera();
    cancelDialogue();
    cancelResource();
}
}
