# Opt-in activation only. Keep the native town route, not a synthetic scene.
function(lagi_adapt_e021_town_dispatch input_text output_var)
  set(source "${input_text}")
  set(anchor [=[    if (overlayFileName == "TWN_RUIN.PRG")]=])
  lagi_e021_hook("${source}" "${anchor}" [=[    if(gGameStatus.m4_gameStatus==0x0c){
        if(!lagi::e021DispatchGate.enter(gModuleManager,r4,r5,overlayFileName)){
            lagi::e021DispatchGate.fail(gModuleManager);gFieldOverlayFunction=nullptr;return;
        }
        gFieldOverlayFunction=lagiStartE021TownOwner;
    }else if (overlayFileName == "TWN_RUIN.PRG")]=] 1 source)
  set(anchor "    gFieldOverlayFunction(townDebugTask2, r5);")
  lagi_e021_hook("${source}" "${anchor}" [=[    auto* owner=gFieldOverlayFunction(townDebugTask2,r5);
    if(gGameStatus.m4_gameStatus==0x0c){
        gFieldOverlayFunction=nullptr;
        if(!owner||owner!=townDebugTask2)lagi::e021DispatchGate.fail(gModuleManager);
    }]=] 1 source)
  # moduleManager.h is not self-contained. Azel's prelude already loads it
  # through field.h after declaring its task templates and integer types.
  set(${output_var} "#include \"lagi/e021_dispatch_gate.h\"\n#include \"lagi/native_e021_owner.h\"\n${source}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_e021_module_dispatch input_text output_var)
  set(source "${input_text}")
  set(anchor "    if (lagiHoldE021ModuleTransition(pWorkArea,gGameStatus.m8_nextGameStatus!=0)) return;")
  lagi_e021_hook("${source}" "${anchor}" [=[    if (lagiHoldE021ModuleTransition(pWorkArea,gGameStatus.m8_nextGameStatus!=0)) return;
    // A direct/debug request cannot use the authenticated story handoff.
    if(gGameStatus.m8_nextGameStatus==0x0c&&(gGameStatus.m4_gameStatus!=0x0b||
        !lagi::e021DispatchGate.pending(pWorkArea)))return;
    if(gGameStatus.m4_gameStatus==0x0c&&(!lagi::e021DispatchGate.retired(pWorkArea)||gGameStatus.m8_nextGameStatus))return;]=] 1 source)
  set(anchor "    case 0x4A: // load savegame?")
  lagi_e021_hook("${source}" "${anchor}" [=[    case 0x0C: // MAIN 06027CBA, BRA with MOV #0D,R4 in delay slot
        if(!lagi::e021DispatchGate.retired(pWorkArea))return -1;
        setNextGameStatus(0x0D);
        break;
    case 0x4A: // load savegame?]=] 1 source)
  set(anchor "        if (lagiHoldGarilStoryExit(pWorkArea)) return;")
  lagi_e021_hook("${source}" "${anchor}" [=[        if (lagiHoldGarilStoryExit(pWorkArea)) return;
        if(gGameStatus.m4_gameStatus==0x0c){
            if(gGameStatus.m2==0&&!pWorkArea->m8&&!gGameStatus.m8_nextGameStatus&&
                lagi::e021DispatchGate.retired(pWorkArea)){
                // E022 is not admitted yet. Queue the authored successor and
                // hold the module here; never invoke the unsupported loader.
                exitMenuTaskSub1TaskDrawSub1(pWorkArea,0x0c);
                if(gGameStatus.m8_nextGameStatus==0x0d&&lagi::e021DispatchGate.following(pWorkArea))
                    lagi::platform::logging::writef("[E021] following status queued current=0C next=0D; E022 loader held\n");
            }
            return;
        }]=] 1 source)
  set(anchor "if (exitMenuTaskSub1TaskDrawSub1(pWorkArea, gGameStatus.m4_gameStatus) < 0)")
  lagi_e021_hook("${source}" "${anchor}" [=[if (!(gGameStatus.m4_gameStatus==0x0b&&gGameStatus.m8_nextGameStatus==0x0c&&lagi::e021DispatchGate.released(pWorkArea)) &&
                    exitMenuTaskSub1TaskDrawSub1(pWorkArea, gGameStatus.m4_gameStatus) < 0)]=] 1 source)
  set(${output_var} "#include \"lagi/e021_dispatch_gate.h\"\n${source}" PARENT_SCOPE)
endfunction()
