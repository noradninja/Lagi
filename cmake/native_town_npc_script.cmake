# Native CARA and CAMP script entry points share the same 17C NPC body.
# Extract the already validated Camp adapters into the common town script TU.
function(lagi_make_town_npc_script_bodies town_source zoah_source output)
 set(bodies "")
 foreach(name IN ITEMS setupNpcAnimation turnNpcToAngle turnNpcTowardsNpc turnNpcBackToSavedAngle scheduleNpcAnimation)
  set(source "${town_source}")
  if(name STREQUAL "scheduleNpcAnimation")
   set(source "${zoah_source}")
  endif()
  if(name STREQUAL "turnNpcToAngle")
   set(signature "static void turnNpcToAngle(")
  else()
   set(signature "s32 ${name}(")
  endif()
  string(FIND "${source}" "${signature}" first REVERSE)
  if(first LESS 0)
   message(FATAL_ERROR "Shared NPC function missing: ${name}")
  endif()
  string(SUBSTRING "${source}" ${first} -1 tail)
  string(FIND "${tail}" "\n}\n" last)
  if(last LESS 0)
   message(FATAL_ERROR "Shared NPC function boundary changed: ${name}")
  endif()
  math(EXPR last "${last} + 2")
  string(SUBSTRING "${tail}" 0 ${last} body)
  string(REPLACE "\r\n" "\n" body "${body}")
  if(name STREQUAL "setupNpcAnimation" OR name STREQUAL "scheduleNpcAnimation")
   string(REPLACE "{\n    sNPC* pNPC ="
    "{\n    animIndex = static_cast<s8>(animIndex);\n    controlState = static_cast<s8>(controlState);\n    sNPC* pNPC =" body "${body}")
  endif()
  # Same native return-register contract as the accepted Camp adapters.
  if(name STREQUAL "setupNpcAnimation")
   set(native_return "return pNPC->mE_controlState;")
  elseif(name STREQUAL "scheduleNpcAnimation")
   set(native_return "return animIndex == 0 ? 0x159 : controlState;")
  elseif(name STREQUAL "turnNpcTowardsNpc")
   set(native_return "return pNPC1->mC;")
  else()
   set(native_return "return pNPC->mC;")
  endif()
  string(REPLACE "return 0;" "${native_return}" body "${body}")
  string(APPEND bodies "${body}\n\n")
 endforeach()
 string(REPLACE "sZoahNPC" "sNPC" bodies "${bodies}")
 string(REGEX REPLACE "static_cast<sNPC\\*>\\((pNPC[12]?)\\)" "\\1" bodies "${bodies}")
 string(REPLACE "setupNpcAnimation" "lagiTownScriptSetNpcAnimation" bodies "${bodies}")
 string(REPLACE "turnNpcToAngle" "lagiTownScriptTurnNpcToAngle" bodies "${bodies}")
 string(REPLACE "turnNpcTowardsNpc" "lagiTownScriptTurnNpcTowardsNpc" bodies "${bodies}")
 string(REPLACE "turnNpcBackToSavedAngle" "lagiTownScriptTurnNpcBack" bodies "${bodies}")
 string(REPLACE "scheduleNpcAnimation" "lagiTownScriptScheduleNpcAnimation" bodies "${bodies}")
 set(${output} "${bodies}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_caravan_npc_script input output)
 set(text "${input}")
 set(old [=[        overlayScriptFunctions.m_threeArg[0x06074250] = {&turnNpcTowardsNpc, "turnNpcTowardsNpc"};]=])
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last OR text MATCHES "0x06074320|0x06074618|0x0607471c")
  message(FATAL_ERROR "Native Caravan dialogue NPC callback boundary changed")
 endif()
 string(REPLACE "${old}" [=[        overlayScriptFunctions.m_threeArg[0x06074250] = {&lagiTownScriptTurnNpcTowardsNpc, "turnNpcTowardsNpc"};
        overlayScriptFunctions.m_twoArg[0x06074320] = {&lagiTownScriptTurnNpcBack, "turnNpcBackToSavedAngle"};
        overlayScriptFunctions.m_threeArg[0x06074618] = {&lagiTownScriptSetNpcAnimation, "setupNpcAnimation"};
        overlayScriptFunctions.m_threeArg[0x0607471c] = {&lagiTownScriptScheduleNpcAnimation, "scheduleNpcAnimation"};]=] text "${text}")
 # CARA06075B30/48: switch Edge's authored animation table and the
 # scripted-control bit. Both must happen before subsequent animation calls.
 set(anchor [=[struct TWN_CARA_data* gTWN_CARA = NULL;]=])
 string(FIND "${text}" "${anchor}" first)
 string(FIND "${text}" "${anchor}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last OR text MATCHES "0x06075b30|0x06075b48")
  message(FATAL_ERROR "Caravan Edge animation table switch boundary changed")
 endif()
 string(REPLACE "${anchor}" [=[static s32 caravanEdgeScriptAnimationMode(bool scripted)
{
    sNPC* edge = getNpcDataByIndex(0);
    // The two Saturn routines use the current overlay, not a new bundle.
    edge->m30_animationTable = gCurrentTownOverlay->getSaturnPtr(
        scripted ? 0x06087420 : 0x06087AF8);
    edge->mC = scripted ? (edge->mC | 1) : (edge->mC & ~1);
    return edge->mC;
}
static s32 caravanEnterEdgeScriptAnimationMode()
{
    return caravanEdgeScriptAnimationMode(true);
}
static s32 caravanLeaveEdgeScriptAnimationMode()
{
    return caravanEdgeScriptAnimationMode(false);
}
struct TWN_CARA_data* gTWN_CARA = NULL;]=] text "${text}")
 set(anchor [=[        overlayScriptFunctions.m_zeroArg[0x060540f8] = {&returnZero, "returnZero"};]=])
 string(FIND "${text}" "${anchor}" first)
 string(FIND "${text}" "${anchor}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Caravan Edge script registration boundary changed")
 endif()
 string(REPLACE "${anchor}" [=[        overlayScriptFunctions.m_zeroArg[0x06075b30] = {&caravanEnterEdgeScriptAnimationMode, "Edge scripted animation table"};
        overlayScriptFunctions.m_zeroArg[0x06075b48] = {&caravanLeaveEdgeScriptAnimationMode, "Edge walking animation table"};
        overlayScriptFunctions.m_zeroArg[0x060540f8] = {&returnZero, "returnZero"};]=] text "${text}")
 string(PREPEND text "#include \"lagi/native_town_npc_script.h\"\n")
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
