#pragma once
#include "lagi/e021_native_playback.h"
namespace lagi {
// Only the E021 overlay binding assembly installs these synchronous guards.
// Original callbacks return negative on rejection; authored script callers
// may ignore that result, so record it before returning to the interpreter.
template<auto Callback,class... Args>int guardE021Script(Args... args){
    const auto token=e021NativePlayback.captureForChild();
    const auto phase=e021NativePlayback.phase();
    if(!token.owner||phase==E021ScenePhase::failed||phase==E021ScenePhase::cancelled)return -1;
    const int result=Callback(args...);
    if(result<0)e021NativePlayback.reportChildFault(token);
    return result;
}
}
