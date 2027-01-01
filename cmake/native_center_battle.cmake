# Optional native center encounter from yaz0r/Azel e00955efc2ce962f0d4a6a499647a7bb8c649acc.
# Keep the shared Azel pin and its earlier formation ABI for every other area.
include("${CMAKE_CURRENT_LIST_DIR}/LagiFieldCallbackBoundary.cmake")
set(center_dir "${LAGI_AZEL_GENERATED_ROOT}/center")
file(MAKE_DIRECTORY "${center_dir}")
function(lagi_center_source relative_path digest)
 if(digest STREQUAL "baseline")
  set(input "${LAGI_AZEL_SOURCE_ROOT}/battle/${relative_path}")
 else()
  set(input "${LAGI_CENTER_AZEL_ROOT}/battle/${relative_path}")
 endif()
 set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${input}")
 file(READ "${input}" src)
 string(REPLACE "\r\n" "\n" src "${src}")
 string(SHA256 actual "${src}")
 if(NOT digest STREQUAL "baseline" AND NOT actual STREQUAL digest)
  message(FATAL_ERROR "Unexpected center Azel input: ${input}. Use e00955efc2ce962f0d4a6a499647a7bb8c649acc")
 endif()
 get_filename_component(name "${relative_path}" NAME)
 # Private type names prevent ODR violations across the different layouts.
 foreach(symbol IN ITEMS sEntityGroup sFormationPositionBlock sFormationTaskBase
                         sFormationTransitionTask formationUpdateCallback createBattleEnemyModels
                         sItemVisualEffectTask createItemVisualEffect)
  string(REPLACE "${symbol}" "lagiCenter_${symbol}" src "${src}")
 endforeach()
 foreach(header IN ITEMS battleFormationBase battleEnemyModels battleEnemyProjectile itemVisualEffect battleHitModel)
  string(REPLACE "\"battle/${header}.h\"" "\"${header}.h\"" src "${src}")
 endforeach()
 string(REPLACE "#include \"PDS.h\"" "#include \"lagi/lagi_azel_upstream_prelude.h\"" src "${src}")
 if(name STREQUAL "berserk_berserkerRage.cpp")
  # Only the upstream bolt service is used by X0. Leave player attacks pinned.
  string(FIND "${src}" "static void sBerserkerRageTask_Delete(" end)
  if(end LESS 0)
   message(FATAL_ERROR "Review shared bolt service boundary")
  endif()
  string(SUBSTRING "${src}" 0 ${end} src)
  string(REPLACE "sBerserkerRage" "lagiCenter_sBerserkerRage" src "${src}")
 endif()
 if(name STREQUAL "BTL_A7_2_env.cpp" OR name STREQUAL "BTL_X0_env.cpp")
  # Wave updates read last frame's native Y values. Give queued DMA its own
  # Saturn-order copy within the same task allocation, as in E011.
  string(PREPEND src "#include \"lagi/native_line_table.h\"\n")
  lagi_field_callback_replace_exact("${src}"
   "pThis->m7C_lineScrollParams.m0_buffer = allocateHeapForTask(pThis, 0xC00);"
   [=[auto* nativeRows = static_cast<u8*>(allocateHeapForTask(pThis, 2 * 0xC00));
    pThis->m7C_lineScrollParams.m0_buffer = nativeRows;
    if (!nativeRows) return;
    auto* dmaRows = nativeRows + 0xC00;
    std::memset(dmaRows, 0, 0xC00);]=] "${name}/line storage" src)
  lagi_field_callback_replace_exact("${src}"
   "setupCinematicBarData(1, { (u32*)pThis->m7C_lineScrollParams.m0_buffer, 0xC00 / 4 }, 0x25E24000, 0xC0);"
   "setupCinematicBarData(1, { reinterpret_cast<u32*>(dmaRows), 0xC00 / 4 }, 0x25E24000, 0xC0);"
   "${name}/line transfer" src)
  lagi_field_callback_replace_exact("${src}"
   "updateWaveDistortionParams(&pThis->m7C_lineScrollParams);"
   [=[auto* nativeRows = static_cast<u8*>(pThis->m7C_lineScrollParams.m0_buffer);
        if (!nativeRows) return;
        updateWaveDistortionParams(&pThis->m7C_lineScrollParams);
        lagi::serializeNativeLineTable(nativeRows, nativeRows + 0xC00, 224u * 3u);]=]
   "${name}/line publication" src)
 endif()
 if(name STREQUAL "BTL_X0_formation.cpp")
  # The Saturn work area offsets are field names, not native C++ offsets.
  string(REPLACE "#include \"battle/battleManager.h\"" "#include \"battle/battleManager.h\"\n#include \"battle/battleGrid.h\"" src "${src}")
  string(REPLACE "u8* pGrid = (u8*)gBattleManager->m10_battleOverlay->m8_gridTask;"
   "auto* pGrid = gBattleManager->m10_battleOverlay->m8_gridTask;" src "${src}")
  lagi_field_callback_replace_exact("${src}" "memcpy(pGrid + 0xE4, pGrid + 0x134, 0x18);"
   "pGrid->mE4_currentCameraReferenceCenter = pGrid->m134_desiredCameraPosition;
            pGrid->mF0_currentCameraReferenceForward = pGrid->m140_desiredCameraTarget;" "X0 camera references" src)
  lagi_field_callback_replace_exact("${src}" "memset(pGrid + 0x108, 0, 0x18);"
   "pGrid->m108_deltaCameraPosition.zeroize();
            pGrid->m114_deltaCameraTarget.zeroize();" "X0 camera deltas" src)
  string(REPLACE "*(s32*)(pGrid + 0x1C0)" "pGrid->m1BC_cameraRotationStep[1]" src "${src}")
  if(src MATCHES "pGrid [+]")
   message(FATAL_ERROR "X0 grid still uses guest offsets")
  endif()
 endif()
 if(name STREQUAL "BTL_A7_2_enemy.cpp")
  # 060575A6 clears the scheduled draw before creating the bone debris.
  # The generic base and the concrete task each have a draw member.
  lagi_field_callback_replace_exact("${src}" "pThis->m_DrawMethod = nullptr;"
   "static_cast<sBTL_A7_2_Punisher*>(pThis)->m_DrawMethod = nullptr;"
   "Punisher death draw owner" src)
 endif()
 if(name STREQUAL "BTL_X0_enemy.h")
  lagi_field_callback_replace_exact("${src}" "u8 m60_pad[4];" "u16 m60_recovery; u16 m62_pad;" "X0 recovery" src)
 endif()
 if(name STREQUAL "BTL_X0_enemy.cpp")
  lagi_field_callback_replace_exact("${src}" "Unimplemented(); // complex beam spawning state machine with camera, fade, and damage"
   "#include \"lagi_x0_rage.inc\"" "X0 multi-beam update" src)
  string(PREPEND src "#include \"lagi/platform.h\"\n")
  lagi_field_callback_replace_exact("${src}" "if (pPrimary->m18_drawFunction)\n            pPrimary->m18_drawFunction(pPrimary);"
   "#include \"lagi_x0_body.inc\"" "X0 body and hidden hotpoints" src)
  # 0605E7DC..0605E844. The negative orbit has the same speed as the
  # positive one. The first frame uses the same source and offset as Update.
  lagi_field_callback_replace_exact("${src}" "fixedPoint((s32)0xFF2588C0)" "fixedPoint(-0xDA740)" "X0 negative orbit" src)
  lagi_field_callback_replace_exact("${src}" [=[angle.m8_Z = fixedPoint(pTask->m54_currentRotation);
        sVec3_FP rot = {};
        battleEngineSub1_UpdateSub2(&pTask->m18_cameraPosition, pDragon->m8_position, angle, rot);]=]
   [=[angle.m4_Y = fixedPoint(pTask->m4C_targetRotation);
        battleEngineSub1_UpdateSub2(&pTask->m18_cameraPosition,
            *static_cast<sVec3_FP*>(pTask->m8_hotpoint2),
            readSaturnVec3(g_BTL_X0->getSaturnPtr(0x060b7518)), angle);]=] "X0 opening camera" src)
  lagi_field_callback_replace_exact("${src}" [=[// 0605f1d8
void sBTL_X0_MultiBeamTask::Delete(sBTL_X0_MultiBeamTask* pThis)
{]=] [=[// 0605f1d8
void sBTL_X0_MultiBeamTask::Delete(sBTL_X0_MultiBeamTask* pThis)
{
    lagi::platform::logging::writef("[X0Rage] delete frame=%d volleys=%u phase=%d camera=%d miss=%d\n",
        int(pThis->m5E_frameCounter), unsigned(pThis->m58_state0), int(pThis->m5B_phase),
        int(pThis->m48_cameraActive), int(pThis->m6C_cameraFlag));]=] "X0 attack exit trace" src)
  # Report each reachable upstream omission once without changing the handler.
  string(REPLACE "Unimplemented();" [=[do {
        static bool reported = false;
        if (!reported) {
            reported = true;
            lagi::platform::logging::writef("[X0Missing] function=%s line=%d\n", __func__, __LINE__);
        }
        Unimplemented();
    } while (false);]=] src "${src}")
  string(PREPEND src "#include \"lagi/native_task_disposal.h\"\n")
  lagi_field_callback_replace_exact("${src}" "#include \"battle/berserkEffects.h\"" [=[#include "battle/berserkEffects.h"
#include "battle/homingLaser.h"
#include "battle/battleResultScreen.h"
#include "kernel/fade.h"
#include "lagi_hidden_hotpoints.inc"
void playAnimationGenericSub0(s_3dModel*);
struct lagiCenter_sFormationTaskBase;
p_workArea formationCreateIntroEffectImpl(lagiCenter_sFormationTaskBase*, sSaturnPtr, s8);
void berserkerRage_createBolt(p_workArea, sVec3_FP*, sVec3_FP*, s16, s16, s32, s32, s32, s32);
static void sHomingLaserTask_shiftTrailSegmentsNoScroll(sHomingLaserTrailData* trail, sVec3_FP* pos) {
    sVec3_FP zero = {};
    sHomingLaserTask_shiftTrailSegments(trail, pos, &zero);
}]=] "X0 shared effects" src)
 endif()
 if(name STREQUAL "BTL_X0_enemy.cpp" OR name STREQUAL "battleHitModel.cpp")
  # These tasks own model vectors, even when the overlay is torn down early.
  if(name STREQUAL "battleHitModel.cpp")
   string(PREPEND src "#include \"lagi/native_task_disposal.h\"\n")
   set(owners sBattleHitModel)
  else()
   set(owners sBTL_X0_EnemyModel sBTL_X0_AttackSubPart)
  endif()
  foreach(type IN LISTS owners)
   string(REGEX MATCHALL "${type}[*] [A-Za-z]+ = create[^;]+" sites "${src}")
   list(LENGTH sites count)
   if((type STREQUAL "sBTL_X0_EnemyModel" AND NOT count EQUAL 2) OR
      (NOT type STREQUAL "sBTL_X0_EnemyModel" AND NOT count EQUAL 1))
    message(FATAL_ERROR "Review X0 model owners: ${type}")
   endif()
   list(REMOVE_DUPLICATES sites)
   foreach(site IN LISTS sites)
    string(REGEX MATCH "[*] ([A-Za-z]+) =" match "${site}")
    set(var "${CMAKE_MATCH_1}")
    string(REPLACE "${site};" "${site};
    if (${var}) lagi::tasks::register_work_area_disposer(${var}, [](void* area) { delete static_cast<${type}*>(area); });" src "${src}")
   endforeach()
  endforeach()
 endif()
 if(name STREQUAL "BTL_A7_2_enemy.cpp")
  # All five concrete tasks own model vectors. Preserve their typed destructors.
  string(PREPEND src "#include \"lagi/native_task_disposal.h\"\n")
  foreach(kind IN ITEMS Flagship Punisher Smoke Dust HomingMine)
   set(type "sBTL_A7_2_${kind}")
   set(anchor "${type}* pThis = create")
   string(FIND "${src}" "${anchor}" pos)
   if(pos LESS 0)
    message(FATAL_ERROR "Missing center owner ${type}")
   endif()
   string(SUBSTRING "${src}" ${pos} -1 tail)
   string(FIND "${tail}" ";" end)
   math(EXPR len "${end}+1")
   string(SUBSTRING "${tail}" 0 ${len} create)
   lagi_field_callback_replace_exact("${src}" "${create}" "${create}
    if (pThis) lagi::tasks::register_work_area_disposer(pThis, [](void* area) { delete static_cast<${type}*>(area); });" "${type}/disposal" src)
  endforeach()
 endif()
 if(name STREQUAL "battleFormationBase.cpp")
  # Reuse the upstream intro constructor with its parent type adjusted.
  # The existing shared intro task owns update, draw, PCM and cleanup.
  set(intro "${LAGI_AZEL_SOURCE_ROOT}/battle/battleFormationIntroEffect.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${intro}")
  file(READ "${intro}" intro_src)
  string(FIND "${intro_src}" "p_workArea formationCreateIntroEffectImpl(" begin)
  string(FIND "${intro_src}" "// Reads a 12-byte entry" end)
  if(begin LESS 0 OR end LESS_EQUAL begin)
   message(FATAL_ERROR "Review native intro constructor boundary")
  endif()
  math(EXPR len "${end}-${begin}")
  string(SUBSTRING "${intro_src}" ${begin} ${len} constructors)
  string(REPLACE "sFormationTaskBase" "lagiCenter_sFormationTaskBase" constructors "${constructors}")
  string(APPEND src "\n#include \"battle/battleFormationIntroEffect.h\"\n${constructors}")
 endif()
 if(name MATCHES "_env[.]cpp$")
  include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/battle_sky.cmake")
  lagi_battle_sky(src)
 endif()
 set(out "${center_dir}/${name}")
 file(CONFIGURE OUTPUT "${out}" CONTENT "${src}" @ONLY)
 if(name MATCHES "[.]cpp$")
  target_sources(lagi PRIVATE "${out}")
  set_property(SOURCE "${out}" APPEND PROPERTY COMPILE_OPTIONS -fno-strict-aliasing)
 endif()
endfunction()

lagi_center_source(itemVisualEffect.h 3ea091f1c491e16281c4a1586fa5e5293f831b0a052911d058a49a61cae7525c)
lagi_center_source(itemVisualEffect.cpp 1ef5781dbfff5236c6ca24d1b5196c92d493ae1d797468ad2b9447a0e8e02d7f)
lagi_center_source(battleFormationBase.h 1cfc6dae54c2d90affc90a33013422830e2e499569c3dde26a89b0aa3ad0f1cf)
lagi_center_source(battleFormationBase.cpp 8ff6ba16ff14e079a1b0ff7ad5de7a21a4844f89015ff0c797c212f1fbe0265d)
lagi_center_source(battleEnemyModels.h 9248e552702839ef0d7f394b59ce5c5c06098b39cd5228f920c961fb8061e30a)
lagi_center_source(battleEnemyModels.cpp 090411a2f9c9320fc8fb86db2dd1000acceda611d8649828e681a32623a418d8)
lagi_center_source(battleEnemyProjectile.h 39b65ef8c146b63c47da5f4fa2b6140d3b3f4d7ddc5c641b8cbb9857eb61d94c)
lagi_center_source(battleEnemyProjectile.cpp 8f2482f6a69a0932671bd939e5a50d8423c3d973d4c8383a377846d88a71934e)
lagi_center_source(BTL_A7/BTL_A7_2_formation.h bc087925e294636def592c190b82521e9f6e71a6a894493b6b4a58e1d72898fc)
lagi_center_source(BTL_A7/BTL_A7_2_formation.cpp 25c30bc264b1434a94c89ae349a4c9b4045d77218373b1a19323a1c69c39c4fc)
lagi_center_source(BTL_A7/BTL_A7_2_enemy.h 047dd9f9572e98de7d2d49dbca9957a6c7f72a6ebc20595632cceea28d39a702)
lagi_center_source(BTL_A7/BTL_A7_2_enemy.cpp 22912af2abb10f62af1edf9770de03631894c52d029e3f841f95ccb8cabdc1f0)
foreach(unit IN ITEMS BTL_A7_2 BTL_A7_2_env BTL_A7_2_data)
 lagi_center_source("BTL_A7/${unit}.cpp" baseline)
endforeach()
set_property(SOURCE src/integration/lagi_battle_startup_vita.cpp APPEND PROPERTY COMPILE_DEFINITIONS LAGI_CENTER_BATTLE=1)

lagi_center_source(BTL_X0/BTL_X0.cpp 31891be604ba9b43aeb8ed59390d6138ad5a378141fb904dd095125ce83e71d0)
lagi_center_source(BTL_X0/BTL_X0.h d7ab1ca79b5b8c3954b6652abe60853fce005a10c189b0c43205b331b1c069b8)
lagi_center_source(BTL_X0/BTL_X0_data.cpp de9a1ed56f30379ba3f8d7a94733e1a35a0a6b8a42a6202719ef6eacd87a40df)
lagi_center_source(BTL_X0/BTL_X0_data.h 79a7a0ba1ae225440a94121a4b0889693c4a91de130e09c73047fc5697d2c875)
lagi_center_source(BTL_X0/BTL_X0_enemy.cpp e98ad1c8f818cd4a167335ec00faf051ca35dae5b164fa56c21613ea6d216213)
lagi_center_source(BTL_X0/BTL_X0_enemy.h 61ee99c50d6b6ea863e289676bf6ce28ad2137ccdab5272a5651f82474a7e110)
lagi_center_source(BTL_X0/BTL_X0_env.cpp 0f826f4bf39827052797cb1bf777360a72e2a7ff08e2cd03806f93bbc135b8f3)
lagi_center_source(BTL_X0/BTL_X0_env.h 56c83361df7660f306e627c3a929580c8c0f0c79294a9eabdcf054be74e348a6)
lagi_center_source(BTL_X0/BTL_X0_formation.cpp e9c8ab7697c3e6e736df02730301466169b4d98c599bd4ae66b83afaaf971437)
lagi_center_source(BTL_X0/BTL_X0_formation.h a0f231cb63c02119c361f9cc5e1ca3efb70238719165a93b6c0dc148c2b7fe64)
lagi_center_source(battleHitModel.cpp f100fda8ff162ceed85b094bed5c5635e9aae0e017eb7b6bb2daf78ca7bb20c9)
lagi_center_source(battleHitModel.h b3b43d13bbc636b97fef927de92defa1e4feff054da5dbd7363a1a6bd60e401f)
lagi_center_source(berserk_berserkerRage.cpp 3b267ee972131113367d72705c4ef07dd275f3dca2c2a5e6f8875feaffee7591)
