# Typed Caravan VDP2 owner and native timer entry. Keep the existing
# shared rotation-plane and cutscene playback implementation unchanged.
function(lagi_caravan_plane_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" pos)
 if(pos LESS 0)
  message(FATAL_ERROR "Caravan plane anchor missing: ${old}")
 endif()
 string(LENGTH "${old}" size)
 math(EXPR tail "${pos}+${size}")
 string(SUBSTRING "${text}" ${tail} -1 rest)
 string(FIND "${rest}" "${old}" duplicate)
 if(NOT duplicate LESS 0)
  message(FATAL_ERROR "Caravan plane anchor ambiguous: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_caravan_plane input output)
 set(text "${input}")
 lagi_caravan_plane_replace(text [=[static p_workArea gCaraVdp2PlaneTask;]=] [=[static sCaraVdp2Plane* gCaraVdp2PlaneTask;]=])
 lagi_caravan_plane_replace(text [=[#include "shared/vdp2PlaneTask.h"]=] [=[#include "shared/vdp2PlaneTask.h"
#include "lagi/native_task_disposal.h"]=])
 lagi_caravan_plane_replace(text [=[static s32 enableBackgroundWithTimer(s32 duration) {
    vdp2Controls.m4_pendingVdp2Regs->m20_BGON |= 1;
    vdp2Controls.m_isDirty = 1;
    if (gCaraVdp2PlaneTask) {
        // m40_timer and m44 on sCaraVdp2Plane
        *(s32*)((u8*)gCaraVdp2PlaneTask + 0x40) = duration;
        *(s32*)((u8*)gCaraVdp2PlaneTask + 0x44) = 1;
    }
    vdp2Controls.m4_pendingVdp2Regs->m20_BGON |= 1;
    vdp2Controls.m_isDirty = 1;
    return 0;
}]=] [=[static s32 enableBackgroundWithTimer(s32 duration);]=])
 lagi_caravan_plane_replace(text [=[            &sCaraVdp2Plane::Draw,
            nullptr]=] [=[            &sCaraVdp2Plane::Draw,
            &sCaraVdp2Plane::Delete]=])
 lagi_caravan_plane_replace(text [=[    // 0606e01c
    static void Init(sCaraVdp2Plane* pThis)]=] [=[    static void Delete(sCaraVdp2Plane* pThis)
    {
        if (gCaraVdp2PlaneTask == pThis)
            gCaraVdp2PlaneTask = nullptr;
    }

    // 0606e01c
    static void Init(sCaraVdp2Plane* pThis)]=])
 lagi_caravan_plane_replace(text [=[        *(u16*)getVdp2Vram(0x2A400) = 0x700;]=] [=[        setVdp2VramU16(0x2A400, 0x700);]=])
 lagi_caravan_plane_replace(text [=[        *(u16*)getVdp2Vram(0x2A600) = 0;]=] [=[        setVdp2VramU16(0x2A600, 0);]=])
 lagi_caravan_plane_replace(text [=[// 0606dfd6
static void createCaravanVdp2Plane(p_workArea pParent)
{
    gCaraVdp2PlaneTask = createSubTask<sCaraVdp2Plane>(pParent);
}]=] [=[// 0606e8a8: original starts the timer relative to the remaining EPK
// half-position plus one, not a constant 1. Resolve the live typed owner.
static s32 enableBackgroundWithTimer(s32 duration)
{
    auto* plane = gCaraVdp2PlaneTask;
    auto* task = plane ? lagi::tasks::find_linked_work_area_task(plane) : nullptr;
    if (!task || task->isFinished())
        return 0;
    vdp2Controls.m4_pendingVdp2Regs->m20_BGON |= 1;
    vdp2Controls.m_isDirty = 1;
    plane->m44 = townGetCutsceneHalfPosition() + 1;
    plane->m40_timer = duration;
    return 0;
}

// 0606dfd6
static void createCaravanVdp2Plane(p_workArea pParent)
{
    auto* plane = createSubTask<sCaraVdp2Plane>(pParent);
    gCaraVdp2PlaneTask = plane;
    lagi::tasks::register_work_area_disposer(plane, [](void* area) {
        delete static_cast<sCaraVdp2Plane*>(area);
    });
}]=])
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
