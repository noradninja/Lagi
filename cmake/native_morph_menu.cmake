# Preserve pinned Azel and fail at configure time if the task boundary moves.
function(lagi_morph_menu_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" pos)
 if(pos LESS 0)
  message(FATAL_ERROR "Native morph menu anchor missing: ${old}")
 endif()
 string(LENGTH "${old}" size)
 math(EXPR tail "${pos}+${size}")
 string(SUBSTRING "${text}" ${tail} -1 remaining)
 string(FIND "${remaining}" "${old}" duplicate)
 if(NOT duplicate LESS 0)
  message(FATAL_ERROR "Native morph menu anchor is ambiguous: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_native_morph_menu input output)
 set(text "${input}")
 lagi_morph_menu_replace(text [=[#include "mainMenuDebugTasks.h"]=] [=[#include "mainMenuDebugTasks.h"
#include "lagi/native_morph_audio.h"
#include "lagi/native_task_disposal.h"]=])
 lagi_morph_menu_replace(text [=[    u32 status; //0
};]=] [=[    u32 status; //0
    std::uint32_t lagiMorphSoundOwner=0;
};]=])
 set(callbacks [=[void s_dragonMenuSubTask1WorkArea::dragonMenuSubTask1Init(s_dragonMenuSubTask1WorkArea*)
{
    PDS_unimplemented("dragonMenuSubTask1Init");
}

void dragonMenuSubTaskAdjustSoundFromCursor()
{
    PDS_unimplemented("dragonMenuSubTaskAdjustSoundFromCursor");
}

void dragonMenuSubTask1DrawSub1()
{
    PDS_unimplemented("dragonMenuSubTask1DrawSub1");
}

void s_dragonMenuSubTask1WorkArea::dragonMenuSubTask1Draw(s_dragonMenuSubTask1WorkArea* pWorkArea)
{
    switch (pWorkArea->status)
    {
    case 20:
        dragonMenuSubTask1DrawSub1();
        pWorkArea->status++;
        break;
    case 30:
        dragonMenuSubTaskAdjustSoundFromCursor();
        break;
    default:
        pWorkArea->status++;
        break;
    }
}

void s_dragonMenuSubTask1WorkArea::dragonMenuSubTask1Delete(s_dragonMenuSubTask1WorkArea*)
{
    PDS_unimplemented("dragonMenuSubTask1Delete");
}]=])
 lagi_morph_menu_replace(text "${callbacks}" [=[#include "lagi_morph_menu_task.inc"]=])
 lagi_morph_menu_replace(text [=[    createSubTask<s_dragonMenuSubTask1WorkArea>(pThis);]=] [=[    auto* soundTask=createSubTask<s_dragonMenuSubTask1WorkArea>(pThis);
    lagi::tasks::register_work_area_disposer(soundTask,[](void* area){delete static_cast<s_dragonMenuSubTask1WorkArea*>(area);});]=])
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
