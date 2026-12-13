# Move the existing Camp particle implementation into the shared town owner.
# CARA and CAMP native 0x28 task bodies are identical apart from relocation.
function(lagi_extract_town_particle source start end output)
 string(FIND "${source}" "${start}" first)
 string(FIND "${source}" "${end}" last)
 if(first LESS 0 OR last LESS first)
  message(FATAL_ERROR "Native town particle boundary changed: ${start}")
 endif()
 math(EXPR length "${last}-${first}")
 string(SUBSTRING "${source}" ${first} ${length} body)
 set(${output} "${body}" PARENT_SCOPE)
endfunction()

function(lagi_town_particle_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Native town particle anchor changed: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_town_particle relative input camp output)
 set(text "${input}")
 lagi_extract_town_particle("${camp}" "struct sCampParticle :" "// 0606d702" particle)
 if(relative STREQUAL "town/town.cpp")
  string(REPLACE "sCampParticle" "sNativeTownParticle" particle "${particle}")
  lagi_town_particle_replace(particle "static sTownObject* createCampParticle(" "sTownObject* createNativeTownParticle(")
  lagi_town_particle_replace(particle [=[            if (pThis->m8_cellNode && pThis->m8_cellNode->m8 == pThis) {
                pThis->m8_cellNode->m8 = nullptr;
            }
            decreaseNPCRefCount(readSaturnS32(pThis->mC));
            pThis->getTask()->markFinished();]=] [=[            removeNPC(pThis, pThis, pThis->mC);]=])
  lagi_town_particle_replace(particle [=[    return createSubTaskWithArgWithCopy<sNativeTownParticle, sSaturnPtr>(parent, arg);]=] [=[    auto* task = createSubTaskWithArgWithCopy<sNativeTownParticle, sSaturnPtr>(parent, arg);
    lagi::tasks::register_work_area_disposer(task, [](void* area) { delete static_cast<sNativeTownParticle*>(area); });
    return task;]=])
  string(APPEND text "\n#include \"kernel/vdp1AnimatedQuad.h\"\n#include \"lagi/native_task_disposal.h\"\n#include \"lagi/native_town_particle.h\"\n${particle}")
 elseif(relative STREQUAL "town/camp/twn_camp.cpp")
  lagi_town_particle_replace(text "${particle}" "")
  lagi_town_particle_replace(text "static sTownObject* createCampParticle(s_workAreaCopy* parent, sSaturnPtr arg);" "#include \"lagi/native_town_particle.h\"")
  lagi_town_particle_replace(text "return createCampParticle(parent, arg);" "return createNativeTownParticle(parent, arg);")
 elseif(relative STREQUAL "town/cara/twn_cara.cpp")
  lagi_extract_town_particle("${text}" "// CARA entity type - small static object" "// CARA entity type - medium entity" small)
  lagi_town_particle_replace(text "${small}" "")
  lagi_town_particle_replace(text [=[static sTownObject* createCaraEntitySmall(s_workAreaCopy* parent, sSaturnPtr arg)
{
    return createSubTaskWithArgWithCopy<sCaraEntitySmall, sSaturnPtr>(parent, arg);
}]=] "#include \"lagi/native_town_particle.h\"")
  lagi_town_particle_replace(text "return createCaraEntitySmall(parent, arg);" "return createNativeTownParticle(parent, arg);")
 endif()
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
