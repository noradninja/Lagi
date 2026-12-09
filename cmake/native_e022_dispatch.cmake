# Apply only after the hardware-validated E021 dispatch transform.
function(lagi_adapt_e022_town_dispatch input_text output_var)
  set(source "${input_text}")
  set(anchor [=[    }else if (overlayFileName == "TWN_RUIN.PRG")]=])
  lagi_e021_hook("${source}" "${anchor}" [=[    }else if(gGameStatus.m4_gameStatus==0x0d){
        if(!lagi::e021DispatchGate.enterE022(gModuleManager,0x0d,r4,r5,overlayFileName)){
            lagi::e021DispatchGate.failE022(gModuleManager);gFieldOverlayFunction=nullptr;
            if(townDebugTask2)townDebugTask2->getTask()->markPaused();return;
        }
        gFieldOverlayFunction=lagiStartE022TownOwner;
    }else if (overlayFileName == "TWN_RUIN.PRG")]=] 1 source)
  set(anchor [=[        if(!owner||owner!=townDebugTask2)lagi::e021DispatchGate.fail(gModuleManager);
    }]=])
  lagi_e021_hook("${source}" "${anchor}" [=[        if(!owner||owner!=townDebugTask2)lagi::e021DispatchGate.fail(gModuleManager);
    }else if(gGameStatus.m4_gameStatus==0x0d){
        gFieldOverlayFunction=nullptr;
        if(!owner||owner!=townDebugTask2){
            lagi::e021DispatchGate.failE022(gModuleManager);
            if(townDebugTask2)townDebugTask2->getTask()->markPaused();
        }
    }]=] 1 source)
  set(${output_var} "#include \"lagi/native_e022_owner.h\"\n${source}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_e022_module_dispatch input_text output_var)
  set(source "${input_text}")
  set(anchor "s32 setNextGameStatus(s32 r4)\n{")
  lagi_e021_hook("${source}" "${anchor}" [=[s32 setNextGameStatus(s32 r4)
{
    // Reject direct/debug requests for E022, and external exits during E022.
    if(r4==0x0d&&(gGameStatus.m4_gameStatus!=0x0c||!lagi::e021DispatchGate.retired(gModuleManager)))return -1;
    if(gGameStatus.m4_gameStatus==0x0d&&(r4!=0x58||!lagi::e021DispatchGate.e022CampQueued(gModuleManager)))return -1;]=] 1 source)
  set(anchor [=[    if(gGameStatus.m4_gameStatus==0x0c&&(!lagi::e021DispatchGate.retired(pWorkArea)||gGameStatus.m8_nextGameStatus))return;]=])
  lagi_e021_hook("${source}" "${anchor}" [=[    if(lagiHoldE022ModuleTransition(pWorkArea,gGameStatus.m8_nextGameStatus!=0))return;
    if(gGameStatus.m8_nextGameStatus==0x0d&&(gGameStatus.m4_gameStatus!=0x0c||!lagi::e021DispatchGate.releasedE022(pWorkArea)))return;
    if(gGameStatus.m4_gameStatus==0x0c&&
       !(lagi::e021DispatchGate.retired(pWorkArea)&&!gGameStatus.m8_nextGameStatus)&&
       !(lagi::e021DispatchGate.releasedE022(pWorkArea)&&gGameStatus.m8_nextGameStatus==0x0d))return;
    if(gGameStatus.m4_gameStatus==0x0d&&
       !(lagi::e021DispatchGate.retiredE022(pWorkArea)&&!gGameStatus.m8_nextGameStatus)&&
       !(lagi::e021DispatchGate.e022CampQueued(pWorkArea)&&gGameStatus.m8_nextGameStatus==0x58))return;]=] 1 source)
  set(anchor [=[        if(gGameStatus.m4_gameStatus==0x0c){
            if(gGameStatus.m2==0&&!pWorkArea->m8&&!gGameStatus.m8_nextGameStatus&&
                lagi::e021DispatchGate.retired(pWorkArea)){
                // E022 is not admitted yet. Queue the authored successor and
                // hold the module here; never invoke the unsupported loader.
                exitMenuTaskSub1TaskDrawSub1(pWorkArea,0x0c);
                if(gGameStatus.m8_nextGameStatus==0x0d&&lagi::e021DispatchGate.following(pWorkArea))
                    lagi::platform::logging::writef("[E021] following status queued current=0C next=0D; E022 loader held\n");
            }
            return;
        }]=])
  lagi_e021_hook("${source}" "${anchor}" [=[        if(gGameStatus.m4_gameStatus==0x0c&&!lagi::e021DispatchGate.releasedE022(pWorkArea)){
            if(gGameStatus.m2==0&&!pWorkArea->m8&&!gGameStatus.m8_nextGameStatus&&
                lagi::e021DispatchGate.retired(pWorkArea)){
                exitMenuTaskSub1TaskDrawSub1(pWorkArea,0x0c);
                if(gGameStatus.m8_nextGameStatus==0x0d&&lagi::e021DispatchGate.following(pWorkArea)&&
                    lagi::e021DispatchGate.releaseE022(pWorkArea,0x0c,0x0d,true,true))
                    lagi::platform::logging::writef("[E022] authored successor admitted current=0C next=0D\n");
            }
            return;
        }]=] 1 source)
  set(anchor [=[if (!(gGameStatus.m4_gameStatus==0x0b&&gGameStatus.m8_nextGameStatus==0x0c&&lagi::e021DispatchGate.released(pWorkArea)) &&]=])
  lagi_e021_hook("${source}" "${anchor}" [=[if (!(gGameStatus.m4_gameStatus==0x0b&&gGameStatus.m8_nextGameStatus==0x0c&&lagi::e021DispatchGate.released(pWorkArea)) &&
                    !(gGameStatus.m4_gameStatus==0x0c&&gGameStatus.m8_nextGameStatus==0x0d&&lagi::e021DispatchGate.releasedE022(pWorkArea)) &&]=] 1 source)
  set(anchor "    case 0x4A: // load savegame?")
  lagi_e021_hook("${source}" "${anchor}" [=[    case 0x0D: // MAIN 06027CBE..06027D04: original story changes and Camp subscene 2.
        if(!gModuleManager||pWorkArea!=gModuleManager||gModuleManager->m8||gGameStatus.m2!=0||
           !lagi::e021DispatchGate.queueE022Camp(pWorkArea,gGameStatus.m4_gameStatus,gGameStatus.m8_nextGameStatus,true))return -1;
        mainGameState.setBit(40);
        mainGameState.clearBit(107);
        mainGameState.setBit(110);
        mainGameState.setBit(109);
        mainGameState.setBit(7);
        mainGameState.clearBit(8);
        setNextGameStatus(0x58);
        lagi::platform::logging::writef("[E022] authored story flags committed; Camp status=58\n");
        break;
    case 0x4A: // load savegame?]=] 1 source)
  set(${output_var} "#include \"lagi/native_e022_owner.h\"\n${source}" PARENT_SCOPE)
endfunction()
