#include "lagi/e021_binding_contract.h"
#include "lagi/e021_scene_preflight.h"
#include "lagi_e021_fault_bindings.inc"
extern sKernelScriptFunctions gKernelScriptFunctions;
bool lagiAssembleE021ScriptFunctions(sTownOverlay& overlay){
    if(overlay.m_name!="TWN_E021.PRG")return false;
    std::vector<lagi::E021ScriptRecord> records;
    if(!lagi::decodeE021Script({overlay.m_data,overlay.m_dataSize,overlay.m_base},0x06054174,records))return false;
    sKernelScriptFunctions candidate;
    lagiBindE021SharedScriptFunctions(candidate);
    lagiBindE021CameraScriptFunctions(candidate);
    lagiBindE021PaletteScriptFunctions(candidate);
    lagiBindE021TimedEffectScriptFunctions(candidate);
    lagiBindE021MorphScriptFunctions(candidate);
    lagiBindE021AudioScriptFunctions(candidate);
    if(!lagi::validateE021Bindings(gKernelScriptFunctions,candidate,records))return false;
    e021InstallFaultGuards(candidate);
    overlay.overlayScriptFunctions=std::move(candidate);
    return true;
}
