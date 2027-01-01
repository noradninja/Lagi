# Instrument the generated overlay only. Keep Azel's native fallback behavior.
set(source_text "#include \"lagi/platform.h\"\n${source_text}")
if(relative_path STREQUAL "field/field_a7/a7_effectTask.cpp")
  set(trail_path "${CMAKE_CURRENT_LIST_DIR}/../src/integration/lagi_a7_trail.inc")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${trail_path}")
  file(READ "${trail_path}" trail)
  string(FIND "${source_text}" "// 06056e7c - draw" start)
  string(FIND "${source_text}" "// 06057296 - spawner" stop)
  if(start LESS 0 OR stop LESS_EQUAL start)
    message(FATAL_ERROR "A7 trail draw boundary changed")
  endif()
  math(EXPR length "${stop} - ${start}")
  string(SUBSTRING "${source_text}" ${start} ${length} old_draw)
  if(NOT old_draw MATCHES "Unimplemented[(][)]")
    message(FATAL_ERROR "Review new upstream A7 trail implementation")
  endif()
  string(REPLACE "${old_draw}" "${trail}\n" source_text "${source_text}")
  return()
endif()

if(relative_path STREQUAL "field/field_a7/o_fld_a7_common.cpp")
  include("${CMAKE_CURRENT_LIST_DIR}/LagiFieldCallbackBoundary.cmake")
  # Both FLD_A7 flag helpers reference MAIN 06042F14 (MSB first).
  # Keep the recount and the segment classifier on the same mask table.
  foreach(op IN ITEMS "& " "|= " "&= ~")
    lagi_field_callback_replace_exact("${source_text}"
      "${op}(1 << (adjustedIndex & 7))"
      "${op}bitMasks[adjustedIndex & 7]"
      "${relative_path}/flag-mask-${op}" source_text)
  endforeach()
  # 06056BC2..06056BD0 passes R5=2, R6=32 to 06076EA8.
  lagi_field_callback_replace_exact("${source_text}"
    "createParticlePoolTask(parent, 1, 0x40);"
    "createParticlePoolTask(parent, 2, 0x20);"
    "${relative_path}/subfield-zero-pool" source_text)
  return()
endif()

# Scene particles borrow the animation vector object from this reader. A
# vector of cache entries relocates those objects when it grows; use the
# same stable image/address cache service as native battle particles.
if(relative_path STREQUAL "field/field_a7/a7_beamChargeWobble.cpp")
  include("${CMAKE_CURRENT_LIST_DIR}/LagiFieldCallbackBoundary.cmake")
  set(cache_old [=[    static std::vector<std::pair<u32, std::vector<sVdp1Quad>>> cache;
    for (auto& entry : cache)
    {
        if (entry.first == ea.m_offset)
        {
            return &entry.second;
        }
    }
    cache.emplace_back(ea.m_offset, initVdp1Quad(ea));
    return &cache.back().second;]=])
  set(cache_new [=[    static lagi::StableOverlayResourceCache<sSaturnMemoryFile, std::vector<sVdp1Quad>> cache;
    return &cache.get(ea.m_file, static_cast<u32>(ea.m_offset),
                      [&] { return initVdp1Quad(ea); });]=])
  lagi_field_callback_replace_exact("${source_text}" "${cache_old}" "${cache_new}"
    "${relative_path}/immutable-quad-cache" source_text)
  string(PREPEND source_text "#include \"lagi/stable_overlay_resource_cache.h\"\n")
  return()
endif()

# Register only already-implemented native handlers through the real dispatcher
# function type; preserve their bodies and all unresolved registration guards.
if(relative_path STREQUAL "field/field_a7/a7_skyTransporter.cpp" OR
   relative_path STREQUAL "field/field_a7/a7_skyTransporterSegment.cpp")
  include("${CMAKE_CURRENT_LIST_DIR}/LagiFieldCallbackBoundary.cmake")
  string(PREPEND source_text "#include \"lagi/native_model_callback.h\"\n")
  if(relative_path STREQUAL "field/field_a7/a7_skyTransporter.cpp")
    lagi_field_callback_replace_exact("${source_text}"
      "*((u8*)pThis->m14_subtask + 0x2C) = 1;"
      "extern void lagiFinishA7Trail(p_workArea); lagiFinishA7Trail(pThis->m14_subtask);"
      "${relative_path}/trail-stop" source_text)
    string(PREPEND source_text "#include \"lagi/lagi_azel_upstream_prelude.h\"\n#include \"field/fieldParticlePool.h\"\n")
    set(pool_site "        switch (pThis->m50_state)")
    set(pool_trace [=[        static int lastState = -1, samples = 0;
        if (auto* pool = pFieldData->m280_particlePool) {
            if (samples < 12 && lastState != pThis->m50_state) {
                ++samples;
                lastState = pThis->m50_state;
                lagi::platform::logging::writef("[A7Pool] state=%d areaBase=%08X active=%d capacity=%d\n",
                    lastState, unsigned(pool->m0_memoryArea.m4_characterArea),
                    int(pool->m18_activeCount), int(pool->m14_maxParticles));
            }
        }
        switch (pThis->m50_state)]=])
    lagi_field_callback_replace_exact("${source_text}" "${pool_site}" "${pool_trace}"
      "${relative_path}/pool-samples" source_text)
    set(native_old [=[initFieldModelRenderContext(&pTask->m1C_renderCtx, pTask,
            (void*)&skyTransporter_RenderCallback,]=])
    set(native_new [=[initFieldModelRenderContext(&pTask->m1C_renderCtx, static_cast<p_workArea>(pTask),
            reinterpret_cast<void*>(lagi::field_callback::NativeModelThunk<s_workArea, sLCSTarget, s_workArea, sFieldModelRenderContext, &skyTransporter_RenderCallback>::callback()),]=])
  else()
    set(native_old [=[initFieldModelRenderContext(&pTask->m30_modelCtx, pTask, (void*)&skyTransporterSegment_contextCallback_0605c9b4,]=])
    set(native_new [=[initFieldModelRenderContext(&pTask->m30_modelCtx, static_cast<p_workArea>(pTask),
            reinterpret_cast<void*>(lagi::field_callback::NativeModelThunk<s_workArea, sLCSTarget, s_skyTransporterSegment, sFieldModelRenderContext, &skyTransporterSegment_contextCallback_0605c9b4>::callback()),]=])
  endif()
  if(LAGI_NATIVE_FIELD_CALLBACK_TRACE)
    # The original handler and dispatch signature remain exactly the same.
    # Select the diagnostic observer only for these already-bound owner sites.
    if(relative_path STREQUAL "field/field_a7/a7_skyTransporter.cpp")
      set(trace_site "skyTransporter")
    else()
      set(trace_site "skyTransporterSegment")
    endif()
    string(REPLACE ">::callback()" ", LagiNativeModelTrace>::callback()" native_new "${native_new}")
    string(PREPEND source_text "#include \"lagi/native_model_callback.h\"\n#include \"lagi/platform.h\"\nnamespace {\nstruct LagiNativeModelTraceSite { static constexpr const char* name = \"${trace_site}\"; };\nusing LagiNativeModelTrace = lagi::field_callback::BoundedNativeModelTrace<LagiNativeModelTraceSite, &lagi::platform::logging::writef>;\n}\n")
  endif()
  lagi_field_callback_replace_exact("${source_text}" "${native_old}" "${native_new}"
    "${relative_path}/native-registration" source_text)
  if(relative_path STREQUAL "field/field_a7/a7_skyTransporter.cpp")
    return()
  endif()
endif()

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

  # Preserve the existing requests and gate, but bound native ownership
  # bookkeeping: a release of an empty count must not turn into 255.
  string(PREPEND source_text "#include \"lagi/native_sound_owner_count.h\"\n")
  # Match the exact number of pinned call sites, including both completion branches.
  function(lagi_a7_sound_owner_trace anchor replacement expected)
    string(REPLACE "${anchor}" "" removed "${source_text}")
    string(LENGTH "${source_text}" before)
    string(LENGTH "${removed}" after)
    string(LENGTH "${anchor}" len)
    math(EXPR count "(${before}-${after})/${len}")
    if(NOT count EQUAL expected)
      message(FATAL_ERROR "Field sound owner audit anchor changed: ${anchor} (${count}/${expected})")
    endif()
    string(REPLACE "${anchor}" "${replacement}" source_text "${source_text}")
    set(source_text "${source_text}" PARENT_SCOPE)
  endfunction()
  set(owner_args "pThis, pFieldData, unsigned(pThis->m64_state), unsigned(pFieldData->m276)")
  set(value "unsigned(pFieldData->m278)")
  lagi_a7_sound_owner_trace("if (pFieldData->m278 == 0)"
    "lagiTraceFieldSoundOwner(\"gate\", ${owner_args}, ${value}, ${value}, 0x70);\n    if (pFieldData->m278 == 0)" 1)
  foreach(op IN ITEMS "++" "--")
    if(op STREQUAL "++")
      set(event "increment")
      set(expected 1)
      set(mutation "lagi::nativeSoundOwnerAcquire(pFieldData->m278);")
    else()
      set(event "decrement")
      set(expected 2)
      set(mutation "lagi::nativeSoundOwnerRelease(pFieldData->m278);")
    endif()
    set(anchor "pFieldData->m278${op};")
    lagi_a7_sound_owner_trace("${anchor}"
      "{ const unsigned lagiSoundBefore = ${value}; ${mutation} lagiTraceFieldSoundOwner(\"${event}\", ${owner_args}, lagiSoundBefore, ${value}, 0x70); }" ${expected})
  endforeach()
  lagi_a7_sound_owner_trace("if ((s8)pFieldData->m278 <= 0)"
    "if (pFieldData->m278 == 0)" 2)
  foreach(request IN ITEMS "playSystemSoundEffect(0x70);" "playBattleSoundEffect(0x70);" "playSystemSoundEffect(0x75);")
    if(request STREQUAL "playSystemSoundEffect(0x70);")
      set(event "start")
      set(sound "0x70")
    elseif(request STREQUAL "playBattleSoundEffect(0x70);")
      set(event "stop")
      set(sound "0x70")
    else()
      set(event "start")
      set(sound "0x75")
    endif()
    lagi_a7_sound_owner_trace("${request}"
      "{ lagiTraceFieldSoundOwner(\"${event}\", ${owner_args}, ${value}, ${value}, ${sound}); ${request} }" 2)
  endforeach()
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
