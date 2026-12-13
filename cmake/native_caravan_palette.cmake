# CARA060710C6 / 06070F28 is a CRAM palette track, not a wait-only task.
function(lagi_adapt_caravan_palette input output)
 set(text "${input}")
 set(old [=[static s32 createCutsceneWaitTask(s32 param_1) {
    if (townIsCutsceneDone() == 0) {
        Unimplemented(); // creates a timer sub-task on townVar0
    }
    return 0;
}]=])
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Caravan palette track callback boundary changed")
 endif()
 string(REPLACE "${old}" [=[#include "lagi/native_town_palette_track.h"
static s32 createCutsceneWaitTask(s32 param_1) {
    return lagiStartTownPaletteTrack(param_1,true);
}]=] text "${text}")
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
