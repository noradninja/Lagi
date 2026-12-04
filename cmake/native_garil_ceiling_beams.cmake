# Replace only the incomplete A5_2 ceiling task family, not the arena
# lighting or VDP2 setup. Preserve upstream source on disk.
function(lagi_adapt_garil_ceiling_beams input_text replacement output_var)
  string(FIND "${input_text}" "struct sBTL_A5_2_DebrisParticle :" begin)
  string(FIND "${input_text}" "// 060622e4" end)
  if(begin LESS 0 OR end LESS begin)
    message(FATAL_ERROR "Garil ceiling task source boundary changed")
  endif()
  string(SUBSTRING "${input_text}" 0 ${begin} prefix)
  string(SUBSTRING "${input_text}" ${end} -1 suffix)
  set(old [=[    // debris particle spawner task
    {
        static const sVdp2PlaneTask::TypedTaskDefinition debrisDef = {
            (void(*)(sVdp2PlaneTask*))&BTL_A5_2_debrisTask_Init,
            (void(*)(sVdp2PlaneTask*))&BTL_A5_2_debrisTask_Update,
            nullptr,
            &BTL_A5_2_debrisTask_Delete,
        };
        createSubTask<sVdp2PlaneTask>(pThis, &debrisDef);
    }]=])
  string(FIND "${suffix}" "${old}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Garil ceiling task creation boundary changed")
  endif()
  string(REPLACE "${old}" "    lagiCreateGarilCeilingBeams(pThis);" suffix "${suffix}")
  set(${output_var} "${prefix}${replacement}\n\n${suffix}" PARENT_SCOPE)
endfunction()
