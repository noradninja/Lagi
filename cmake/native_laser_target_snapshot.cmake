# Keep the original selected-slot loop and timer. A frozen player-turn
# snapshot can refer to registry entries whose target pointer is now null.
# Only change the root's lookup, not selection order or registry retirement.
set(laser_target_check [=[if (!(gBattleManager->m10_battleOverlay->mC_targetSystem->m0_enemyTargetables[i]->m4_targetable->m50_flags & 0x40000))]=])
set(laser_target_each [=[pThis->m8_individualLaser[i].m0_targetable = gBattleManager->m10_battleOverlay->mC_targetSystem->m0_enemyTargetables[i]->m4_targetable;]=])
set(laser_target_single [=[pThis->m8_individualLaser[i].m0_targetable = gBattleManager->m10_battleOverlay->mC_targetSystem->m0_enemyTargetables[0]->m4_targetable;]=])
foreach(anchor IN ITEMS laser_target_check laser_target_each laser_target_single)
 string(FIND "${source_text}" "${${anchor}}" laser_target_found)
 if(laser_target_found LESS 0)
  message(FATAL_ERROR "Native laser target snapshot boundary changed: ${anchor}")
 endif()
endforeach()
string(REPLACE "${laser_target_check}" "" laser_target_removed "${source_text}")
string(LENGTH "${source_text}" laser_target_before_length)
string(LENGTH "${laser_target_removed}" laser_target_after_length)
string(LENGTH "${laser_target_check}" laser_target_anchor_length)
math(EXPR laser_target_check_count "(${laser_target_before_length}-${laser_target_after_length})/${laser_target_anchor_length}")
if(NOT laser_target_check_count EQUAL 2)
 message(FATAL_ERROR "Native laser target snapshot loop count changed")
endif()
string(PREPEND source_text "#include \"lagi/native_target_snapshot.h\"\n")
string(REPLACE "${laser_target_check}" [=[if (auto* selected=lagi::nativeLiveTargetAt(gBattleManager->m10_battleOverlay->mC_targetSystem->m0_enemyTargetables,i))]=] source_text "${source_text}")
string(REPLACE "${laser_target_each}" [=[pThis->m8_individualLaser[i].m0_targetable = selected;]=] source_text "${source_text}")
string(REPLACE "${laser_target_single}" [=[// Native repeated-target mode still uses slot zero, never a replacement.
                    (void)selected;
                    auto* first=lagi::nativeLiveTargetAt(gBattleManager->m10_battleOverlay->mC_targetSystem->m0_enemyTargetables,0);
                    if (!first) continue;
                    pThis->m8_individualLaser[i].m0_targetable = first;]=] source_text "${source_text}")
