# Native Caravan draw modes, using the existing shared Edge draw body.
function(lagi_npc_draw_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Native NPC draw anchor changed: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_town_npc_draw relative input output)
 set(text "${input}")
 if(relative STREQUAL "town/townEdge.cpp")
  # Run AFTER the existing view-relative scope patch.
  lagi_npc_draw_replace(text "void sEdgeTask::Draw(sEdgeTask* pThis)" "void lagiDrawTownNpcNormal(sNPC* pThis)")
  string(APPEND text "\n#include \"lagi_town_npc_draw.inc\"\n")
 elseif(relative STREQUAL "town/cara/twn_cara.cpp")
  lagi_npc_draw_replace(text [=[static s32 setNpcDrawMode(s32 npcIndex, s32 mode) {
    Unimplemented(); // Sets overlay-specific draw method on NPC based on mode (0-3)
    return 0;
}]=] [=[static s32 setNpcDrawMode(s32 npcIndex, s32 mode);]=])
  string(FIND "${text}" "    // 06073e08\n    static void Draw(sCaraNPC* pThis)" first)
  string(FIND "${text}" "    // 06073fbc\n    static void Delete" last)
  if(first LESS 0 OR last LESS first)
   message(FATAL_ERROR "Caravan normal draw boundary changed")
  endif()
  math(EXPR length "${last}-${first}")
  string(SUBSTRING "${text}" ${first} ${length} body)
  lagi_npc_draw_replace(text "${body}" [=[    // 06073e08
    static void Draw(sCaraNPC* pThis)
    {
        lagiDrawTownNpcNormal(pThis);
    }

]=])
  lagi_npc_draw_replace(text "struct TWN_CARA_data* gTWN_CARA = NULL;" [=[static s32 setNpcDrawMode(s32 npcIndex,s32 mode)
{
    if(npcIndex < -1 || npcIndex >= static_cast<s32>(npcData0.m70_npcPointerArray.size()))return 0;
    auto* area=getNpcDataByIndexAsTask(npcIndex);
    auto* task=area?lagi::tasks::find_linked_work_area_task(area):nullptr;
    if(!task || task->isFinished())return 0;
    if(auto* edge=dynamic_cast<sEdgeTask*>(area))lagiSetTownNpcDrawMode(edge,mode);
    else if(auto* npc=dynamic_cast<sCaraNPC*>(area))lagiSetTownNpcDrawMode(npc,mode);
    return 0;
}

struct TWN_CARA_data* gTWN_CARA = NULL;]=])
  string(PREPEND text "#include \"lagi/native_town_npc_draw.h\"\n#include \"lagi/native_task_disposal.h\"\n")
 endif()
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
