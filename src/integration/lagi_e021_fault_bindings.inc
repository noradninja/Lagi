#include "lagi/e021_child_fault.h"
// Applied only to this overlay's validated map. Resident callbacks retain
// precedence and shared non-E021 maps never receive these guards.
static void e021InstallFaultGuards(sKernelScriptFunctions& functions){
    functions.m_twoArg.at(0x0605c4a0).func=&lagi::guardE021Script<&e021SetupCameraLight,s32,s32>;
    functions.m_oneArg.at(0x0605c708).func=&lagi::guardE021Script<&e021CameraFadeIn,s32>;
    functions.m_oneArg.at(0x0605c780).func=&lagi::guardE021Script<&e021CameraFadeOut,s32>;
    functions.m_oneArg.at(0x0605796e).func=&lagi::guardE021Script<&e021StartPaletteSequence,s32>;
    functions.m_oneArg.at(0x060581dc).func=&lagi::guardE021Script<&e021StartTimedEffects,s32>;
    functions.m_oneArg.at(0x06059258).func=&lagi::guardE021Script<&e021StartMorph,s32>;
}
