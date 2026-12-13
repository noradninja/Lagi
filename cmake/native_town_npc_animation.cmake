# Reuse the existing Edge animation state machine. Native CARA and RUIN
# code matches; the overlay supplies its own authored idle descriptor.
function(lagi_npc_animation_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Native NPC animation anchor changed: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()
function(lagi_adapt_town_npc_animation relative input output)
 set(text "${input}")
 if(relative STREQUAL "town/townEdge.cpp")
  lagi_npc_animation_replace(text "void updateEdgeSub3(sEdgeTask* pThis);" "#include \"lagi/native_town_npc_animation.h\"\nstatic sSaturnPtr lagiTownNpcIdleTable();\nstatic void lagiUpdateTownNpcWalkRun(sNPC* pThis);")
  string(FIND "${text}" "    //605A01E\n    switch (pThis->mE_controlState)" first)
  string(FIND "${text}" "    registerCollisionBody(&pThis->m84);\n}\n\nvoid updateEdgeSub3Sub0" last)
  if(first LESS 0 OR last LESS first)
   message(FATAL_ERROR "Shared NPC animation state machine boundary changed")
  endif()
  math(EXPR length "${last}-${first}")
  string(SUBSTRING "${text}" ${first} ${length} body)
  string(REPLACE "updateEdgeSub3(pThis);" "lagiUpdateTownNpcWalkRun(pThis);" shared "${body}")
  lagi_npc_animation_replace(text "${body}" "    lagiUpdateTownNpcAnimation(pThis);\n\n")
  lagi_npc_animation_replace(text "void updateEdgeSub3Sub0(sEdgeTask* pThis)" "void lagiUpdateTownNpcAnimation(sNPC* pThis)\n{\n    auto* r12=&pThis->mE8;\n${shared}}\n\nstatic void lagiUpdateTownNpcIdle(sNPC* pThis,sSaturnPtr idleTable)")
  lagi_npc_animation_replace(text "sSaturnPtr r13 = gTWN_RUIN->getSaturnPtr(0x60604B0);" "sSaturnPtr r13 = idleTable;")
  lagi_npc_animation_replace(text "void updateEdgeSub3(sEdgeTask* pThis)" "static void lagiUpdateTownNpcWalkRun(sNPC* pThis)")
  lagi_npc_animation_replace(text "updateEdgeSub3Sub0(pThis);" "lagiUpdateTownNpcIdle(pThis,lagiTownNpcIdleTable());")
  lagi_npc_animation_replace(text "void sEdgeTask::Update(sEdgeTask* pThis)\n{\n    sNPCE8* r12 = &pThis->mE8;\n" "void sEdgeTask::Update(sEdgeTask* pThis)\n{\n")
  # The original Edge path used Ruins' descriptor even in other overlays.
  # Each verified overlay has identical authored bytes at its own address.
  string(APPEND text [=[
static sSaturnPtr lagiTownNpcIdleTable()
{
    struct Entry {const char* name;u32 address;};
    static constexpr Entry entries[]={
        {"TWN_RUIN.PRG",0x060604B0},{"TWN_EXCA.PRG",0x06066324},
        {"TWN_CAMP.PRG",0x06080180},{"TWN_CARA.PRG",0x06087B1C},
        {"TWN_ZOAH.PRG",0x060BA9F8},{"TWN_SEEK.PRG",0x0608351C},
        {"TWN_E006.PRG",0x0605FBAC},{"TWN_E011.PRG",0x060621E8},
        {"TWN_E014.PRG",0x0605FCF8}};
    if(gCurrentTownOverlay)
        for(const auto& entry:entries)
            if(gCurrentTownOverlay->m_name==entry.name)
                return gCurrentTownOverlay->getSaturnPtr(entry.address);
    // Preserve the preexisting path for overlays not audited here.
    return gTWN_RUIN->getSaturnPtr(0x060604B0);
}
]=])
 elseif(relative STREQUAL "town/cara/twn_cara.cpp")
  string(FIND "${text}" "// Helper: get animation from table entry" first)
  string(FIND "${text}" "void scheduleNPCAnimationFromTable(sNPC* pThis, s8 animId, u8 mode);" last)
  if(first LESS 0 OR last LESS first)
   message(FATAL_ERROR "Caravan idle/walk helper boundary changed")
  endif()
  math(EXPR length "${last}-${first}")
  string(SUBSTRING "${text}" ${first} ${length} body)
  lagi_npc_animation_replace(text "${body}" "#include \"lagi/native_town_npc_animation.h\"\n\n")
  string(FIND "${text}" "        // Animation state machine\n" first)
  string(FIND "${text}" "        registerCollisionBody(&pThis->m84);" last)
  if(first LESS 0 OR last LESS first)
   message(FATAL_ERROR "Caravan animation state machine boundary changed")
  endif()
  math(EXPR length "${last}-${first}")
  string(SUBSTRING "${text}" ${first} ${length} body)
  lagi_npc_animation_replace(text "${body}" "        lagiUpdateTownNpcAnimation(pThis);\n\n")
 endif()
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
