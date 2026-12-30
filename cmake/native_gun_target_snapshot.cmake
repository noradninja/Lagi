# Preserve authored shot delays, selected slots and camera progression.
# Only skip unavailable targets; never compact or retarget the snapshot.
function(lagi_replace_target_anchor anchor replacement expected)
 string(REPLACE "${anchor}" "" removed "${source_text}")
 string(LENGTH "${source_text}" before)
 string(LENGTH "${removed}" after)
 string(LENGTH "${anchor}" length)
 math(EXPR count "(${before}-${after})/${length}")
 if(NOT count EQUAL expected)
  message(FATAL_ERROR "Native gun target boundary changed (${count}/${expected}): ${anchor}")
 endif()
 string(REPLACE "${anchor}" "${replacement}" source_text "${source_text}")
 set(source_text "${source_text}" PARENT_SCOPE)
endfunction()
string(PREPEND source_text "#include \"lagi/native_target_snapshot.h\"\n")
if(relative_path STREQUAL "battle/gunShotRootTask.cpp")
 lagi_replace_target_anchor("s_battleEnemy* selectedTarget = targets[pThis->mD4_currentSelectedEnemy];"
  "auto* selectedTarget = lagi::nativeActiveTargetAt(targets,pThis->mD4_currentSelectedEnemy);" 1)
 lagi_replace_target_anchor("if (selectedTarget->m0_isActive > 0)" "if (selectedTarget)" 8)
 lagi_replace_target_anchor("args.m0 = selectedTarget->m4_targetable;" "args.m0 = selectedTarget;" 8)
 foreach(offset IN ITEMS 1 2)
  lagi_replace_target_anchor("if (targets[pThis->mD4_currentSelectedEnemy + ${offset}]->m0_isActive > 0)"
   "if (auto* next=lagi::nativeActiveTargetAt(targets,pThis->mD4_currentSelectedEnemy + ${offset}))" 1)
  lagi_replace_target_anchor("args.m0 = targets[pThis->mD4_currentSelectedEnemy + ${offset}]->m4_targetable;" "args.m0 = next;" 1)
 endforeach()
elseif(relative_path STREQUAL "battle/battleEngine.cpp")
 set(snapshot "gBattleManager->m10_battleOverlay->mC_targetSystem->m0_enemyTargetables")
 set(selected "lagi::nativeActiveTargetAt(${snapshot},pThis->m398_currentSelectedEnemy)")
 lagi_replace_target_anchor("sBattleTargetable* pEntry = ${snapshot}[iVar2]->m4_targetable;\n                pEntry->m50_flags &= ~0x200000;"
  "if (auto* pEntry=lagi::nativeLiveTargetAt(${snapshot},iVar2)) pEntry->m50_flags &= ~0x200000;" 1)
 lagi_replace_target_anchor("${snapshot}[pThis->m398_currentSelectedEnemy]->m4_targetable->m50_flags |= 0x200000;"
  "if (auto* selected=${selected}) selected->m50_flags |= 0x200000;" 1)
 lagi_replace_target_anchor("pThis->m40C_gunTarget = *getBattleTargetablePosition(*${snapshot}[pThis->m398_currentSelectedEnemy]->m4_targetable) + gBattleManager->m10_battleOverlay->m4_battleEngine->m1A0_battleAutoScrollDelta;"
  "if (auto* selected=${selected}) pThis->m40C_gunTarget = *getBattleTargetablePosition(*selected) + gBattleManager->m10_battleOverlay->m4_battleEngine->m1A0_battleAutoScrollDelta;" 4)
 lagi_replace_target_anchor("${snapshot}[i]->m4_targetable->m50_flags &= ~0x200000;"
  "if (auto* entry=lagi::nativeLiveTargetAt(${snapshot},i)) entry->m50_flags &= ~0x200000;" 1)
 # Missing target before a committed shot: allow cancel and rotation, but
 # do not start the energy-consuming phase for an unavailable selection.
 lagi_replace_target_anchor("            pThis->m38D_battleSubMode = 3;\n            pThis->m384_battleModeDelay = 0;\n            break;\n        }\n    case 3: // consume energy bar"
  "            if (!${selected}) break;\n            pThis->m38D_battleSubMode = 3;\n            pThis->m384_battleModeDelay = 0;\n            break;\n        }\n    case 3: // consume energy bar" 1)
 # A zero count is a transient registry publication, not a committed shot.
 # Keep the existing cancellation path available even when there is no
 # target to select. Close the selection-only block before input handling.
 set(count "gBattleManager->m10_battleOverlay->mC_targetSystem->m20A_numSelectableEnemies")
 set(input_boundary [=[            gBattleManager->m10_battleOverlay->m8_gridTask->m140_desiredCameraTarget[2] = -vecDistance(*pThis->m3D4_pCurrentCameraPosition, *pThis->m3D8_pDesiredCameraPosition);

            if ((graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 6) == 0)]=])
 set(open_cancel [=[            gBattleManager->m10_battleOverlay->m8_gridTask->m140_desiredCameraTarget[2] = -vecDistance(*pThis->m3D4_pCurrentCameraPosition, *pThis->m3D8_pDesiredCameraPosition);
        }

            if ((graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 6) == 0)]=])
 lagi_replace_target_anchor("${input_boundary}" "${open_cancel}" 1)
 lagi_replace_target_anchor("if (!${selected}) break;\n            pThis->m38D_battleSubMode = 3;\n            pThis->m384_battleModeDelay = 0;\n            break;\n        }\n    case 3: // consume energy bar"
  "if (${count} <= 0 || !${selected}) break;\n            pThis->m38D_battleSubMode = 3;\n            pThis->m384_battleModeDelay = 0;\n            break;\n    case 3: // consume energy bar" 1)
 foreach(index IN ITEMS "pThis->m384_battleModeDelay" "0")
  lagi_replace_target_anchor("${snapshot}[${index}]->m4_targetable->m50_flags |= 0x20000;\n                    ${snapshot}[${index}]->m4_targetable->m50_flags &= ~0x10000;"
   "if (auto* entry=lagi::nativeLiveTargetAt(${snapshot},${index})) { entry->m50_flags |= 0x20000; entry->m50_flags &= ~0x10000; }" 1)
 endforeach()
endif()
