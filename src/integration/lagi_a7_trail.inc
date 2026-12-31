#include "lagi/garil_boss_growth_line.h"

// The ARM work area has a native base class. Saturn +2C is a field offset.
void lagiFinishA7Trail(p_workArea area)
{
    static_cast<sA7EffectTask*>(area)->m2C_flags = 1;
}

// FLD_A7 06056FF8 transforms only the live prefix. 06056E7C shares
// MAIN's line clipping/projection helpers with the growth effect.
static void a7EffectTask_Draw_06056ff8(sA7EffectTask* task)
{
    const auto& c = graphicEngineStatus.m405C;
    const lagi::BossGrowthLineProjection projection{
        c.m10_nearClipDistance.asS32(), c.m14_farClipDistance.asS32(),
        c.m18_widthScale.asS32(), c.m1C_heightScale.asS32(), c.mC, c.mE, c.mA, c.m8};
    auto& ctx = graphicEngineStatus.m14_vdp1Context[0];
    int emitted = 0;
    for (s32 i = 0; i < task->m4_tick; ++i) {
        auto& particle = task->m8_particles[i];
        sVec3_FP a, b;
        transformAndAddVecByCurrentMatrix(&particle.m0_base, &a);
        transformAndAddVecByCurrentMatrix(&particle.mC_current, &b);
        lagi::BossGrowthParticleLine line{};
        for (int k = 0; k < 3; ++k) {
            line[0][k] = a[k].asS32();
            line[1][k] = b[k].asS32();
        }
        lagi::BossGrowthScreenLine screen{};
        if (!lagi::projectBossGrowthLine(line, projection, screen)) continue;
        if (ctx.mC >= 1018 || ctx.m0_currentVdp1WriteEA == mainContextVdp1[0].end() ||
            ctx.m10 == ctx.m14[0].end() ||
            ctx.m20_pCurrentVdp1Packet >= ctx.m24_vdp1Packets + 1024) break;

        auto& cmd = *ctx.m0_currentVdp1WriteEA;
        cmd = {};
        cmd.m0_CMDCTRL = 0x1006;
        cmd.m4_CMDPMOD = 0x05c4;
        cmd.m6_CMDCOLR = 0xad42;
        cmd.mC_CMDXA = screen[0][0];
        cmd.mE_CMDYA = -screen[0][1];
        cmd.m10_CMDXB = screen[1][0];
        cmd.m12_CMDYB = -screen[1][1];
        cmd.m1C_CMDGRA = ctx.m10 - ctx.m14[0].begin();
        (*ctx.m10)[0] = task->m20_cfg0;
        (*ctx.m10)[1] = task->m22_cfg1;
        ++ctx.m10;
        const float za = line[0][2] / 65536.0f, zb = line[1][2] / 65536.0f;
        const float depth[4] = {za, zb, zb, za};
        lagiRecordVdp1WorldDepth(&cmd, depth);
        const s32 avg = static_cast<s32>((static_cast<s64>(line[0][2]) + line[1][2]) >> 1);
        ctx.m20_pCurrentVdp1Packet->m4_bucketTypes =
            fixedPoint(static_cast<s32>(static_cast<u32>(avg > 0 ? avg : line[0][2]) *
                static_cast<u32>(c.m38_oneOverFarClip.asS32()))).getInteger();
        ctx.m20_pCurrentVdp1Packet->m6_vdp1EA = &cmd;
        ++ctx.m20_pCurrentVdp1Packet;
        ++ctx.m0_currentVdp1WriteEA;
        ++ctx.m1C;
        ++ctx.mC;
        ++emitted;
    }
    static int last = -1, budget = 20;
    if (budget && last != task->m4_tick && (task->m4_tick == 1 || task->m4_tick % 10 == 0)) {
        --budget;
        last = task->m4_tick;
        lagi::platform::logging::writef("[A7Trail] live=%d emitted=%d stop=%u\n",
            last, emitted, unsigned(task->m2C_flags));
    }
}
