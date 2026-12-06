#include "lagi/native_e021_audio.h"
#include "lagi/e021_native_playback.h"
namespace {
s32 e021ExitAudioRamp(s32 duration){
    if(!gCurrentTownOverlay||gCurrentTownOverlay->m_name!="TWN_E021.PRG")return -1;
    const auto token=lagi::e021NativePlayback.tokenForOwner(townDebugTask2);
    if(!token.owner)return -1;
    if(!lagiQueueE021ExitRamp(token.generation,duration)){
        lagi::e021NativePlayback.fail(token);
        lagi::platform::logging::writef("[E021] exit audio ramp admission rejected\n");return -1;
    }
    return 0;
}
}
void lagiBindE021AudioScriptFunctions(sKernelScriptFunctions& functions){
    // Resident target is absent from upstream kernel map; existing script
    // fallback resolves it through this scene's overlay function map.
    functions.m_oneArg[0x0602c2be]={&e021ExitAudioRamp,"E021 exit audio ramp"};
}
