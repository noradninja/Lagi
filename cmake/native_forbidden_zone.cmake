# Instrument the generated overlay only. Keep Azel's native fallback behavior.
set(source_text "#include \"lagi/platform.h\"\n${source_text}")
if(relative_path STREQUAL "field/field_a7/a7_skyTransporterSegment.cpp")
  # The only consumer is still a stub. Avoid walking raw overlay memory
  # looking for a sentinel and writing into the field's fixed-size pad.
  string(FIND "${source_text}" "Unimplemented(); // complex cutscene task creation" stub)
  set(copy [=[loadCameraWaypointsWithYOffset(pWaypointSrc, pDst, yOffset);]=])
  string(FIND "${source_text}" "${copy}" pos)
  if(stub LESS 0 OR pos LESS 0)
    message(FATAL_ERROR "Re-audit A7 transporter camera and waypoint storage")
  endif()
  string(REPLACE "${copy}"
    [=[lagi::platform::logging::writef("[ForbiddenZone] unsupported transporter camera counter=%d\n", int(counter));]=]
    source_text "${source_text}")
  return()
endif()

set(a7_call [=[subfieldTable1[getFieldTaskPtr()->m2E_currentSubFieldIndex](workArea);]=])
set(a7_checked [=[const unsigned sub = unsigned(pFieldTask->m2E_currentSubFieldIndex);
        if (pFieldTask->m2C_currentFieldIndex != 4 || sub >= sizeof(subfieldTable1)/sizeof(*subfieldTable1)) {
            lagi::platform::logging::writef("[ForbiddenZone] unsupported dispatch sub=%u\n", sub);
            return nullptr;
        }
        subfieldTable1[sub](workArea);
        lagi::platform::logging::writef("[ForbiddenZone] ready field=4 sub=%u\n", sub);]=])
string(REPLACE "${a7_call}" "${a7_checked}" source_text "${source_text}")
foreach(kind IN ITEMS executeNative dispatchCellObjectCreation)
  set(address "ptr.m_offset")
  if(kind STREQUAL "dispatchCellObjectCreation")
    set(address "r5.m0_function.m_offset")
  endif()
  set(marker "PDS_unimplemented(\"FLD_A7_data::${kind}\");")
  string(FIND "${source_text}" "${marker}" pos)
  if(pos LESS 0)
    message(FATAL_ERROR "A7 fallback changed for ${kind}")
  endif()
  string(REPLACE "${marker}"
    "lagi::platform::logging::writef(\"[ForbiddenZone] unsupported ${kind} address=%08X\\n\", unsigned(${address}));\n        ${marker}"
    source_text "${source_text}")
endforeach()
string(FIND "${source_text}" "${a7_checked}" pos)
if(pos LESS 0)
  message(FATAL_ERROR "A7 subfield dispatch changed")
endif()
