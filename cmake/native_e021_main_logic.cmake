# E021 Init 0605556A matches shared main logic initialization except
# the authored collision descriptor. Keep all other towns on their old path.
function(lagi_adapt_e021_main_logic input_text output_var)
  set(source "${input_text}")
  set(anchor "    setCollisionBounds(&pThis->m74_townCamera, readSaturnVec3(gTWN_RUIN->getSaturnPtr(0x605EEE4)), readSaturnVec3(gTWN_RUIN->getSaturnPtr(0x605EEF0)));")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "E021 main logic collision boundary changed")
  endif()
  string(REPLACE "${anchor}" [=[    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG")
        setCollisionBounds(&pThis->m74_townCamera, readSaturnVec3(gCurrentTownOverlay->getSaturnPtr(0x06062DB4)), readSaturnVec3(gCurrentTownOverlay->getSaturnPtr(0x06062DC0)));
    else
        setCollisionBounds(&pThis->m74_townCamera, readSaturnVec3(gTWN_RUIN->getSaturnPtr(0x605EEE4)), readSaturnVec3(gTWN_RUIN->getSaturnPtr(0x605EEF0)));]=] source "${source}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
