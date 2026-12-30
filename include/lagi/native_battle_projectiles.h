#pragma once
#include <cstdint>
struct s_workArea;
struct s_workAreaCopy;
struct sVec3_FP;
struct sSaturnPtr;

// Authored homing projectiles share rendering, resources and dragon damage.
// Quad and damage parameters belong to the requesting original overlay.
s_workArea* lagiCreateNativeHomingBattleProjectile(s_workAreaCopy* parent,
    const sVec3_FP& source,const sVec3_FP& velocity,sSaturnPtr quad,
    std::uint8_t slot,std::int16_t damage,std::uint8_t damageType);

// BTL_A5 060AB65C sprite branch. The original overlay supplies the
// ballistic descriptor; the native service owns the dragon-child projectile.
// Restricted to same-slot sprite/trail/impact resources for safe retirement.
bool lagiCreateNativeBallisticQuadProjectile(const sVec3_FP& source,
    const sVec3_FP& target,sSaturnPtr descriptor);

struct sLagiBattleProjectileDescriptor;
bool lagiLaunchBallisticQuad(const sVec3_FP& source,const sVec3_FP& target,
    const sLagiBattleProjectileDescriptor& descriptor);

// Parent owns the live world-space hotpoint and state for this child task.
// Charge quads have private mutable frame dimensions, never shared-cache writes.
s_workArea* lagiCreateNativeBattleChargeQuad(s_workAreaCopy* parent,
    const sVec3_FP* position,const std::uint8_t* state,std::uint8_t activeState,
    sSaturnPtr quad,std::uint8_t slot);

// Shared native sphere contact: transform both world positions into battle
// view space and return the original midpoint transformed back to world space.
// Callers retain their authored radii and damage-position/attack-kind policy.
bool lagiBattleContactPoint(const sVec3_FP& source,std::int32_t sourceRadius,
    const sVec3_FP& target,std::int32_t targetRadius,sVec3_FP& worldContact);

// Original 060672A8 consumes already transformed view-space spheres.
bool lagiBattleViewContactPoint(const sVec3_FP& sourceView,std::int32_t sourceRadius,
    const sVec3_FP& targetView,std::int32_t targetRadius,sVec3_FP& worldContact);

#include <vector>
struct sVdp1Quad;
// Owned content-keyed descriptors remain valid after the requesting actor ends.
const std::vector<sVdp1Quad>* lagiNativeBattleParticleQuad(sSaturnPtr descriptor);
