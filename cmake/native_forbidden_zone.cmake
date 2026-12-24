# Instrument the generated overlay only. Keep Azel's native fallback behavior.
set(source_text "#include \"lagi/platform.h\"\n${source_text}")
if(relative_path STREQUAL "field/field_a7/a7_skyTransporterSegment.cpp")
  # 0605C898 uses 060265FA, integer distance / speed in frames.
  set(old "pThis->m2C_counter = FP_Div(0x2F68, len).m_value;")
  string(FIND "${source_text}" "${old}" counter)
  string(FIND "${source_text}" "// 060658c6 - copy" first)
  string(FIND "${source_text}" "    if (pFieldData->m278 == 0)" last)
  if(counter LESS 0 OR first LESS 0 OR last LESS_EQUAL first)
    message(FATAL_ERROR "Re-audit A7 transporter camera and motion")
  endif()
  string(SUBSTRING "${source_text}" 0 ${first} prefix)
  string(SUBSTRING "${source_text}" ${last} -1 suffix)
  set(source_text "${prefix}\n#include \"lagi_a7_transport.inc\"\n${suffix}")
  string(REPLACE "${old}" "pThis->m2C_counter = len.asS32() / 0x2F68;" source_text "${source_text}")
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
