#pragma once
#include "lagi/garil_boss_growth_resources.h"
struct s_workArea;
struct s_dragonState;
// Prepare a complete, non-published native dragon task under the supplied
// original parent. Its concrete work area owns the canonical bundle until
// scheduler disposal. The caller still owns texture/stat/global publication.
s_dragonState* lagiCreateCheckedCanonicalDragon(s_workArea* parent,unsigned level,
    const lagi::BossGrowthResourcePair& resources);
