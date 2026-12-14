#pragma once
// Native script wrappers shared by the verified Camp and Caravan overlays.
s32 lagiTownScriptSetNpcAnimation(s32 npcIndex,s32 animIndex,s32 controlState);
s32 lagiTownScriptScheduleNpcAnimation(s32 npcIndex,s32 animIndex,s32 controlState);
s32 lagiTownScriptTurnNpcTowardsNpc(s32 npcIndex,s32 targetIndex,s32 mode);
s32 lagiTownScriptTurnNpcBack(s32 npcIndex,s32 mode);
