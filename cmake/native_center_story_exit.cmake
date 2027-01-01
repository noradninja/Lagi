include("${CMAKE_CURRENT_LIST_DIR}/LagiFieldCallbackBoundary.cmake")

function(lagi_adapt_center_story_exit source output_var)
  lagi_field_callback_replace_exact("${source}" "p_workArea lagiLoadNativeWorldBoundary(p_workArea,s32);"
    [=[#include "lagi_disc_change.inc"
p_workArea lagiLoadNativeWorldBoundary(p_workArea,s32);]=] "change owner" source)
  lagi_field_callback_replace_exact("${source}" "    NULL,               // 5: native CHANGE.PRG - deferred"
    "    lagiLoadDiscChange, // 5: CHANGE.PRG" "change dispatch" source)
  # MAIN 06027AC6/8. Let the normal movie task select the CPK and retire.
  set(anchor "    case 0x4A: // load savegame?")
  lagi_field_callback_replace_exact("${source}" "${anchor}" [=[    case 0x0E: // MAIN 06027D0A -> 060283F2
        setNextGameStatus(0x0F);
        break;
    case 0x0F: // MAIN 06027D0E, byte 0604A3FD |= 20
        mainGameState.setBit(0x2A);
        setNextGameStatus(0x10);
        break;
    case 0x10: // MAIN 06027D70, Disc One completion
        mainGameState.setBit(89);
        mainGameState.clearBit(119);
        mainGameState.clearBit(110);
        mainGameState.setBit(112);
        mainGameState.clearBit(109);
        mainGameState.setBit(111);
        mainGameState.setPackedBits(0xd4,2,1);
        setNextGameStatus(0x11);
        break;
    case 0x11: // MAIN 06027DC6
        setNextGameStatus(0x4C);
        break;
    case 0x4A: // load savegame?]=] "center normal exits" source)

  # The scheduler can unlink either owner before module Draw sees it finish.
  lagi_field_callback_replace_exact("${source}"
    "if(gGameStatus.m4_gameStatus==lagi::garilStoryBattleStatus){"
    "if(gGameStatus.m4_gameStatus==lagi::garilStoryBattleStatus ||
       gGameStatus.m4_gameStatus==0x0E || gGameStatus.m4_gameStatus==0x0F ||
       gGameStatus.m4_gameStatus==0x10 || gGameStatus.m4_gameStatus==0x11 ||
       gGameStatus.m4_gameStatus==0x4C){"
    "center owner lifetime" source)

  # Only inspect the battle result after the manager has retired its overlay.
  # MAIN 060274EE handles result 2 before calling the status exit routine.
  set(anchor "if (gGameStatus.m4_gameStatus == 0x0B && gBattleManager->mE == 2)")
  lagi_field_callback_replace_exact("${source}" "${anchor}" [=[if (gGameStatus.m4_gameStatus == 0x0E || gGameStatus.m4_gameStatus == 0x10)
        {
            auto* task = lagi::tasks::find_linked_work_area_task(gBattleManager);
            if (!task || task->isFinished() || gBattleManager->m0_status != 1 ||
                gBattleManager->m10_battleOverlay)
                return;
            lagi::platform::logging::writef("[CenterExit] result=%d next=%02X\n",
                int(gBattleManager->mE), unsigned(gGameStatus.m8_nextGameStatus));
        }
        if ((gGameStatus.m4_gameStatus == 0x0B || gGameStatus.m4_gameStatus == 0x0E || gGameStatus.m4_gameStatus == 0x10) &&
            gBattleManager->mE == 2)]=] "center battle result" source)
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
