# Register only fresh ordinary base-dragon bundles before the first cache read.
function(lagi_adapt_canonical_dragon_loader input_text output_var)
  set(source "${input_text}")
  set(anchor [=[void loadDragonFiles(s_workArea* pWorkArea, e_dragonLevel dragonLevel)
{
    loadFile(dragonFilenameTable[dragonLevel].m_base.MCB, &gDragonModel, 0x2400);
    loadFile(dragonFilenameTable[dragonLevel].m_base.CGB, getVdp1Pointer(0x25C12000), 0);

    // VDP1 VRAM content changed at fixed address - invalidate cached textures in this range
    invalidateVdp1TextureRange(0x12000, 0x3D00);

    createDragon3DModel(pWorkArea, dragonLevel);
}]=])
  set(replacement [=[// Implemented below in the native checked-factory adapter.
bool lagiLoadCanonicalDragonFiles(s_workArea*, e_dragonLevel);
bool loadDragonFiles(s_workArea* pWorkArea, e_dragonLevel dragonLevel)
{
    return lagiLoadCanonicalDragonFiles(pWorkArea, dragonLevel);
}]=])
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Canonical dragon ordinary loader boundary changed")
  endif()
  string(REPLACE "${anchor}" "${replacement}" source "${source}")
  set(anchor "    loadDragonFiles(pWorkArea, mainGameState.gameStats.m1_dragonLevel);")
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Canonical dragon load caller boundary changed")
  endif()
  string(REPLACE "${anchor}" "    if (!loadDragonFiles(pWorkArea, mainGameState.gameStats.m1_dragonLevel)) { PDS_Log(\"[CanonicalDragon] ordinary load failed\\n\"); return; }" source "${source}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_dragon_menu_borrow input_text output_var)
  set(source "#include \"lagi/native_dragon_publication.h\"\n#include \"lagi/native_task_disposal.h\"\n${input_text}")
  foreach(method IN ITEMS Init Update Draw Delete)
    set(anchor "void s_dragonMenuDragonWorkArea::dragonMenuDragon${method}(s_dragonMenuDragonWorkArea* pWorkArea)\n{")
    string(FIND "${source}" "${anchor}" found)
    if(found LESS 0)
      message(FATAL_ERROR "Dragon menu ${method} boundary changed")
    endif()
    if(method STREQUAL "Init")
      set(extra [=[
    if (!lagiBeginDragonMenuBorrow(pWorkArea)) {
        pWorkArea->clearDeleteMethod();
        pWorkArea->getTask()->markFinished();
        return;
    }
    lagi::tasks::register_work_area_disposer(pWorkArea, [](void* area) {
        auto* menu = static_cast<s_dragonMenuDragonWorkArea*>(area);
        lagiEndDragonMenuBorrow(menu);
        delete menu;
    });]=])
    elseif(method STREQUAL "Delete")
      set(extra "")
    else()
      set(extra [=[
    if (!lagiDragonMenuBorrowCurrent(pWorkArea)) {
        pWorkArea->getTask()->markFinished();
        return;
    }]=])
    endif()
    string(REPLACE "${anchor}" "${anchor}${extra}" source "${source}")
  endforeach()
  set(anchor [=[    setupDragonForTown(&gDragonState->m28_dragon3dModel);
    setupModelAnimation(&gDragonState->m28_dragon3dModel, pWorkArea->m28_animation);

    for (u32 i = pWorkArea->m2C; i != 0; i--)
    {
        stepAnimation(&gDragonState->m28_dragon3dModel);
    }
    updateAnimationMatrices(&gDragonState->m78_animData, &gDragonState->m28_dragon3dModel);]=])
  string(FIND "${source}" "${anchor}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Dragon menu animation restore boundary changed")
  endif()
  string(REPLACE "${anchor}" "    if (lagiDragonMenuBorrowCurrent(pWorkArea)) {\n${anchor}\n    }" source "${source}")
  set(${output_var} "${source}" PARENT_SCOPE)
endfunction()
