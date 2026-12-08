# E022 Init 06054C82 calls the same collision setup and projection services,
# with its own collision bounds at 0605E618/0605E624. This only prepares Init;
# it does not assert equivalence of E022's local Update and Draw callbacks.
function(lagi_adapt_e022_main_logic_init input_text output_var)
  set(source "${input_text}")
  set(anchor [=[    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG")
        setCollisionBounds(&pThis->m74_townCamera, readSaturnVec3(gCurrentTownOverlay->getSaturnPtr(0x06062DB4)), readSaturnVec3(gCurrentTownOverlay->getSaturnPtr(0x06062DC0)));]=])
  string(FIND "${source}" "${anchor}" pos)
  if(pos LESS 0)
    message(FATAL_ERROR "E022 main logic collision boundary changed")
  endif()
  string(LENGTH "${anchor}" length)
  math(EXPR next "${pos}+${length}")
  string(SUBSTRING "${source}" ${next} -1 rest)
  string(FIND "${rest}" "${anchor}" duplicate)
  if(NOT duplicate LESS 0)
    message(FATAL_ERROR "E022 main logic collision boundary duplicated")
  endif()
  string(REPLACE "${anchor}" [=[    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E022.PRG")
        setCollisionBounds(&pThis->m74_townCamera, readSaturnVec3(gCurrentTownOverlay->getSaturnPtr(0x0605E618)), readSaturnVec3(gCurrentTownOverlay->getSaturnPtr(0x0605E624)));
    else if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG")
        setCollisionBounds(&pThis->m74_townCamera, readSaturnVec3(gCurrentTownOverlay->getSaturnPtr(0x06062DB4)), readSaturnVec3(gCurrentTownOverlay->getSaturnPtr(0x06062DC0)));]=] source "${source}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
