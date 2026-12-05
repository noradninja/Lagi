# Preserve ordinary result handling; a failed special dispatch must not
# advance to phase7 or bypass the authored growth sequence.
function(lagi_adapt_boss_result_dispatch input_text output_var)
  set(source "${input_text}")
  set(anchor [=[void battleResultScreen_updateSub17(sBattleResultScreen* pThis)
{
    if (isCurrentBattleID(0x1A, 0) || isCurrentBattleID(0xe, 2) || isCurrentBattleID(0x16, 0) || isCurrentBattleID(4, 0) || isCurrentBattleID(0x11, 0))
    {
        Unimplemented(); // boss victory: create story progression task, set dragon level, write game flags
        return;
    }
    createBattleEndTask(pThis, 0);
    battleEngine_resetBattleCameraPreset();
}]=])
  set(replacement [=[bool battleResultScreen_updateSub17(sBattleResultScreen* pThis)
{
    if (isCurrentBattleID(0x11, 0))
        return lagiDispatchGarilBossGrowth(pThis);
    if (isCurrentBattleID(0x1A, 0) || isCurrentBattleID(0xe, 2) || isCurrentBattleID(0x16, 0) || isCurrentBattleID(4, 0))
    {
        Unimplemented(); // other authored growth routes remain unsupported
        return false;
    }
    createBattleEndTask(pThis, 0);
    battleEngine_resetBattleCameraPreset();
    return true;
}]=])
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Boss result dispatcher boundary changed")
  endif()
  string(REPLACE "${anchor}" "${replacement}" source "${source}")
  set(anchor [=[            battleResultScreen_updateSub17(pThis);
            pThis->m72++;]=])
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Boss result dismissal handoff boundary changed")
  endif()
  string(REPLACE "${anchor}" [=[            if (battleResultScreen_updateSub17(pThis))
                pThis->m72++;
            else {
                PDS_Log("[GarilGrowth] result handoff rejected; retaining result task\n");
                pThis->m4 = 0x5A;
            }]=] source "${source}")
  set(${output_var} "#include \"lagi/native_boss_result_dispatch.h\"\n${source}" PARENT_SCOPE)
endfunction()
