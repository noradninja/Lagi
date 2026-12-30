#pragma once
// Native BTL_A3 projectile descriptor (+00..+2C), usable for disc-backed
// descriptors and the two original stack-built urchin attack patterns.
struct sLagiBattleProjectileDescriptor
{
    u8 slot{};
    u16 hierarchy{}, pose{}, animation{};
    sSaturnPtr quad{};
    s16 travel{}, lifetime{};
    fixedPoint horizontalAcceleration{}, verticalAcceleration{};
    s16 damage{};
    u8 damageType{};
    sSaturnPtr muzzle{}, trail{}, hit{};
    s16 trailMask{};
    u8 muzzleSlot{}, trailSlot{}, hitSlot{};
};
