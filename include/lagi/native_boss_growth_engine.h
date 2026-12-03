#pragma once
struct LagiBossGrowthServices;
// Install only the verified engine/camera callbacks. Other mandatory
// callbacks remain unset until their authored implementations exist.
void lagiBindBossGrowthEngineServices(LagiBossGrowthServices& services);
