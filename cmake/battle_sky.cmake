# Apply only to the vertical offset of a horizon-relative battle plane.
# Preserve the original horizon for waves, coefficients and all field uses.
function(lagi_battle_sky variable)
 set(text "${${variable}}")
 if(text MATCHES "computeRotationScrollOffset[(][)]" AND text MATCHES "setRotationScrollOffset[(]")
  set(old "${text}")
  string(REGEX REPLACE "[(](0x[0-9A-Fa-f]+) - pThis->m34[)] [*] 0x10000" "lagi::battleSkyScroll(\\1, pThis->m34)" text "${text}")
  if(text STREQUAL old)
   message(FATAL_ERROR "Review battle sky scroll in ${relative_path}")
  endif()
  string(PREPEND text "#include <lagi/battle_sky.h>\n")
  set(${variable} "${text}" PARENT_SCOPE)
 endif()
endfunction()
