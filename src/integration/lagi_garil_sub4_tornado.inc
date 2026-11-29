// Original FLD_A5 0605FF00 / 0605FF5C / 06060114.
struct sA5LightEffectSubtask : public s_workAreaTemplate<sA5LightEffectSubtask>
{
    s_memoryAreaOutput memory;
    sVec3_FP position, drawPosition, velocity;
    s32 angle, scale, heightScale;
    unsigned frame, phase;
};
static void a5LightEffectSubtask_Init(sA5LightEffectSubtask* p)
{
    getMemoryArea(&p->memory, 4);
    p->position = {0x4E4000, 0x40000, -0xC00000};
    p->drawPosition = p->position;
    p->velocity = {-0x320, 0, 0x1000};
    p->angle = 0;
    p->scale = 0;
    p->heightScale = 0;
    p->frame = 0;
    p->phase = 0;
    playPCM(p, 106);
    lagi::platform::logging::writef("[GarilSub4Ruin] tornado start\n");
}
static void a5LightEffectSubtask_Update(sA5LightEffectSubtask* p)
{
    p->heightScale = p->scale < 0x2000 ? p->scale * 8 : 0x10000;
    for (unsigned axis=0; axis<3; ++axis)
        p->position[axis] += p->velocity[axis];
    const unsigned angleIndex = (u32(p->angle) >> 16) & 0xFFF;
    const auto radius = MTH_Mul(fixedPoint(0x19000), fixedPoint(p->scale));
    p->drawPosition[0] = p->position[0] + MTH_Mul(radius, getSin(angleIndex));
    p->drawPosition[1] = p->position[1] + fixedPoint(0x4C000) +
        MTH_Mul(fixedPoint(0x10000-p->heightScale), fixedPoint(0x8C000-0x4C000));
    p->drawPosition[2] = p->position[2] + MTH_Mul(radius, getCos(angleIndex));
    p->angle = s32(u32(p->angle) + 0x0071C71Cu);
    p->frame = (p->frame + 1) % 23;
    s32 windTarget[] = {p->drawPosition[0].asS32(), p->drawPosition[1].asS32(), p->drawPosition[2].asS32()};
    setFieldExitConfig_A5(1, windTarget);
    if (p->phase == 0) {
        if (p->scale < 0x10000) p->scale += 0x100;
        else ++p->phase;
    } else if (p->phase == 1) {
        p->velocity[0] += 3;
        p->velocity[2] -= 16;
        const s64 x = p->velocity[0].asS32(), z = p->velocity[2].asS32();
        if (((x*x+z*z)>>16) == 0) {
            mainGameState.bitField[0x96] |= 2;
            ++p->phase;
            lagi::platform::logging::writef("[GarilSub4Ruin] tornado reached ruin\n");
        }
    } else if (mainGameState.bitField[0xA3] & 0x40) {
        if (p->scale > 0x100) p->scale -= 0x100;
        else {
            p->scale = 0;
            enqueuePlaySoundEffect(106, 2, 0, 0);
            setFieldExitConfig_A5(0, nullptr);
            p->getTask()->markFinished();
            lagi::platform::logging::writef("[GarilSub4Ruin] tornado finished\n");
        }
    }
}
static void a5LightEffectSubtask_Draw(sA5LightEffectSubtask* p)
{
    if (!p->scale) return;
    pushCurrentMatrix();
    translateCurrentMatrix(&p->drawPosition);
    scaleCurrentMatrixRow0(p->scale);
    scaleCurrentMatrixRow1(p->heightScale);
    scaleCurrentMatrixRow2(p->scale);
    const auto key = readSaturnU16(gFLD_A5->getSaturnPtr(0x0609D458 + p->frame*2));
    addObjectToDrawList(p->memory.m0_mainMemoryBundle->get3DModel(key));
    popMatrix();
}
