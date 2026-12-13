# Typed lifetime and slot cleanup for shared Edge and Caravan entities.
function(lagi_npc_lifetime_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Native NPC lifetime anchor changed: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()
function(lagi_adapt_town_npc_lifetime relative input output)
 set(text "${input}")
 string(PREPEND text "#include \"lagi/native_town_npc_slots.h\"\n#include \"lagi/native_task_disposal.h\"\n")
 if(relative STREQUAL "town/townEdge.cpp")
  # Native task heaps start cleared; typed hosts need explicit values.
  lagi_npc_lifetime_replace(text "    pThis->m1C = readSaturnS32(arg + 0x28);" [=[    pThis->m20_lookAtAngle={};
    pThis->m28_animationLeftOver=0;
    pThis->m2C_currentAnimation=0;
    pThis->mE8={};
    pThis->m84={};
    pThis->m148_savedAngle=0;
    pThis->m14C_inputFlags=0;
    pThis->m14E=0;
    pThis->m150_inputX=pThis->m154_inputY=0;
    for(auto& value:pThis->m158_animQueue)value=0;
    pThis->m1C = readSaturnS32(arg + 0x28);]=])
  lagi_npc_lifetime_replace(text "        pThis->m14E = 1;" "        pThis->m14E = 0x100; // Native byte +14E in a big-endian word.")
  lagi_npc_lifetime_replace(text [=[    s8 npcIndex = readSaturnS8(pThis->m10_InitPtr + 0x20);
    if (npcData0.m70_npcPointerArray[npcIndex].workArea == pThis)
    {
        npcData0.m70_npcPointerArray[npcIndex].workArea = nullptr;
    }]=] [=[    lagi::town::clear_owned_slot(npcData0.m70_npcPointerArray,readSaturnU8(pThis->m10_InitPtr+0x20),pThis);]=])
  lagi_npc_lifetime_replace(text [=[    return createSubTaskWithArgWithCopy<sEdgeTask>(allocateNPC(currentResTask, readSaturnS32(r4)), r4);]=] [=[    auto* task=createSubTaskWithArgWithCopy<sEdgeTask>(allocateNPC(currentResTask,readSaturnS32(r4)),r4);
    lagi::tasks::register_work_area_disposer(task,[](void* area){delete static_cast<sEdgeTask*>(area);});
    return task;]=])
 elseif(relative STREQUAL "town/cara/twn_cara.cpp")
  lagi_npc_lifetime_replace(text [=[        s16 npcIndex = readSaturnS16(arg + 0x28);
        if (npcIndex > -1) {
            npcData0.m70_npcPointerArray[npcIndex].workArea = pThis;
        }]=] [=[        pThis->m10_collisionBody={};
        lagi::town::bind_object_slot(npcData0.m70_npcPointerArray,readSaturnS16(arg+0x28),pThis);]=])
  lagi_npc_lifetime_replace(text [=[        s16 npcIndex = readSaturnS16(pThis->mC + 0x28);
        if (npcIndex > -1 && npcData0.m70_npcPointerArray[npcIndex].workArea == pThis)
            npcData0.m70_npcPointerArray[npcIndex].workArea = nullptr;]=] [=[        lagi::town::clear_owned_slot(npcData0.m70_npcPointerArray,readSaturnS16(pThis->mC+0x28),pThis);]=])
  lagi_npc_lifetime_replace(text [=[        s8 npcIndex = readSaturnS8(pThis->m10_InitPtr + 0x20);
        if (npcData0.m70_npcPointerArray[npcIndex].workArea == pThis) {
            npcData0.m70_npcPointerArray[npcIndex].workArea = nullptr;
        }]=] [=[        lagi::town::clear_owned_slot(npcData0.m70_npcPointerArray,readSaturnU8(pThis->m10_InitPtr+0x20),pThis);]=])
  foreach(type IN ITEMS sCaraEntityMedium sCaraNPC)
   lagi_npc_lifetime_replace(text "    return createSubTaskWithArgWithCopy<${type}, sSaturnPtr>(parent, arg);" "    auto* task=createSubTaskWithArgWithCopy<${type},sSaturnPtr>(parent,arg);\n    lagi::tasks::register_work_area_disposer(task,[](void* area){delete static_cast<${type}*>(area);});\n    return task;")
  endforeach()
  lagi_npc_lifetime_replace(text "    static void Draw(sCaraEntityMedium* pThis)\n    {\n        pushCurrentMatrix();" "    static void Draw(sCaraEntityMedium* pThis)\n    {\n        lagi::azel_bridge::begin_view_relative_submission_scope();\n        pushCurrentMatrix();")
  lagi_npc_lifetime_replace(text "        addObjectToDrawList(pThis->m0_fileBundle->get3DModel(readSaturnU16(pThis->mC + 0x20)));\n        popMatrix();" "        addObjectToDrawList(pThis->m0_fileBundle->get3DModel(readSaturnU16(pThis->mC + 0x20)));\n        popMatrix();\n        lagi::azel_bridge::end_view_relative_submission_scope();")
  string(PREPEND text "#include \"lagi/lagi_render_bridge.h\"\n")
 endif()
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
