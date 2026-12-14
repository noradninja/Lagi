# E.5B.0: bind only verified shared native town services. The overlay remains
# outside the live source/dispatch list until its admission gate is complete.
function(lagi_adapt_caravan_shared input output)
 set(text "${input}")
 set(anchor [=[        overlayScriptFunctions.m_zeroArg[0x06070a0a] = {&disableCameraUpdate, "disableCameraUpdate"};]=])
 string(FIND "${text}" "${anchor}" pos)
 if(pos LESS 0)
  message(FATAL_ERROR "Caravan shared camera binding anchor changed")
 endif()
 string(LENGTH "${anchor}" size)
 math(EXPR tail "${pos}+${size}")
 string(SUBSTRING "${text}" ${tail} -1 rest)
 string(FIND "${rest}" "${anchor}" duplicate)
 if(NOT duplicate LESS 0 OR text MATCHES "0x06070a14|0x06075b96|0x06070cc6")
  message(FATAL_ERROR "Caravan shared callback binding is ambiguous")
 endif()
 string(REPLACE "${anchor}" [=[        overlayScriptFunctions.m_zeroArg[0x06070a0a] = {&disableCameraUpdate, "disableCameraUpdate"};
        // CARA06070A14 -> 0606EF84, same dispatcher as CAMP0606C95C.
        overlayScriptFunctions.m_zeroArg[0x06070a14] = {&setupCameraUpdateForCurrentMode, "setupCameraUpdateForCurrentMode"};
        // CARA06070CC6 is identical to RUIN/EXCA/CAMP automatic walk.
        overlayScriptFunctions.m_zeroArg[0x06070cc6] = {&setupAutoWalk, "setupAutoWalk"};
        // Same native day/night body as RUIN, EXCA and CAMP.
        overlayScriptFunctions.m_zeroArg[0x06075b96] = {&toggleDayNight, "toggleDayNight"};]=] text "${text}")
 set(anchor [=[        overlayScriptFunctions.m_oneArg[0x06071484] = {&createEPKPlayer, "createEPKPlayer"};]=])
 string(FIND "${text}" "${anchor}" first)
 string(FIND "${text}" "${anchor}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last OR text MATCHES "0x060715[fF][aA]")
  message(FATAL_ERROR "Caravan dialogue voice binding boundary changed")
 endif()
 string(REPLACE "${anchor}" [=[        overlayScriptFunctions.m_oneArg[0x06071484] = {&createEPKPlayer, "createEPKPlayer"};
        // CARA060715FA matches CAMP0606D542 and ZOAH0609991E.
        overlayScriptFunctions.m_oneArg[0x060715fa] = {&townCreateCutscene, "townCreateCutscene"};]=] text "${text}")
 set(anchor [=[        overlayScriptFunctions.m_zeroArg[0x06071544] = {&townDeleteCutscene, "townDeleteCutscene"};]=])
 string(FIND "${text}" "${anchor}" first)
 string(FIND "${text}" "${anchor}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last OR text MATCHES "0x06071638")
  message(FATAL_ERROR "Caravan dialogue close binding boundary changed")
 endif()
 string(REPLACE "${anchor}" [=[        overlayScriptFunctions.m_zeroArg[0x06071544] = {&townDeleteCutscene, "townDeleteCutscene"};
        // CARA06071638 is a native tail branch to 06071544.
        overlayScriptFunctions.m_zeroArg[0x06071638] = {&townDeleteCutscene, "townDeleteCutscene"};]=] text "${text}")
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
