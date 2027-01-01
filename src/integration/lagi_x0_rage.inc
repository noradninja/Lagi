// Disc 1 BTL_X0 0605E8B0. The target stays in the task for its homing children.
auto& t = *pThis;
auto& overlay = *gBattleManager->m10_battleOverlay;
auto& engine = *overlay.m4_battleEngine;
auto& dragon = *overlay.m18_dragon;
auto& grid = *overlay.m8_gridTask;
const unsigned q = t.m5A_quadrant;
t.mC_targetPosition = engine.mC_battleCenter;
const auto radius = engine.m45C_perQuadrantDragonSpeed[q];
t.mC_targetPosition[q & 1 ? 0 : 2] += q < 2 ? radius : -radius;
t.mC_targetPosition[1] = engine.m364_perQuadrantDragonAltitude[q];

if (t.m48_cameraActive) {
    const s32 step = t.m50_rotVelocity;
    if (step > 0 ? t.m4C_targetRotation < t.m54_currentRotation
                 : t.m4C_targetRotation > t.m54_currentRotation)
        t.m4C_targetRotation += step;
    sVec3_FP rotation = {};
    rotation[1] = t.m4C_targetRotation;
    battleEngineSub1_UpdateSub2(&t.m18_cameraPosition, *static_cast<sVec3_FP*>(t.m8_hotpoint2),
        readSaturnVec3(g_BTL_X0->getSaturnPtr(0x060b7518)), rotation);
    const auto& focus = t.m48_cameraActive == 1 ? dragon.m8_position :
                        t.m48_cameraActive == 2 ? engine.mC_battleCenter : t.mC_targetPosition;
    for (int i = 0; i < 3; ++i) {
        auto& velocity = t.m30_pad1[i];
        velocity += MTH_Mul(focus[i] - t.m3C_dragonPos[i], fixedPoint(0x28f));
        velocity -= MTH_Mul(velocity, fixedPoint(0x3333));
        t.m3C_dragonPos[i] += engine.m1A0_battleAutoScrollDelta[i] + velocity;
    }
    battleEngine_resetCameraInterpolation();
}

auto fade = [](u16 from, u16 to, int frames) {
    g_fadeControls.m_4D = 6;
    if ((s8)g_fadeControls.m_4C < 7) {
        vdp2Controls.m20_registers[0].m112_CLOFSL = 0x4a;
        vdp2Controls.m20_registers[1].m112_CLOFSL = 0x4a;
    }
    fadePalette(&g_fadeControls.m0_fade0, from, to, frames);
    g_fadeControls.m_4D = 5;
};

const int frame = ++t.m5E_frameCounter;
switch (t.m5B_phase) {
case 0:
    if (frame > 15) {
        ++t.m5B_phase;
        fade(0xc210, 0x8000, 90);
        // Native zero-step interpolation. Avoid dividing by zero in the host helper.
        grid.m1C8_flags &= ~8;
        battleResultScreen_updateSub0(-31, -31, -31, &grid.m1E4_lightFalloff0);
        if (t.m48_cameraActive) t.m48_cameraActive = 2;
    }
    break;
case 1:
    if (frame % t.m5C_fireRate == 0) {
        const bool miss = t.m6C_cameraFlag != 0;
        const bool hit = !miss && !(t.m58_state0 & 1);
        const int damage = t.m59_variantIndex == 3 ? 13 : t.m59_variantIndex == 1 ? 10 : 7;
        void* points[] = {t.m0_hotpoint0, t.m4_hotpoint1, t.m8_hotpoint2};
        auto bolt = [&](int power, bool follow, bool missed) {
            const unsigned index = ((u32(randomNumber()) >> 16) * 3) >> 16;
            berserkerRage_createBolt(pThis, static_cast<sVec3_FP*>(points[index]),
                &t.mC_targetPosition, power, 0, follow, 0, missed, 1);
        };
        bolt(hit ? damage : 0, hit, miss);
        if (frame > 135 && !miss && !(dragon.m1C0_statusModifiers & 0x400))
            bolt(0, false, false);
        ++t.m58_state0;
        if (t.m58_state0 % 3 == 0 && t.m5C_fireRate > 1)
            t.m5C_fireRate -= t.m5C_fireRate > 5 ? 2 : 1;
    }
    if (t.m58_state0 >= 100 || frame > 225) ++t.m5B_phase;
    break;
case 2:
    if (frame > 225) {
        ++t.m5B_phase;
        t.m60_recovery = 0;
        t.m64_pModel0->m8 |= 1;
        t.m68_pModel2->m8 |= 1;
        fade(0xffff, 0xc210, 12);
        battleGrid_setupLightInterpolation2(10, grid.m1E4_lightFalloff0, grid.m1F0);
    }
    break;
case 3:
    if (t.m60_recovery++ > 24)
        t.getTask()->markFinished(); // Delete owns camera release and attack completion.
    break;
}
if (frame == 70) {
    if (t.m48_cameraActive) t.m48_cameraActive = 3;
    t.m64_pModel0->m8 &= ~1;
    t.m68_pModel2->m8 &= ~1;
}
if (frame == 170) fade(0x8000, 0xffff, 30);
