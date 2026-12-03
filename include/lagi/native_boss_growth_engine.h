#pragma once
struct LagiBossGrowthServices;
// Install only the verified engine/camera callbacks. Other mandatory
// callbacks remain unset until their authored implementations exist.
void lagiBindBossGrowthEngineServices(LagiBossGrowthServices& services);
// Install the verified dragon pulse producer; the draw consumer is patched in native builds.
void lagiBindBossGrowthPulseServices(LagiBossGrowthServices& services);
