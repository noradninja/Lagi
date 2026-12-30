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
  # Capture the committed game-state mutations at their existing boundary.
  set(audit_begin [=[        if (mainGameState.gameStats.m1_dragonLevel == 8)]=])
  set(audit_begin_new [=[        {
        const auto auditBaseXP = pBattleEngine->m474_XPReceivedFromBattle;
        const auto auditXPBefore = mainGameState.gameStats.m20_XP;
        const auto auditDyneBefore = mainGameState.gameStats.m38_dyne;
        if (mainGameState.gameStats.m1_dragonLevel == 8)]=])
  set(audit_end [=[        battleResultScreen_updateSub5(pBattleEngine->m474_XPReceivedFromBattle);]=])
  set(audit_end_new [=[        battleResultScreen_updateSub5(pBattleEngine->m474_XPReceivedFromBattle);
        const auto& auditStats = mainGameState.gameStats;
        lagi::platform::logging::writef("[BattleXPResult] engine=%p result=%p rank=%d dragon=%u base=%d rated=%d xpBefore=%u xpAfter=%u dyneGrant=%d dyneBefore=%u dyneAfter=%u level=%u\n",
            static_cast<void*>(pBattleEngine), static_cast<void*>(pThis), int(pThis->m80_battleRating),
            unsigned(auditStats.m1_dragonLevel), int(auditBaseXP), int(pBattleEngine->m474_XPReceivedFromBattle),
            unsigned(auditXPBefore), unsigned(auditStats.m20_XP), int(pBattleEngine->m478_dyneReceivedFromBattle),
            unsigned(auditDyneBefore), unsigned(auditStats.m38_dyne), unsigned(auditStats.m0_level)+1);
        for (unsigned i=1;i<5;++i)
            lagi::platform::logging::writef("[BattleXPProficiency] result=%p stage=award axis=%u level=%u xp=%u\n",
                static_cast<void*>(pThis), i, unsigned(auditStats.m4_growthLevels[i])+1, unsigned(auditStats.m80_growthXP[i]));
        }]=])
  set(audit_level [=[            battleResultScreen_checkLevelUp(pThis);]=])
  set(audit_level_new [=[            battleResultScreen_checkLevelUp(pThis);
            lagi::platform::logging::writef("[BattleXPLevel] result=%p old=%u new=%u gained=%d xp=%u\n",
                static_cast<void*>(pThis), unsigned(pThis->m73_oldLevel)+1,
                unsigned(mainGameState.gameStats.m0_level)+1, int(pThis->m74), unsigned(mainGameState.gameStats.m20_XP));
            {
                const unsigned level=mainGameState.gameStats.m0_level;
                const unsigned previous=pThis->m73_oldLevel;
                for(unsigned row=previous+1;row<=level && row<=98;++row)
                    lagi::platform::logging::writef("[BattleXPThreshold] result=%p stage=crossed level=%u xp=%u\n",
                        static_cast<void*>(pThis),row+1,unsigned(readSaturnU32(lagiGrowthRow(row))));
                if(level<98)
                    lagi::platform::logging::writef("[BattleXPThreshold] result=%p stage=next level=%u xp=%u\n",
                        static_cast<void*>(pThis),level+2,unsigned(readSaturnU32(lagiGrowthRow(level+1))));
            }]=])
  set(audit_growth [=[                lagiApplyBattleGrowth(pThis);]=])
  set(audit_growth_new [=[                lagiApplyBattleGrowth(pThis);
                for (unsigned i=1;i<5;++i)
                    lagi::platform::logging::writef("[BattleXPProficiency] result=%p stage=level axis=%u old=%u level=%u xp=%u\n",
                        static_cast<void*>(pThis), i, unsigned(pThis->m75_oldGrowthLevels[i])+1,
                        unsigned(mainGameState.gameStats.m4_growthLevels[i])+1, unsigned(mainGameState.gameStats.m80_growthXP[i]));]=])
  foreach(site audit_begin audit_end audit_level audit_growth)
    string(FIND "${source}" "${${site}}" found)
    if(found LESS 0)
      message(FATAL_ERROR "Battle progression audit ${site} boundary changed")
    endif()
    string(REPLACE "${${site}}" "${${site}_new}" source "${source}")
  endforeach()
  set(${output_var} "#include \"lagi/platform.h\"\n#include \"lagi/native_boss_result_dispatch.h\"\n${source}" PARENT_SCOPE)
endfunction()
