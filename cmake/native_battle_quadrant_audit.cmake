# Optional cross-area observation of the shared native service boundaries.
# Match one actual anchor per site. Never insert a policy or alter a bit.
function(lagi_quadrant_audit_replace anchor replacement)
  string(REPLACE "${anchor}" "" removed "${source_text}")
  string(LENGTH "${source_text}" before)
  string(LENGTH "${removed}" after)
  string(LENGTH "${anchor}" len)
  math(EXPR count "(${before}-${after})/${len}")
  if(NOT count EQUAL 1)
    message(FATAL_ERROR "Native quadrant audit anchor changed: ${anchor} (${count}/1)")
  endif()
  string(REPLACE "${anchor}" "${replacement}" source_text "${source_text}")
  set(source_text "${source_text}" PARENT_SCOPE)
endfunction()

if(relative_path STREQUAL "battle/battleEngine.cpp")
  set(anchor "void battleEngine_FlagQuadrantBitForSafety(u16 uParm1)")
  lagi_quadrant_audit_replace("${anchor}"
    "#include \"lagi_battle_quadrant_audit.inc\"\n\n${anchor}")
  set(anchor "void battleEngine_Init(s_battleEngine* pThis, sSaturnPtr overlayBattleData)\n{")
  lagi_quadrant_audit_replace("${anchor}" "${anchor}\n    lagiResetRadarAudit();")
  set(anchor "void updateBattleIntro(s_battleEngine* pThis)\n{")
  lagi_quadrant_audit_replace("${anchor}" "${anchor}\n    lagiAuditGunReadiness(pThis);")
  foreach(kind IN ITEMS Safety Danger Attack)
    set(anchor "void battleEngine_FlagQuadrantBitFor${kind}(u16 uParm1)\n{")
    lagi_quadrant_audit_replace("${anchor}"
      "${anchor}\n    auto* lagiAuditEngine = gBattleManager->m10_battleOverlay->m4_battleEngine;\n    const unsigned lagiAuditBefore = lagiAuditEngine->m1E0_quadrantBitStatus;\n    const int lagiAuditQ = lagiAuditEngine->m22C_dragonCurrentQuadrant;")
    set(anchor "}\n\nvoid battleEngine_FlagQuadrantFor${kind}(u8 quadrant)")
    lagi_quadrant_audit_replace("${anchor}"
      "    lagiAuditRadar(lagiAuditEngine, \"${kind}\", lagiAuditBefore, unsigned(uParm1), lagiAuditQ);\n${anchor}")
  endforeach()
  set(anchor "void battleEngine_updateQuadrantFromAngle(s_battleEngine* pThis, fixedPoint uParm2, s32 r6)\n{")
  lagi_quadrant_audit_replace("${anchor}"
    "${anchor}\n    const int lagiAuditQ = pThis->m22C_dragonCurrentQuadrant;\n    const unsigned lagiAuditBefore = pThis->m1E0_quadrantBitStatus;")
  set(anchor "}\n\nvoid battleEngine_detectQuadrantFromAngle(s_battleEngine* pThis)")
  lagi_quadrant_audit_replace("${anchor}"
    "    lagiAuditRadar(pThis, \"orbit\", lagiAuditBefore, unsigned(r6), lagiAuditQ);\n${anchor}")
elseif(relative_path STREQUAL "battle/battleOverlay_C.cpp")
  set(anchor "void sBattleOverlayTask_C_InitTargetablesArray(sBattleOverlayTask_C* pThis)\n{")
  lagi_quadrant_audit_replace("${anchor}"
    "#include \"lagi_battle_quadrant_audit.inc\"\n\n${anchor}\n    lagiResetTargetAudit();")
  set(anchor "}\n\nvoid sBattleOverlayTask_C_Draw(sBattleOverlayTask_C* pThis)")
  lagi_quadrant_audit_replace("${anchor}"
    "    lagiAuditTargetEpoch(pEngine);\n${anchor}")
endif()
