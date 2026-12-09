#include "lagi/native_e022_scene.h"
#include "lagi/native_e022_script.h"
#include "lagi/native_e022_overlay.h"
#include "lagi/native_e022_control.h"
#include "lagi/native_e022_stream.h"
#include "lagi/native_e022_startup_audio.h"
#include "lagi/native_e022_main_logic.h"
#include "lagi/e022_script_contract.h"
#include "lagi/e021_dispatch_gate.h"
namespace {
bool e022VerifiedOverlay(sTownOverlay* overlay){
    return overlay&&overlay==e022TownOverlay&&overlay->m_name=="TWN_E022.PRG"&&
        overlay->m_base==0x06054000&&lagi::validateE022Script(overlay->m_data,overlay->m_dataSize)&&
        overlay->mTownSetups.size()==1&&overlay->mTownSetups[0]&&
        lagi::validateE022Bindings(gKernelScriptFunctions,overlay->overlayScriptFunctions);
}
}
bool lagiAssembleE022NativeEntry(townDebugTask2Function* parent,unsigned arg,lagi::E022TownEntry& entry){
    if(!parent||parent!=townDebugTask2||arg||entry.owner||entry.attempted||entry.fault||
       !lagi::e021DispatchGate.ownsE022(gModuleManager,parent))return false;
    lagi::E022ScriptServices services;
    lagiBindE022Controls(services);lagiBindE022Stream(services);
    auto* overlay=lagiPrepareE022TownOverlay(services);
    if(!e022VerifiedOverlay(overlay))return false;
    const lagi::E022EntryHooks hooks{&lagiPrepareE022StartupAudio,&lagiCreateE022MainLogic,&e022VerifiedOverlay};
    if(!lagiAssembleE022TownEntry(parent,overlay,arg,hooks,entry))return false;
    if(!lagiBeginE022Script(parent,overlay)){entry.fault=true;return false;}
    return true;
}
