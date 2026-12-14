#pragma once
#include <cstdint>

// This header is included before Azel's prelude. Its s32 alias is std::int32_t.
// Native script wrappers shared by the verified Camp and Caravan overlays.
std::int32_t lagiTownScriptSetNpcAnimation(std::int32_t npcIndex,std::int32_t animIndex,std::int32_t controlState);
std::int32_t lagiTownScriptScheduleNpcAnimation(std::int32_t npcIndex,std::int32_t animIndex,std::int32_t controlState);
std::int32_t lagiTownScriptTurnNpcTowardsNpc(std::int32_t npcIndex,std::int32_t targetIndex,std::int32_t mode);
std::int32_t lagiTownScriptTurnNpcBack(std::int32_t npcIndex,std::int32_t mode);
