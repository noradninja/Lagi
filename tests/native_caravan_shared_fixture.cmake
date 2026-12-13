if(NOT DEFINED AZEL_CARAVAN_SOURCE OR NOT DEFINED ADAPTER)
 message(FATAL_ERROR "Specify AZEL_CARAVAN_SOURCE and ADAPTER")
endif()
include("${ADAPTER}")
file(READ "${AZEL_CARAVAN_SOURCE}" original)
lagi_adapt_caravan_shared("${original}" generated)
foreach(binding IN ITEMS
 "0x06070a14] = {&setupCameraUpdateForCurrentMode"
 "0x06070cc6] = {&setupAutoWalk"
 "0x06075b96] = {&toggleDayNight")
 string(FIND "${generated}" "${binding}" pos)
 if(pos LESS 0)
  message(FATAL_ERROR "Missing Caravan shared callback: ${binding}")
 endif()
endforeach()
message(STATUS "PASS Caravan shared callback generation")
