# CARA and ZOAH use identical native fixed-camera and day/night lighting
# bodies. Lift the existing Azel implementations into shared town sources;
# do not compile the Zoah overlay just to satisfy two symbols.
function(lagi_extract_town_camera_service source signature output)
 string(FIND "${source}" "${signature}\n{" start)
 if(start LESS 0)
  message(FATAL_ERROR "Shared town camera service missing: ${signature}")
 endif()
 string(SUBSTRING "${source}" ${start} -1 tail)
 string(FIND "${tail}" "\n}\n" end)
 if(end LESS 0)
  message(FATAL_ERROR "Shared town camera service boundary changed: ${signature}")
 endif()
 math(EXPR length "${end}+2")
 string(SUBSTRING "${tail}" 0 ${length} body)
 string(SUBSTRING "${tail}" ${length} -1 rest)
 string(FIND "${rest}" "${signature}\n{" duplicate)
 if(NOT duplicate LESS 0)
  message(FATAL_ERROR "Shared town camera service has multiple definitions: ${signature}")
 endif()
 set(${output} "${body}" PARENT_SCOPE)
endfunction()

# Native mode 2 has identical update/LCS bodies in six Disc 1 overlays.
# It orbits the current target position rather than tracking a fixed point.
function(lagi_adapt_town_camera_mode2 input output)
 set(anchor "int setupCameraUpdateForCurrentMode()\n{")
 set(selector "switch (twnMainLogicTask->m2_cameraFollowMode)")
 set(mode3 "    case 3: // Fixed camera (camp)")
 foreach(boundary IN ITEMS anchor selector mode3)
  string(FIND "${input}" "${${boundary}}" found)
  if(found LESS 0)
   message(FATAL_ERROR "Native town mode2 boundary missing: ${boundary}")
  endif()
  string(REPLACE "${${boundary}}" "" rest "${input}")
  string(LENGTH "${input}" before)
  string(LENGTH "${rest}" after)
  string(LENGTH "${${boundary}}" expected)
  math(EXPR removed "${before}-${after}")
  if(NOT removed EQUAL expected)
   message(FATAL_ERROR "Native town mode2 boundary duplicated: ${boundary}")
  endif()
 endforeach()
 set(callbacks [=[static void cameraUpdate_mode2(sMainLogic* pThis)
{
    pThis->m2C = 0;
    const auto& input = graphicEngineStatus.m4514.m0_inputDevices[0].m0_current;
    const auto& buttons = graphicEngineStatus.m4514.mD8_buttonConfig[0];
    // SH-2 ADD/SUB wraps the accumulator; do not normalize or use float.
    u32 yaw = static_cast<u32>(pThis->m30.asS32());
    if (input.m6_buttonDown & buttons[15])
        yaw -= 0x2D82D8u;
    else if (input.m6_buttonDown & buttons[11])
        yaw += 0x2D82D8u;
    pThis->m30 = static_cast<s32>(yaw);
    pThis->m24_distance = 0x5666;
    pThis->m68_cameraRotation[1] = pThis->m30;
    pThis->m44_cameraTarget = pThis->m18_position;
    pThis->m38_interpolatedCameraPosition = pThis->m18_position;
    const u32 angle = (yaw >> 16) & 0xFFFu;
    pThis->m38_interpolatedCameraPosition[0] += MTH_Mul(0x4800, getSin(angle));
    pThis->m38_interpolatedCameraPosition[1] += 0x3000;
    pThis->m38_interpolatedCameraPosition[2] += MTH_Mul(0x4800, getCos(angle));
}

static void cameraUpdate_mode2_LCS(sMainLogic* pThis)
{
    moveTownLCSCursor(pThis);
    cameraUpdate_mode2(pThis);
}
]=])
 string(REPLACE "${anchor}" "${callbacks}\n${anchor}" text "${input}")
 # The pinned enum has no enumerator for native mode 2. Its underlying
 # s8 can represent 2; use an integral switch without changing layout.
 string(REPLACE "${selector}" "switch (static_cast<int>(twnMainLogicTask->m2_cameraFollowMode))" text "${text}")
 string(REPLACE "${mode3}" [=[    case 2: // Target orbit
        if (r5_inLcsMode)
            twnMainLogicTask->m10 = &cameraUpdate_mode2_LCS;
        else
            twnMainLogicTask->m10 = &cameraUpdate_mode2;
        break;
    case 3: // Fixed camera (camp)]=] text "${text}")
 set(${output} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_town_camera_services relative input zoah output)
 set(text "${input}")
 lagi_extract_town_camera_service("${zoah}" "s32 setupCameraModeFixed(s32 arg0, s32 arg1, s32 arg2)" fixed)
 lagi_extract_town_camera_service("${zoah}" "void zoahCamera_update(sCameraTask* pThis)" update)
 lagi_extract_town_camera_service("${zoah}" "static void zoahCamera_draw(sCameraTask* pThis)" draw)
 lagi_extract_town_camera_service("${zoah}" "s32 setupZoahCamera(s32 param_1)" setup)
 if(relative STREQUAL "town/townMainLogic.cpp")
  lagi_adapt_town_camera_mode2("${text}" text)
  if(text MATCHES "s32 setupCameraModeFixed\\(")
   message(FATAL_ERROR "Duplicate shared fixed camera definition")
  endif()
  string(APPEND text "\n\n${fixed}\n")
 elseif(relative STREQUAL "town/townCamera.cpp")
  if(text MATCHES "s32 setupZoahCamera\\(")
   message(FATAL_ERROR "Duplicate shared interpolated lighting definition")
  endif()
  string(APPEND text "\n\n#include \"3dEngine.h\"\n${update}\n\n${draw}\n\n${setup}\n")
 elseif(relative STREQUAL "town/zoah/twn_zoah.cpp")
  # When Zoah is admitted later, prevent duplicate symbols. Its callbacks
  # retain the original declarations and bind the same shared definitions.
  foreach(body IN ITEMS fixed update draw setup)
   string(FIND "${text}" "${${body}}" found)
   if(found LESS 0)
    message(FATAL_ERROR "Shared camera source removal failed: ${body}")
   endif()
   string(REPLACE "${${body}}" "" text "${text}")
  endforeach()
  string(REPLACE "#include \"town/townCamera.h\""
   "#include \"town/townCamera.h\"\n#include \"lagi/native_town_camera_services.h\"" text "${text}")
 endif()
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
