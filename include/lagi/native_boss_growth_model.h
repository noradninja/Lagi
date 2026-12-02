#pragma once
#include "lagi/garil_boss_growth_resources.h"
#include <cstdint>
struct s_dragonState;
struct LagiBossGrowthModelContext;
// Call at the first authored morph pulse, with source readiness latched.
// The live dragon's canonical animation bundle remains unchanged.
LagiBossGrowthModelContext* lagiBeginBossGrowthModel(s_dragonState* dragon,
    const lagi::BossGrowthResources& resources);
bool lagiStepBossGrowthModel(LagiBossGrowthModelContext* context,std::int32_t weight);
// Before retiring either the current dragon or its overlay, detach the
// temporary output and release all privately owned decoded assets.
void lagiEndBossGrowthModel(LagiBossGrowthModelContext*& context);
