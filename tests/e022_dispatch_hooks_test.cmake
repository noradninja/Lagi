cmake_minimum_required(VERSION 3.20)
if(NOT DEFINED AZEL_ROOT OR NOT EXISTS "${AZEL_ROOT}/town/town.cpp" OR NOT EXISTS "${AZEL_ROOT}/kernel/moduleManager.cpp")
  message(FATAL_ERROR "Provide AZEL_ROOT pointing to AzelLib")
endif()
# Use the checked-in E021 hooks, adding only the pre-existing owner and Garil
# anchors to the original module source to model the generation order.
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/native_e021_playback.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/native_e021_dispatch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/native_e022_dispatch.cmake")
file(READ "${AZEL_ROOT}/town/town.cpp" town)
lagi_adapt_e021_town_dispatch("${town}" town21)
lagi_adapt_e022_town_dispatch("${town21}" town22)
foreach(needle "lagiStartE021TownOwner" "lagiStartE022TownOwner" "enterE022(gModuleManager,0x0d,r4,r5,overlayFileName)")
  string(FIND "${town22}" "${needle}" pos)
  if(pos LESS 0)
    message(FATAL_ERROR "missing ${needle}")
  endif()
endforeach()
file(READ "${AZEL_ROOT}/kernel/moduleManager.cpp" module)
string(REPLACE "void moduleManager_Draw(s_moduleManager* pWorkArea)\n{" "void moduleManager_Draw(s_moduleManager* pWorkArea)\n{\n    if (lagiHoldE021ModuleTransition(pWorkArea,gGameStatus.m8_nextGameStatus!=0)) return;" module "${module}")
string(REPLACE "        // 602739A" "        if (lagiHoldGarilStoryExit(pWorkArea)) return;\n        // 602739A" module "${module}")
lagi_adapt_e021_module_dispatch("${module}" module21)
lagi_adapt_e022_module_dispatch("${module21}" module22)
foreach(needle "lagiHoldE022ModuleTransition" "releaseE022(pWorkArea,0x0c,0x0d,true,true)" "queueE022Camp(pWorkArea,gGameStatus.m4_gameStatus,gGameStatus.m8_nextGameStatus,true)" "e022CampQueued(gModuleManager)" "setNextGameStatus(0x58)")
  string(FIND "${module22}" "${needle}" pos)
  if(pos LESS 0)
    message(FATAL_ERROR "missing ${needle}")
  endif()
endforeach()
set(bits [=[        mainGameState.setBit(40);
        mainGameState.clearBit(107);
        mainGameState.setBit(110);
        mainGameState.setBit(109);
        mainGameState.setBit(7);
        mainGameState.clearBit(8);
        setNextGameStatus(0x58);]=])
string(FIND "${module22}" "${bits}" pos)
if(pos LESS 0)
  message(FATAL_ERROR "Original E022 story operations missing or reordered")
endif()
message(STATUS "E022 authenticated town and Camp dispatch transformations: PASS")
