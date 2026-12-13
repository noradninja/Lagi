# Bind publication to the native generator, never to a particular overlay.
function(lagi_adapt_native_falloff_generator input output)
 set(text "${input}")
 set(static_end [=[}

// 0601fe78
void generateMasterLightFalloffMapInterpolated]=])
 set(interpolated_end [=[}

void generateLightFalloffMap(u32 r4, u32 r5, u32 r6)]=])
 foreach(anchor IN ITEMS static_end interpolated_end)
  string(FIND "${text}" "${${anchor}}" start)
  string(FIND "${text}" "${${anchor}}" last REVERSE)
  if(start LESS 0 OR NOT start EQUAL last)
   message(FATAL_ERROR "Native falloff generator boundary changed: ${anchor}")
  endif()
 endforeach()
 string(REPLACE "${static_end}" [=[    lagi::azel_bridge::clear_native_interpolated_falloff();
}

// 0601fe78
void generateMasterLightFalloffMapInterpolated]=] text "${text}")
 string(REPLACE "${interpolated_end}" [=[    lagi::azel_bridge::publish_native_interpolated_falloff(lightFalloffMap);
}

void generateLightFalloffMap(u32 r4, u32 r5, u32 r6)]=] text "${text}")
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
