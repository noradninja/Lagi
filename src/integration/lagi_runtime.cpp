#include <cstdio>
#include <psp2/kernel/processmgr.h>

#include "lagi/lagi_compat.h"
#include "lagi/platform.h"
#include "lagi/native_scene_mode.h"
#include "lagi/change_display.h"
#include "lagi/still_frame.h"
#include "lagi/vdp2_dirty_audit.h"
#include "lagi/battle_loading_cover.h"
#if LAGI_BATTLE_BUILD_EXECUTE_A3
#include "lagi/battle_startup.h"
#endif
#include "lagi/play_time_clock.h"
#include "lagi/lagi_render_bridge.h"
#include "lagi/lagi_scene_bridge.h"
#include "lagi/vdp1_local_origin.h"
#include "lagi/lagi_input_bridge.h"
#include "lagi/lagi_diagnostics.h"
#include "lagi/disc_image.h"
#include "lagi/lagi_azel_upstream_prelude.h"

#include "task.h"
#include "rootTask.h"
#include "VDP1.h"
#include "VDP2.h"
#include "movie/movie.h"
#include "titleScreen.h"
#include "kernel/moduleManager.h"
#include "battle/BTL_A3/BTL_A3_map6.h"
#include "battle/battleManager.h"
#include "battle/battleOverlay.h"
#if LAGI_BATTLE_POSITION_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
#include "battle/battleEngine.h"
#include "battle/battleDragon.h"
#include "battle/battleGrid.h"
#include "lagi/native_task_disposal.h"
#endif
#include "audio/soundDriver.h"

extern int numActiveTask;
extern u32 frameIndex;
void azelInit();
void resetEngine();
void updateFadeInterrupt();
p_workArea createTitleMenuTask(p_workArea);

namespace lagi::azel {
static lagi::PlayTimeClock playTimeClock;

static std::array<bool, 1024> radarCommandOwned{};
static std::array<std::uint8_t, 1024> battleHudExtensionOwned{};
static std::array<bool, 1024> leftEdgeCommandOwned{};
static std::array<s16, 1024> leftEdgeCommandOrigin{};
static std::array<std::array<float, 4>, 1024> worldCommandViewZ{};
static std::array<bool, 1024> worldCommandDepthValid{};

static void begin_azel_vdp1_frame()
{
    // initVDP1() owns the first six setup commands in context 0. Gameplay/UI
    // commands are emitted after them. Rewind only the transient tail each
    // frame, matching the Saturn command-list lifecycle without asking the
    // desktop renderer to flush it.
    auto& ctx = graphicEngineStatus.m14_vdp1Context[0];
    if (mainContextVdp1[0].size() < 1024)
        return;

    // Azel's desktop frame loop advances this before issuing commands.
    // Extended metadata belongs to one frame: recycled slots used by HUD/LCS
    // commands must not inherit a previous background sprite's far depth.
    ++frameIndex;
    radarCommandOwned.fill(false);
    battleHudExtensionOwned.fill(0);
    leftEdgeCommandOwned.fill(false);
    worldCommandDepthValid.fill(false);
    ctx.m0_currentVdp1WriteEA = mainContextVdp1[0].begin() + 6;
    ctx.m20_pCurrentVdp1Packet = ctx.m24_vdp1Packets;
    ctx.m1C = 0;
    ctx.mC = 0;
    ctx.m10 = ctx.m14[0].begin();
}

// G.45C.0B: establish whether the canonical native palette changes at
// scene transitions, before Neptune consumes the published frame. Sample
// only transition boundaries, not every interactive morph update.
static void trace_dragon_palette_boundary()
{
    static int previousMode=-999,previousStatus=-1,previousOriginX=-1;
    static unsigned remaining=0,reports=0;
    std::int16_t originX=176,originY=112;
    lagi::scene_bridge::capture_local_coordinates(originX,originY);
    const int mode=gGameStatus.m0_gameMode,status=gGameStatus.m4_gameStatus;
    if(mode!=previousMode || status!=previousStatus || originX!=previousOriginX) {
        remaining=3;
        previousMode=mode;previousStatus=status;previousOriginX=originX;
    }
    // In-field encounters keep mode 3. Observe the manager before the
    // publication, including the frames where the field resumes ownership.
    static bool inBattle=false, refresh=false;
    const int manager=gBattleManager ? gBattleManager->m0_status : -1;
    if(manager==3 && !inBattle) {
        inBattle=true;
        remaining=3;
    }
    if(inBattle && manager==1) {
        inBattle=false;
        refresh=(mode==3);
        remaining=3;
    }
    if(mode!=3 || manager!=1)refresh=false;
    if(!gDragonState || (!refresh && (!remaining || reports>=240)))return;
    if(remaining)--remaining;
    const auto level=unsigned(mainGameState.gameStats.m1_dragonLevel);
    if(level>=gDragonMorphDataPerLevel.size())return;
    const auto& morph=gDragonMorphDataPerLevel[level];
    const auto start=0x12000u+unsigned(morph.m_m8[0].m6_textureOffset)*8u;
    if(!morph.m0_numMCBEntries || start>=0x80000u ||
        morph.m0_numMCBEntries>(0x80000u-start)/32u)return;
    const auto size=morph.m0_numMCBEntries*32u;
    const auto* bytes=getVdp1Pointer(0x25C00000u+start);
    if(!bytes)return;
    std::uint32_t hash=2166136261u;
    for(unsigned i=0;i<size;++i) {hash^=bytes[i];hash*=16777619u;}
    if(refresh) {
        refresh=false;
        lagi::platform::logging::writef("[BattlePalette] field resume level=%u hash=%08X range=%05X+%u\n",
            level,hash,start,unsigned(size));
    }
    ++reports;
    lagi::platform::logging::writef(
        "[DragonPaletteBoundary] mode=%d status=%02X previous=%02X origin=%d,%d level=%u cursor=%d,%d range=%05X+%u hash=%08X epoch=%llu\n",
        mode,unsigned(status),unsigned(gGameStatus.m6_previousGameStatus),int(originX),int(originY),level,
        int(mainGameState.gameStats.m1A_dragonCursorX),int(mainGameState.gameStats.m1C_dragonCursorY),
        start,size,hash,static_cast<unsigned long long>(lagi::azel_bridge::native_texture_write_epoch()));
}

static void capture_azel_vdp1_frontend_commands()
{
    auto& ctx = graphicEngineStatus.m14_vdp1Context[0];
    if (mainContextVdp1[0].size() < 6)
        return;

    const auto begin = mainContextVdp1[0].begin() + 6;
    const auto end = ctx.m0_currentVdp1WriteEA;
    std::array<std::uint16_t, 1024> nativeSortKeys{};
    std::array<bool, 1024> nativeSortKeyValid{};
    const auto commandBase = reinterpret_cast<std::uintptr_t>(mainContextVdp1[0].data());
    const auto commandLimit = commandBase + mainContextVdp1[0].size() * sizeof(s_vdp1Command);
    for (auto* packet = ctx.m24_vdp1Packets;
         packet < ctx.m20_pCurrentVdp1Packet && packet < ctx.m24_vdp1Packets + 1024;
         ++packet) {
        const auto address = reinterpret_cast<std::uintptr_t>(packet->m6_vdp1EA);
        if (address < commandBase || address >= commandLimit ||
            (address - commandBase) % sizeof(s_vdp1Command)) continue;
        const auto index = (address - commandBase) / sizeof(s_vdp1Command);
        if (index >= nativeSortKeys.size()) continue;
        nativeSortKeys[index] = packet->m4_bucketTypes;
        nativeSortKeyValid[index] = true;
    }
    // Azel's list uses a shared logical local origin (its setup command
    // precedes the transient draw tail). Match the model bridge's logical
    // canvas convention, including the existing centered Y=112 mapping.
    lagi::Vdp1LocalOrigin origin;
    lagi::scene_bridge::capture_local_coordinates(origin.x, origin.y);
    static lagi::Vdp1LocalOrigin previousOrigin;
    if (origin.x != previousOrigin.x || origin.y != previousOrigin.y) {
        lagi::platform::logging::writef("[VDP1LocalOrigin] logical=%d,%d centeredDelta=%d,%d\n",
            int(origin.x), int(origin.y), int(origin.x)-176, int(origin.y)-112);
        previousOrigin = origin;
    }
    unsigned int commandCount = 0u;
    unsigned int normalSprites = 0u;
    unsigned int scaledSprites = 0u;
    unsigned int distortedSprites = 0u;
    unsigned int polylines = 0u;
    unsigned int otherCommands = 0u;
    std::uint32_t signature = 2166136261u;

    for (auto cmd = begin; cmd != end; ++cmd) {
        lagi::azel_bridge::Vdp1UiCommand ui{};
        ui.cmdCtrl = cmd->m0_CMDCTRL;
        ui.cmdPmod = cmd->m4_CMDPMOD;
        ui.cmdColr = cmd->m6_CMDCOLR;
        ui.cmdSrca = cmd->m8_CMDSRCA;
        ui.cmdSize = cmd->mA_CMDSIZE;
        const auto nativeIndex = static_cast<std::size_t>(cmd - mainContextVdp1[0].begin());
        ui.fieldRadar = nativeIndex < radarCommandOwned.size() && radarCommandOwned[nativeIndex];
        if(nativeIndex < battleHudExtensionOwned.size())
            ui.battleHudExtension = battleHudExtensionOwned[nativeIndex];
        ui.leftEdgeAnchored = nativeIndex < leftEdgeCommandOwned.size() && leftEdgeCommandOwned[nativeIndex];
        if(ui.leftEdgeAnchored)ui.leftEdgeOrigin=leftEdgeCommandOrigin[nativeIndex];
        if (nativeIndex < worldCommandDepthValid.size() && worldCommandDepthValid[nativeIndex]) {
            ui.hasWorldDepth = true;
            std::copy(worldCommandViewZ[nativeIndex].begin(), worldCommandViewZ[nativeIndex].end(), ui.viewZ);
        }
        if (nativeIndex < nativeSortKeys.size()) {
            ui.nativeSortKey = nativeSortKeys[nativeIndex];
            ui.hasNativeSortKey = nativeSortKeyValid[nativeIndex];
        }
        if ((ui.cmdPmod & 4u) && cmd->m1C_CMDGRA < ctx.m14[0].size()) {
            ui.hasGouraud = true;
            for (unsigned i = 0; i < 4; ++i)
                ui.gouraud[i] = ctx.m14[0][cmd->m1C_CMDGRA][i];
        }
        if (const s_vd1ExtendedCommand* extended =
                fetchVdp1ExtendedCommand(*cmd)) {
            ui.depth = extended->depth;
            ui.hasDepth = true;
        }
        ui.xa = cmd->mC_CMDXA;   ui.ya = cmd->mE_CMDYA;
        ui.xb = cmd->m10_CMDXB;  ui.yb = cmd->m12_CMDYB;
        ui.xc = cmd->m14_CMDXC;  ui.yc = cmd->m16_CMDYC;
        ui.xd = cmd->m18_CMDXD;  ui.yd = cmd->m1A_CMDYD;
        origin.normalize(ui);
        lagi::azel_bridge::record_vdp1_ui_command(ui);

        ++commandCount;
        switch (ui.cmdCtrl & 0x000Fu) {
        case 0x0u: ++normalSprites; break;
        case 0x1u: ++scaledSprites; break;
        case 0x2u: ++distortedSprites; break;
        case 0x5u: ++polylines; break;
        default: ++otherCommands; break;
        }

        const std::uint16_t words[] = {
            ui.cmdCtrl, ui.cmdPmod, ui.cmdColr, ui.cmdSrca, ui.cmdSize,
            static_cast<std::uint16_t>(ui.xa),
            static_cast<std::uint16_t>(ui.ya),
            static_cast<std::uint16_t>(ui.xb),
            static_cast<std::uint16_t>(ui.yb)
        };
        for (const std::uint16_t word : words) {
            signature ^= static_cast<std::uint8_t>(word & 0xFFu);
            signature *= 16777619u;
            signature ^= static_cast<std::uint8_t>(word >> 8);
            signature *= 16777619u;
        }
    }

    static int lastMode = -1;
    static int lastStatus = -1;
    static unsigned int heartbeat = 0u;
    const int mode = static_cast<int>(gGameStatus.m0_gameMode);
    const int status = static_cast<int>(gGameStatus.m4_gameStatus);
    const bool periodicSample = (heartbeat++ % 120u) == 0u;
    if (mode != lastMode || status != lastStatus || periodicSample) {
        lagi::platform::logging::writef(
            "[PresentationTrace][AzelVDP1] mode=%d status=%d cmds=%u "
            "normal=%u scaled=%u distorted=%u polyline=%u other=%u hash=%08X\n",
            mode,
            status,
            commandCount,
            normalSprites,
            scaledSprites,
            distortedSprites,
            polylines,
            otherCommands,
            static_cast<unsigned int>(signature));
        lastMode = mode;
        lastStatus = status;
    }

    if (gGameStatus.m0_gameMode == 1 && commandCount != 0u) {
        static unsigned int detailBudget = 48u;
        if (detailBudget != 0u) {
            unsigned int index = 0u;
            for (auto cmd = begin;
                 cmd != end && index < 8u && detailBudget != 0u;
                 ++cmd, ++index, --detailBudget) {
                lagi::platform::logging::writef(
                    "[PresentationTrace][AzelVDP1Cmd] i=%u CTRL=%04X PMOD=%04X "
                    "COLR=%04X SRCA=%04X SIZE=%04X "
                    "A=(%d,%d) B=(%d,%d) C=(%d,%d) D=(%d,%d)\n",
                    index,
                    cmd->m0_CMDCTRL,
                    cmd->m4_CMDPMOD,
                    cmd->m6_CMDCOLR,
                    cmd->m8_CMDSRCA,
                    cmd->mA_CMDSIZE,
                    cmd->mC_CMDXA, cmd->mE_CMDYA,
                    cmd->m10_CMDXB, cmd->m12_CMDYB,
                    cmd->m14_CMDXC, cmd->m16_CMDYC,
                    cmd->m18_CMDXD, cmd->m1A_CMDYD);
            }
        }
    }
}

static void build_rbg0_gpu_parameter(
    const sCoefficientTableData& t,
    float transform[8],
    float coefficient[4])
{
    auto truncFP = [](s32 v) -> s32 {
        return v & static_cast<s32>(0xFFFFFFC0u);
    };
    auto signExt14fp = [](s16 v) -> s32 {
        s32 x = static_cast<s32>(v) & 0x3FFF;
        if (x & 0x2000)
            x |= static_cast<s32>(0xFFFFC000u);
        return x << 16;
    };
    auto truncMx = [](s32 v) -> s32 {
        return (v & 0x3FFFFFC0) |
            ((v & 0x20000000) ? static_cast<s32>(0xE0000000u) : 0);
    };
    auto fpMul = [](s32 a, s32 b) -> s32 {
        return static_cast<s32>(
            (static_cast<long long>(a) * static_cast<long long>(b)) >> 16);
    };
    auto fp = [](s32 v) -> float {
        return static_cast<float>(v) / 65536.0f;
    };

    const s32 A = truncFP(t.m1C);
    const s32 B = truncFP(t.m20);
    const s32 C = truncFP(t.m24);
    const s32 D = truncFP(t.m28);
    const s32 E = truncFP(t.m2C);
    const s32 F = truncFP(t.m30);

    const s32 Px = signExt14fp(t.m34);
    const s32 Py = signExt14fp(t.m36);
    const s32 Pz = signExt14fp(t.m38);
    const s32 Cx = signExt14fp(t.m3C);
    const s32 Cy = signExt14fp(t.m3E);
    const s32 Cz = signExt14fp(t.m40);

    const s32 Xp =
        fpMul(A, Px - Cx) + fpMul(B, Py - Cy) +
        fpMul(C, Pz - Cz) + Cx + truncMx(t.m44);
    const s32 Yp =
        fpMul(D, Px - Cx) + fpMul(E, Py - Cy) +
        fpMul(F, Pz - Cz) + Cy + truncMx(t.m48);

    const s32 xmul = truncFP(t.m0) - Px;
    const s32 ymul = truncFP(t.m4) - Py;
    const s32 zrel = truncFP(t.m8_Zst) - Pz;

    const s32 xBase =
        fpMul(A, xmul) + fpMul(B, ymul) + fpMul(C, zrel);
    const s32 yBase =
        fpMul(D, xmul) + fpMul(E, ymul) + fpMul(F, zrel);

    const s32 xStep =
        fpMul(A, truncFP(t.m14)) + fpMul(B, truncFP(t.m18));
    const s32 yStep =
        fpMul(D, truncFP(t.m14)) + fpMul(E, truncFP(t.m18));

    const s32 xYStep =
        fpMul(A, truncFP(t.mC)) + fpMul(B, truncFP(t.m10));
    const s32 yYStep =
        fpMul(D, truncFP(t.mC)) + fpMul(E, truncFP(t.m10));

    transform[0] = fp(xBase);
    transform[1] = fp(yBase);
    transform[2] = fp(xStep);
    transform[3] = fp(yStep);
    transform[4] = fp(xYStep);
    transform[5] = fp(yYStep);
    transform[6] = fp(Xp);
    transform[7] = fp(Yp);

    // KAst is consumed as an unsigned 32-bit fixed-point accumulator by
    // Azel's RBG0 renderer before the >>16 table index extraction. Preserve
    // that wrap domain here instead of interpreting 0x80000000 as -32768.
    coefficient[0] =
        static_cast<float>(static_cast<u32>(t.m54)) / 65536.0f;
    coefficient[1] = fp(truncFP(t.m58));
    coefficient[2] = fp(truncFP(t.m5C));
    coefficient[3] = 0.0f;
}

bool runtime_init()
{
    lagi::platform::logging::writef("[BattleBuild] native=%d executeA3=%d linkAudit=%d\n",
        LAGI_BATTLE_BUILD_NATIVE,LAGI_BATTLE_BUILD_EXECUTE_A3,LAGI_BATTLE_BUILD_LINK_AUDIT);
    if (!lagi::diagnostics::saturn_memory_readers()) {
        std::printf("[Azel] Saturn memory reader smoke test FAILED\n");
        lagi::platform::renderer::failure("[FAIL] SATURN MEMORY READERS");
        return false;
    }
    std::printf("[Azel] Saturn memory reader smoke test passed\n");

    if (!lagi::disc::mounted()) {
        std::printf("[Disc] no selected ISO9660 image mounted\n");
        lagi::platform::renderer::failure("[FAIL] SELECTED CUE/BIN MOUNT");
        return false;
    }

    lagi::platform::renderer::set_disc_alive(true);

    // 0.040-alpha: enter through Azel's native startup path. Azel owns all
    // game/global initialization, VDP state, initial task creation, title
    // sequencing, New Game setup and subsequent game-status transitions.
    // Lagi provides only the Vita platform services underneath those calls.
    azelCdNumber = lagi::disc::selected_disc() - 1;
    azelInit();
    resetEngine();
    playTimeClock={};
    playTimeClock.sample(sceKernelGetProcessTimeWide());

    // Native boot can enter the title movie immediately. Stop the CPU loading
    // framebuffer from overwriting GXM/movie presentation; front-end VDP2
    // composition will be added to this same native presentation path.
    lagi::platform::renderer::show_game_presentation();

    lagi::platform::logging::writef(
        "[AzelBoot] native azelInit/resetEngine complete; initial task active\n");
    return true;
}
namespace {

void correct_reconstructed_fade_step(sFadeControlsChannel& channel)
{
    if (channel.m20_stopped != 0)
        return;

    bool corrected = false;
    for (unsigned int i = 0; i < 3u; ++i) {
        const std::int32_t current = channel.m0_color[i].asS32();
        const std::int32_t target =
            static_cast<std::int32_t>(channel.m18_targetColor[i]) << 16;
        const std::int32_t step = channel.mC_colorStep[i].asS32();
        const std::int64_t delta =
            static_cast<std::int64_t>(target) -
            static_cast<std::int64_t>(current);

        // Upstream Azel currently reconstructs fadePalette() as
        //     step = (current - target) / frames
        // while updateFadeInterrupt() advances with
        //     current += step.
        // That walks away from the requested Saturn target until the final
        // frame snaps to it. Preserve Azel's target and timing, but correct
        // the reconstructed step direction at the platform boundary.
        if ((delta > 0 && step < 0) || (delta < 0 && step > 0)) {
            channel.mC_colorStep[i] =
                fixedPoint::fromS32(-step);
            corrected = true;
        }
    }

    if (corrected) {
        platform::logging::writef(
            "[FadeCompat] corrected reconstructed fade step direction\n");
    }
}

void correct_reconstructed_fade_steps()
{
    correct_reconstructed_fade_step(g_fadeControls.m0_fade0);
    correct_reconstructed_fade_step(g_fadeControls.m24_fade1);
}

} // namespace

#if LAGI_BATTLE_POSITION_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
// Producer-owned diagnostic only. No task state is modified and no pointers
// cross to the renderer. Compare raw native coordinates before any FP32
// conversion. Only sample the current supported battle's live task graph.
struct BattlePositionTrace {
    const void* owner{};
    std::uint64_t previousFrame=0,peakFrame=0;
    std::array<std::int32_t,3> previousActor{},previousEngine{},previousCenter{},peakActor{},peakEngine{},peakCenter{};
    std::uint64_t peak=0;
    unsigned ticks=0,transitionBudget=80;
    int quadrant=-1,mode=-1,moving=-1;
};
static BattlePositionTrace battlePositionTrace;

static void traceBattlePosition(bool retainedLoadingScene) {
    auto& t=battlePositionTrace;
    if(retainedLoadingScene || gGameStatus.m0_gameMode!=4 || !gBattleManager) {t={};return;}
    auto* overlay=gBattleManager->m10_battleOverlay;
    const auto live=[](const void* p) {
        auto* task=p?lagi::tasks::find_linked_work_area_task(p):nullptr;
        return task && !task->isFinished();
    };
    if(!live(overlay)) {t={};return;}
    const auto* engine=overlay->m4_battleEngine;
    const auto* dragon=overlay->m18_dragon;
    const auto* grid=overlay->m8_gridTask;
    if(!live(engine) || !live(dragon) || !live(grid)) {t={};return;}
    if(t.owner!=overlay) {t={};t.owner=overlay;}
    const auto frame=lagi::azel_bridge::published_frame_number();
    const auto raw=[](const sVec3_FP& v) {
        return std::array<std::int32_t,3>{v[0].asS32(),v[1].asS32(),v[2].asS32()};
    };
    const auto actor=raw(dragon->m8_position),enginePos=raw(engine->m104_dragonPosition),center=raw(engine->mC_battleCenter);
    const int quadrant=engine->m22C_dragonCurrentQuadrant,mode=int(engine->m38C_battleMode);
    const int moving=engine->m188_flags.m1000000_dragonMoving;
    const bool contiguous=t.previousFrame && frame==t.previousFrame+1;
    if(contiguous) {
        std::uint64_t delta=0;
        for(unsigned i=0;i<3;++i) {
            // Relative to battle center, rather than mistaking auto-scroll
            // for a positional error. int64 avoids signed overflow.
            const auto d=(std::int64_t(actor[i])-center[i])-
                (std::int64_t(t.previousActor[i])-t.previousCenter[i]);
            const auto mag=static_cast<std::uint64_t>(d<0?-d:d);
            if(mag>delta)delta=mag;
        }
        if(delta>t.peak) {t.peak=delta;t.peakFrame=frame;t.peakActor=actor;t.peakEngine=enginePos;t.peakCenter=center;}
    }
    const bool transition=quadrant!=t.quadrant || mode!=t.mode || moving!=t.moving;
    const bool report=(t.ticks++%30u)==0u || (transition && t.transitionBudget);
    if(transition && t.transitionBudget)--t.transitionBudget;
    if(report) {
        const auto velocity=raw(dragon->m5C_deltaPosition),integrate=raw(engine->m6C_dragonIntegrateStep);
        const auto rot=raw(dragon->m14_rotation),cam=raw(grid->m34_cameraPosition),camRot=raw(grid->mB4_cameraRotation);
        const auto scroll=raw(engine->m1A0_battleAutoScrollDelta);
        std::int32_t view[12]{};
        const bool viewValid=lagi::azel_bridge::native_scene_view_matrix(view);
        platform::logging::writef("[BattlePosition] frame=%llu tick=%u quadrant=%d previous=%d direction=%d mode=%d submode=%d moving=%d "
            "actor=%d,%d,%d engine=%d,%d,%d center=%d,%d,%d delta=%d,%d,%d integrate=%d,%d,%d scroll=%d,%d,%d "
            "rot=%d,%d,%d camera=%d,%d,%d cameraRot=%d,%d,%d contiguous=%u peak=%llu peakFrame=%llu\n",
            static_cast<unsigned long long>(frame),unsigned(frameIndex),quadrant,int(engine->m22D_dragonPreviousQuadrant),
            int(engine->m22E_dragonMoveDirection),mode,int(engine->m38D_battleSubMode),moving,
            actor[0],actor[1],actor[2],enginePos[0],enginePos[1],enginePos[2],center[0],center[1],center[2],
            velocity[0],velocity[1],velocity[2],integrate[0],integrate[1],integrate[2],scroll[0],scroll[1],scroll[2],
            rot[0],rot[1],rot[2],cam[0],cam[1],cam[2],camRot[0],camRot[1],camRot[2],
            unsigned(contiguous),static_cast<unsigned long long>(t.peak),static_cast<unsigned long long>(t.peakFrame));
        platform::logging::writef("[BattlePositionView] frame=%llu valid=%u matrix=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d "
            "peakActor=%d,%d,%d peakEngine=%d,%d,%d peakCenter=%d,%d,%d\n",
            static_cast<unsigned long long>(frame),unsigned(viewValid),view[0],view[1],view[2],view[3],view[4],view[5],
            view[6],view[7],view[8],view[9],view[10],view[11],
            t.peakActor[0],t.peakActor[1],t.peakActor[2],t.peakEngine[0],t.peakEngine[1],t.peakEngine[2],
            t.peakCenter[0],t.peakCenter[1],t.peakCenter[2]);
        t.peak=0;t.peakFrame=0;t.peakActor={};t.peakEngine={};t.peakCenter={};
    }
    t.previousFrame=frame;t.previousActor=actor;t.previousEngine=enginePos;t.previousCenter=center;
    t.quadrant=quadrant;t.mode=mode;t.moving=moving;
}
#endif

void runtime_frame()
{
    static unsigned int startupFrame = 0;
    const bool traceStartup = startupFrame < 3;
#if LAGI_VDP2_STAGING_TRACE
    lagi::platform::renderer::presentation_vdp2_staging_trace_begin(gGameStatus.m0_gameMode==4);
#endif
#if LAGI_BATTLE_POSITION_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    if(gGameStatus.m0_gameMode!=4)battlePositionTrace={};
#endif
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    const auto traceFrameStart=sceKernelGetProcessTimeWide();
    std::uint64_t traceTasksEnd=0,traceSlotStart=0,traceSlotEnd=0,tracePublishEnd=0,traceReceiptEnd=0;
    std::uint64_t traceCaptureStart=0,traceCaptureEnd=0,traceSceneEnd=0,traceSoundUpdateStart=0,
        traceSoundUpdateEnd=0,traceVdp2End=0,traceLastUpdateEnd=0,traceMovieClearStart=0,traceMovieClearEnd=0;
    lagi::NativeVdp1Control traceControl{};
    lagi::NativeVdp1RetentionReceipt traceReceipt{};
#endif

    lagi::input_bridge::sync_to_azel();

    // Azel's Saturn VBlank normally advances fade state before the task pass.
    // Correct the sign error in the current host reconstruction before the
    // channel is advanced; Azel still owns the target color and frame count.
    correct_reconstructed_fade_steps();
    updateFadeInterrupt();

    lagi::diagnostics::trace_fade_state();

    {
        const auto& regs = vdp2Controls.m20_registers[0];
        lagi::platform::renderer::set_azel_color_offset_state(
            regs.m110_CLOFEN,
            regs.m112_CLOFSL,
            regs.m114_COAR,
            regs.m116_COAG,
            regs.m118_COAB,
            regs.m11A_COBR,
            regs.m11C_COBG,
            regs.m11E_COBB);
    }

    begin_azel_vdp1_frame();
    lagi::azel_bridge::begin_frame(gGameStatus.m0_gameMode == 3 || gGameStatus.m0_gameMode == 4);

    // Native 3D scene capability check. Town (1) and field (3) both
    // remain Azel-owned; Lagi only opens their generic presentation boundary.
    static unsigned lastNativeSceneMode = 0u;
    const bool nativeTransitionFrame =
        gGameStatus.m0_gameMode == -1 && lastNativeSceneMode != 0u;
    const bool nativeSceneFrame = nativeTransitionFrame ||
        lagi::native_scene_mode(gGameStatus.m0_gameMode);
    if (!nativeTransitionFrame && nativeSceneFrame)
        lastNativeSceneMode = static_cast<unsigned>(gGameStatus.m0_gameMode);
    if (gGameStatus.m0_gameMode == 0)
        lastNativeSceneMode = 0u;
    // Restart the presentation fade on every field entry, including a return
    // through movie/menu mode. Azel retains ownership of module selection.
    static bool wasFieldFrame = false;
    const bool fieldFrame = gGameStatus.m0_gameMode == 3;
    if (fieldFrame && !wasFieldFrame)
    {
        // Restore the field-entry fade through Azel's native controller.
        // This replaces the old independent renderer-side 30-frame clock.
        fadePalette(&g_fadeControls.m0_fade0, 0x8000,
                    g_fadeControls.m_48, 30u);
        fadePalette(&g_fadeControls.m24_fade1, 0x8000,
                    g_fadeControls.m_4A, 30u);
    }
    wasFieldFrame = fieldFrame;
    if (traceStartup)
        lagi::platform::logging::writef(
            "[AzelBoot] frame=%u tasks=%d currentInitial=%p pendingInitial=%p\n",
            startupFrame,
            numActiveTask,
            reinterpret_cast<void*>(initialTaskStatus.m_currentTask),
            reinterpret_cast<void*>(initialTaskStatus.m_pendingTask));

    // LAGI_TASK_FRAME_PROFILE_BEGIN: includes native Update AND Draw callbacks,
    // but excludes producer-slot waiting and frame publication below.
    const auto taskFrameStartUs = sceKernelGetProcessTimeWide();
    // The desktop VBlank callback is not run by the Vita loop. Supply elapsed
    // native 60 Hz units to Azel's existing module-manager time consumer.
    // Do not call interrupt_VBlankIn(): that also advances fades/VDP state.
    vblankData.mC_numFramesPresented=playTimeClock.sample(taskFrameStartUs);
    runTasks();
    vblankData.mC_numFramesPresented=0;
    lagi::platform::renderer::presentation_profile_tasks_us(
        static_cast<unsigned int>(sceKernelGetProcessTimeWide() - taskFrameStartUs));
    // LAGI_TASK_FRAME_PROFILE_END
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceTasksEnd=sceKernelGetProcessTimeWide();
#endif

    // Flight Phase 1: record only the transition into and activity around
    // game status 0x50 / game mode 3. This is diagnostic only; field
    // presentation remains disabled until the next milestone.
    {
        static int lastFlightStatus = -1;
        static int lastFlightMode = -1;
        static int lastFlightNext = -1;
        const int status = gGameStatus.m4_gameStatus;
        const int mode = gGameStatus.m0_gameMode;
        const int next = gGameStatus.m8_nextGameStatus;
        const bool flightRelevant =
            status == 5 || status == 0x50 || next == 0x50 || mode == 3;
        if (flightRelevant &&
            (status != lastFlightStatus ||
             mode != lastFlightMode ||
             next != lastFlightNext)) {
            lagi::platform::logging::writef(
                "[LagiFlight] status=%02X mode=%d next=%02X prev=%02X tasks=%d\n",
                static_cast<unsigned>(status),
                mode,
                static_cast<unsigned>(next),
                static_cast<unsigned>(gGameStatus.m6_previousGameStatus),
                numActiveTask);
            lastFlightStatus = status;
            lastFlightMode = mode;
            lastFlightNext = next;
        }
    }

    // Capture the VDP1 commands Azel emitted this frame before the transient
    // command tail is rewound on the next host frame. Neptune publishes this
    // snapshot only after it owns the front-end render slot.
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceCaptureStart=sceKernelGetProcessTimeWide();
#endif
    trace_dragon_palette_boundary();
    capture_azel_vdp1_frontend_commands();
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceCaptureEnd=sceKernelGetProcessTimeWide();
#endif

    const bool battleCoverActive = lagi::battleLoadingCover.active;
    const bool incomingBattleSceneReady = battleCoverActive &&
        gBattleManager && gBattleManager->m10_battleOverlay &&
        gBattleManager->m10_battleOverlay->m4_battleEngine;
    const bool retainBattleLoadingScene=lagi::battleLoadingCover.retainPreviousScene(
        lagi::azel_bridge::submission_count(),incomingBattleSceneReady);
    if (nativeSceneFrame && !retainBattleLoadingScene) {
        // Azel owns the active scene and all of its task/gameplay state.
        // Lagi snapshots only renderer-facing state through the generic scene
        // bridge after the native task pass.
        unsigned textScope=0;
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
        // Capture BEFORE interruptVDP2Update, with an independent dirty
        // mask. The later save-menu capture, if any, always copies in full.
        if(gGameStatus.m0_gameMode==4 && gBattleManager && !battleCoverActive &&
           gBattleManager->m10_battleOverlay &&
           gBattleManager->m10_battleOverlay->m4_battleEngine &&
           gBattleManager->m10_battleOverlay->m1C_envTask)
            textScope=lagi::vdp2_dirty::battleScope(4,
                gBattleManager->m2_currentBattleOverlayId,
                gBattleManager->m6_subBattleId,true);
#endif
        lagi::scene_bridge::sync_presentation_state(textScope,frameIndex);
        if (gGameStatus.m0_gameMode == -1 && lastNativeSceneMode != 0u)
            lagi::platform::renderer::presentation_set_scene_mode(lastNativeSceneMode);
    }

#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceSceneEnd=sceKernelGetProcessTimeWide();
#endif
    if (gGameStatus.m4_gameStatus == 2 &&
        (vdp2Controls.m4_pendingVdp2Regs->m20_BGON & 0x1u) != 0) {
        static unsigned int d5Vdp1DiagFrames = 0;
        if (d5Vdp1DiagFrames < 8u) {
            // The current frame is not published until frontend_present_vdp2(),
            // so inspect the live command buffer directly through the capture
            // count by walking the native VDP1 tail here.
            auto& ctx = graphicEngineStatus.m14_vdp1Context[0];
            const auto begin = mainContextVdp1[0].begin() + 6;
            const auto end = ctx.m0_currentVdp1WriteEA;
            unsigned int count = 0;
            for (auto cmd = begin; cmd != end && count < 12u; ++cmd, ++count) {
                lagi::platform::logging::writef(
                    "[D5VDP1] f=%u i=%u CTRL=%04X PMOD=%04X COLR=%04X "
                    "SRCA=%04X SIZE=%04X A=(%d,%d) B=(%d,%d) "
                    "C=(%d,%d) D=(%d,%d)\n",
                    d5Vdp1DiagFrames, count,
                    cmd->m0_CMDCTRL, cmd->m4_CMDPMOD,
                    cmd->m6_CMDCOLR, cmd->m8_CMDSRCA,
                    cmd->mA_CMDSIZE,
                    cmd->mC_CMDXA, cmd->mE_CMDYA,
                    cmd->m10_CMDXB, cmd->m12_CMDYB,
                    cmd->m14_CMDXC, cmd->m16_CMDYC,
                    cmd->m18_CMDXD, cmd->m1A_CMDYD);
            }
            ++d5Vdp1DiagFrames;
        }
    }

    // Preserve the upstream PDS frame ordering for audio. The Vita runtime
    // owns the host loop, so service Azel's sound driver here at the same
    // post-task boundary where upstream PDS.cpp calls updateSound().
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceSoundUpdateStart=sceKernelGetProcessTimeWide();
#endif
    updateSound();
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceSoundUpdateEnd=sceKernelGetProcessTimeWide();
#endif

    // Service the Saturn-side VDP2 deferred register/DMA work and the platform
    // movie backend at the same host-frame boundary used by the existing
    // native runtime integration.
    interruptVDP2Update();
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceVdp2End=sceKernelGetProcessTimeWide();
#endif
    if (gGameStatus.m0_gameMode == 0) {
        // Movie subtitles and matte are native VDP2 layers too. Stage them
        // after DMA, before lastUpdateFunction submits the next movie frame.
        // The movie renderer copies staging state only while owning its slot.
        lagi::platform::renderer::presentation_set_vdp2_text(
            getVdp2Vram(0), getVdp2Cram(0), getVdp2Vram(0x3E000),
            0u, false,
            graphicEngineStatus.m40BC_layersConfig[0].scrollX,
            graphicEngineStatus.m40BC_layersConfig[0].scrollY,
            graphicEngineStatus.m40BC_layersConfig[1].scrollX,
            graphicEngineStatus.m40BC_layersConfig[1].scrollY,
            graphicEngineStatus.m40BC_layersConfig[3].scrollX,
            graphicEngineStatus.m40BC_layersConfig[3].scrollY);
    }
    lastUpdateFunction();
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceLastUpdateEnd=sceKernelGetProcessTimeWide();
#endif

    // Tasks above can start a new fade and change CLOFEN/CLOFSL as part of
    // the same VDP2 update that makes new front-end artwork visible. Refresh
    // Neptune from the completed Saturn register state here as well as at the
    // start of the frame, so a newly enabled layer cannot appear for one
    // frame without its color offset (notably the title NBG1 handoff).
    {
        const auto& regs = vdp2Controls.m20_registers[0];
        lagi::platform::renderer::set_azel_color_offset_state(
            regs.m110_CLOFEN,
            regs.m112_CLOFSL,
            regs.m114_COAR,
            regs.m116_COAG,
            regs.m118_COAB,
            regs.m11A_COBR,
            regs.m11C_COBG,
            regs.m11E_COBB);
    }

    // Publish the primary native scene fade with this frame. The reconstructed
    // native setup often enables BACK only; it still drives the whole-scene
    // transition in fade0. Do not infer it from an Edge camera flag or advance
    // a second fade clock on the renderer thread.
    if (nativeSceneFrame)
        lagi::platform::renderer::presentation_set_scene_color_offset(
            g_fadeControls.m0_fade0.m0_color[0].getInteger(),
            g_fadeControls.m0_fade0.m0_color[1].getInteger(),
            g_fadeControls.m0_fade0.m0_color[2].getInteger());
    // Front-end VDP2 presentation is a platform service. Azel owns all title
    // graphics, text, palettes, blinking, input and state transitions; Lagi
    // simply presents the VDP2 memory that Azel has already produced.
    const bool titleActive =
        initialTaskStatus.m_currentTask == createTitleScreenTask ||
        initialTaskStatus.m_currentTask == createTitleMenuTask;
    // Game status 2 is the complete FLD_D5 name-entry sequence, not merely
    // the keyboard. Azel deliberately keeps NBG0 disabled while field script 0
    // presents the opening background/dialogue, then nameEntryEnable() turns
    // NBG0 on when the keyboard is actually allowed to appear. Keep presenting
    // D5 throughout that sequence and carry NBG0 visibility separately.
    const bool d5NameSequenceActive =
        gGameStatus.m4_gameStatus == 2;
    const bool nameKeyboardVisible =
        d5NameSequenceActive &&
        (vdp2Controls.m4_pendingVdp2Regs->m20_BGON & 0x1) != 0;

    // loadSaveBackground() owns a distinct VDP2 layout: both NBG0/NBG1 are
    // 16x16, 8bpp, one-word pattern names in auxiliary/no-flip mode. Detect
    // that exact native register state so Continue and in-scene save tasks
    // share the same presentation path without a renderer-side menu guess.
    const s_VDP2Regs* const liveRegs = vdp2Controls.m4_pendingVdp2Regs;
    const bool saveMenuActive = liveRegs &&
        (((liveRegs->m28_CHCTLA >> 4) & 7u) == 1u) &&
        (((liveRegs->m28_CHCTLA >> 12) & 3u) == 1u) &&
        ((liveRegs->m28_CHCTLA & 0x0101u) == 0x0101u) &&
        ((liveRegs->m30_PNCN0 & 0xC000u) == 0xC000u) &&
        ((liveRegs->m32_PNCN1 & 0xC000u) == 0xC000u) &&
        ((liveRegs->mE4_CRAOFA & 0x77u) == 0x55u);

    if (saveMenuActive) {
        // Save/load can be a child of town/field or the standalone Continue
        // module. Snapshot the task-owned Saturn planes only after its VDP2
        // register/DMA update has completed for this frame.
        lagi::platform::renderer::presentation_set_vdp2_text(
            getVdp2Vram(0),
            getVdp2Cram(0),
            getVdp2Vram(0x3E000),
            static_cast<unsigned int>(graphicEngineStatus.m40AC.m0_menuId),
            true,
            graphicEngineStatus.m40BC_layersConfig[0].scrollX,
            graphicEngineStatus.m40BC_layersConfig[0].scrollY,
            graphicEngineStatus.m40BC_layersConfig[1].scrollX,
            graphicEngineStatus.m40BC_layersConfig[1].scrollY,
            graphicEngineStatus.m40BC_layersConfig[3].scrollX,
            graphicEngineStatus.m40BC_layersConfig[3].scrollY);

        if (!nativeSceneFrame) {
            static const float cameraPosition[3] = {0.0f, 0.0f, 0.0f};
            static const float cameraTarget[3] = {0.0f, 0.0f, 1.0f};
            static const float cameraUp[3] = {0.0f, 1.0f, 0.0f};
            lagi::platform::renderer::presentation_set_scene_mode(
                static_cast<unsigned int>(gGameStatus.m0_gameMode));
            lagi::platform::renderer::presentation_set_camera(
                cameraPosition, cameraPosition, cameraTarget, cameraUp,
                0.0f, 0.0f, 0.0f);
        }
    }

    if (titleActive)
        lagi::diagnostics::log_title_vdp2_once();

    if (d5NameSequenceActive) {
        static bool loggedD5Vdp2 = false;
        if (!loggedD5Vdp2) {
            const auto* regs = vdp2Controls.m4_pendingVdp2Regs;
            const auto& a = gCoefficientTables[0][vdp2Controls.m0_doubleBufferIndex];
            const auto& b = gCoefficientTables[1][vdp2Controls.m0_doubleBufferIndex];
            lagi::platform::logging::writef(
                "[D5VDP2] BGON=%04X RPMD=%u PLSZ=%04X PNCR=%04X MPOFR=%04X "
                "KTCTL=%04X KTAOF=%04X WCTLC=%04X WCTLD=%04X LWTA1=%08X\n",
                regs->m20_BGON,
                static_cast<unsigned int>(regs->mB0_RPMD & 3u),
                regs->m3A_PLSZ, regs->m38_PNCR, regs->m3E_MPOFR,
                regs->mB4_KTCTL, regs->mB6_KTAOF,
                regs->mD4_WCTLC, regs->mD6_WCTLD,
                static_cast<unsigned int>(regs->mDC_LWTA1));
            lagi::platform::logging::writef(
                "[D5RBG0A] Xst=%08X Yst=%08X DXx=%08X DXy=%08X DYx=%08X DYy=%08X "
                "A=%08X B=%08X D=%08X E=%08X Px=%04X Py=%04X Cx=%04X Cy=%04X "
                "Mx=%08X My=%08X KAst=%08X DKAx=%08X DKAy=%08X\n",
                static_cast<unsigned int>(a.m0),
                static_cast<unsigned int>(a.m4),
                static_cast<unsigned int>(a.mC),
                static_cast<unsigned int>(a.m10),
                static_cast<unsigned int>(a.m14),
                static_cast<unsigned int>(a.m18),
                static_cast<unsigned int>(a.m1C),
                static_cast<unsigned int>(a.m20),
                static_cast<unsigned int>(a.m28),
                static_cast<unsigned int>(a.m2C),
                static_cast<unsigned int>(static_cast<u16>(a.m34)),
                static_cast<unsigned int>(static_cast<u16>(a.m36)),
                static_cast<unsigned int>(static_cast<u16>(a.m3C)),
                static_cast<unsigned int>(static_cast<u16>(a.m3E)),
                static_cast<unsigned int>(a.m44),
                static_cast<unsigned int>(a.m48),
                static_cast<unsigned int>(a.m54),
                static_cast<unsigned int>(a.m58),
                static_cast<unsigned int>(a.m5C));
            lagi::platform::logging::writef(
                "[D5RBG0B] Xst=%08X Yst=%08X DXx=%08X DXy=%08X DYx=%08X DYy=%08X "
                "A=%08X B=%08X D=%08X E=%08X Mx=%08X My=%08X KAst=%08X DKAx=%08X DKAy=%08X\n",
                static_cast<unsigned int>(b.m0),
                static_cast<unsigned int>(b.m4),
                static_cast<unsigned int>(b.mC),
                static_cast<unsigned int>(b.m10),
                static_cast<unsigned int>(b.m14),
                static_cast<unsigned int>(b.m18),
                static_cast<unsigned int>(b.m1C),
                static_cast<unsigned int>(b.m20),
                static_cast<unsigned int>(b.m28),
                static_cast<unsigned int>(b.m2C),
                static_cast<unsigned int>(b.m44),
                static_cast<unsigned int>(b.m48),
                static_cast<unsigned int>(b.m54),
                static_cast<unsigned int>(b.m58),
                static_cast<unsigned int>(b.m5C));
            loggedD5Vdp2 = true;
        }
    }

    if (d5NameSequenceActive || nativeSceneFrame) {
        // Snapshot the RBG0 control surface that Azel already produced.
        // Neptune consumes this as renderer state only; all map selection,
        // coefficient generation, windows and sequencing remain Azel-owned.
        const auto* regs = vdp2Controls.m4_pendingVdp2Regs;
        lagi::platform::renderer::FrontendRbg0State state{};
        // D5 uses a single native back-screen color word. Its white-to-neutral
        // transition must remain visible after BGON.RBG0 is disabled.
        state.backColor=*reinterpret_cast<const u16*>(getVdp2Vram((regs->mAC_BKTA&0x7ffffu)*2u));

        // Derive page size from the active character/pattern format. Each rotation-map
        // plane uses the authored page size. Derive both parameter A and B
        // maps exactly as renderer_vdp2.cpp does from MPOFR + MPxxR[A/B].
        const unsigned int pageDimension = (regs->m2A_CHCTLB & 0x100u) ? 32u : 64u;
        const unsigned int patternSize = (regs->m38_PNCR & 0x8000u) ? 2u : 4u;
        const unsigned int pageSize = pageDimension * pageDimension * patternSize;
        const unsigned int mapOffsetA =
            ((regs->m3E_MPOFR >> 0) & 7u) << 6;
        const unsigned int mapOffsetB =
            ((regs->m3E_MPOFR >> 4) & 7u) << 6;
        const u16 packedA[8] = {
            regs->m50_MPABRA, regs->m52_MPCDRA,
            regs->m54_MPEFRA, regs->m56_MPGHRA,
            regs->m58_MPIJRA, regs->m5A_MPKLRA,
            regs->m5C_MPMNRA, regs->m5E_MPOPRA
        };
        const u16 packedB[8] = {
            regs->m60_MPABRB, regs->m62_MPCDRB,
            regs->m64_MPEFRB, regs->m66_MPGHRB,
            regs->m68_MPIJRB, regs->m6A_MPKLRB,
            regs->m6C_MPMNRB, regs->m6E_MPOPRB
        };
        for (unsigned int i = 0; i < 8; ++i) {
            state.planeA[i * 2 + 0] =
                (mapOffsetA + (packedA[i] & 0x3Fu)) * pageSize;
            state.planeA[i * 2 + 1] =
                (mapOffsetA + ((packedA[i] >> 8) & 0x3Fu)) * pageSize;
            state.planeB[i * 2 + 0] =
                (mapOffsetB + (packedB[i] & 0x3Fu)) * pageSize;
            state.planeB[i * 2 + 1] =
                (mapOffsetB + ((packedB[i] >> 8) & 0x3Fu)) * pageSize;
        }

        state.rpmd = regs->mB0_RPMD & 3u;
        // PLSZ packs NBG0/1/2/3/RBG0 plane sizes in successive 2-bit
        // fields. RBG0 is bits 9:8; the low bits belong to NBG0.
        state.plsz = (regs->m3A_PLSZ >> 8) & 3u;
        state.plszB = (regs->m3A_PLSZ >> 12) & 3u;
        state.screenOverA = (regs->m3A_PLSZ >> 10) & 3u;
        state.screenOverB = (regs->m3A_PLSZ >> 14) & 3u;
        state.overPatternA = regs->mB8_OVPNRA;
        state.overPatternB = regs->mBA_OVPNRB;
        state.bgon = regs->m20_BGON;
        state.ramctl = regs->mE_RAMCTL;
        // Bounded transition-only evidence for native composition. Camera
        // matrices/coefficients are intentionally excluded from this key.
        static unsigned compositeMode = ~0u;
        static unsigned compositeBg = ~0u;
        static unsigned compositePriority = ~0u;
        const unsigned priorityKey = regs->mFC_PRIR |
            (static_cast<unsigned>(regs->mF8_PRINA) << 16);
        if (compositeMode != static_cast<unsigned>(gGameStatus.m0_gameMode) ||
            compositeBg != state.bgon || compositePriority != priorityKey) {
            compositeMode = static_cast<unsigned>(gGameStatus.m0_gameMode);
            compositeBg = state.bgon;
            compositePriority = priorityKey;
            lagi::platform::logging::writef(
                "[SceneComposite] mode=%u BGON=%04X PRIR=%04X "
                "PRINA=%04X PRINB=%04X PRISA=%04X PRISB=%04X "
                "SPCTL=%04X RPMD=%u PLSZ=%04X OVPN=%04X,%04X "
                "mapA=%05X mapB=%05X\n",
                compositeMode, state.bgon, regs->mFC_PRIR,
                regs->mF8_PRINA, regs->mFA_PRINB, regs->mF0_PRISA,
                regs->mF2_PRISB, regs->mE0_SPCTL, state.rpmd,
                regs->m3A_PLSZ, state.overPatternA, state.overPatternB,
                state.planeA[0], state.planeB[0]);
        }
        state.chctlb = regs->m2A_CHCTLB;
        state.pncr = regs->m38_PNCR;
        state.craofb = regs->mE6_CRAOFB;
        state.ktctl = regs->mB4_KTCTL;
        state.ktaof = regs->mB6_KTAOF;
        state.wctlc = regs->mD4_WCTLC;
        state.wctld = regs->mD6_WCTLD;

        state.window0[0] = (regs->mC0_WPSX0 >> 1) & 0x1FF;
        state.window0[1] = regs->mC2_WPSY0 & 0x1FF;
        state.window0[2] = (regs->mC4_WPEX0 >> 1) & 0x1FF;
        state.window0[3] = regs->mC6_WPEY0 & 0x1FF;
        state.window1[0] = (regs->mC8_WPSX1 >> 1) & 0x1FF;
        state.window1[1] = regs->mCA_WPSY1 & 0x1FF;
        state.window1[2] = (regs->mCC_WPEX1 >> 1) & 0x1FF;
        state.window1[3] = regs->mCE_WPEY1 & 0x1FF;

        if (regs->mD8_LWTA0 & 0x80000000u) {
            state.lineWindowMask |= 1u;
            state.lineWindow0Address =
                ((regs->mD8_LWTA0 & 0x7FFFEu) << 1) & 0x7FFFFu;
        }
        if (regs->mDC_LWTA1 & 0x80000000u) {
            state.lineWindowMask |= 2u;
            state.lineWindow1Address =
                ((regs->mDC_LWTA1 & 0x7FFFEu) << 1) & 0x7FFFFu;
        }

        static bool loggedD5RbgBridge = false;
        if (d5NameSequenceActive && !loggedD5RbgBridge) {
            lagi::platform::logging::writef(
                "[D5RBGBridge] WCTLC=%04X WCTLD=%04X "
                "LWTA0=%08X LWTA1=%08X mask=%u "
                "addr0=%05X addr1=%05X "
                "W0=(%d,%d)-(%d,%d) W1=(%d,%d)-(%d,%d) "
                "RBGfmt CHCTLB=%04X PNCR=%04X CRAOFB=%04X PLSZ=%u\n",
                static_cast<unsigned int>(regs->mD4_WCTLC),
                static_cast<unsigned int>(regs->mD6_WCTLD),
                static_cast<unsigned int>(regs->mD8_LWTA0),
                static_cast<unsigned int>(regs->mDC_LWTA1),
                state.lineWindowMask,
                state.lineWindow0Address,
                state.lineWindow1Address,
                state.window0[0], state.window0[1],
                state.window0[2], state.window0[3],
                state.window1[0], state.window1[1],
                state.window1[2], state.window1[3],
                state.chctlb, state.pncr, state.craofb, state.plsz);

            const unsigned char* liveVram = getVdp2Vram(0);
            const unsigned int sampleY[] = {
                0u, 32u, 64u, 96u, 112u, 128u, 160u, 192u, 223u
            };
            if ((state.lineWindowMask & 2u) != 0u) {
                for (unsigned int si = 0;
                     si < sizeof(sampleY) / sizeof(sampleY[0]); ++si) {
                    const unsigned int y = sampleY[si];
                    const unsigned int addr =
                        (state.lineWindow1Address + y * 4u) & 0x7FFFFu;
                    const unsigned int xs =
                        static_cast<unsigned int>(liveVram[addr]) |
                        (static_cast<unsigned int>(
                            liveVram[(addr + 1u) & 0x7FFFFu]) << 8);
                    const unsigned int xe =
                        static_cast<unsigned int>(
                            liveVram[(addr + 2u) & 0x7FFFFu]) |
                        (static_cast<unsigned int>(
                            liveVram[(addr + 3u) & 0x7FFFFu]) << 8);
                    lagi::platform::logging::writef(
                        "[D5RBGBridge] LW1 y=%u raw=%04X..%04X "
                        "x=%u..%u\n",
                        y, xs, xe,
                        (xs >> 1) & 0x1FFu,
                        (xe >> 1) & 0x1FFu);
                }
            }
            loggedD5RbgBridge = true;
        }

        const auto& paramA =
            gCoefficientTables[0][vdp2Controls.m0_doubleBufferIndex];
        const auto& paramB =
            gCoefficientTables[1][vdp2Controls.m0_doubleBufferIndex];
        build_rbg0_gpu_parameter(
            paramA, state.transformA, state.coefficientA);
        build_rbg0_gpu_parameter(
            paramB, state.transformB, state.coefficientB);
        state.fixedCoefficientA = lagi::captureRbgFixedCoefficient(
            static_cast<u32>(paramA.m54), static_cast<u32>(paramA.m58),
            static_cast<u32>(paramA.m5C));
        state.fixedCoefficientB = lagi::captureRbgFixedCoefficient(
            static_cast<u32>(paramB.m54), static_cast<u32>(paramB.m58),
            static_cast<u32>(paramB.m5C));

        static bool loggedD5RbgParameterB = false;
        if (d5NameSequenceActive && !loggedD5RbgParameterB) {
            lagi::platform::logging::writef(
                "[D5RBGPlanes] A=%05X,%05X,%05X,%05X "
                "B=%05X,%05X,%05X,%05X\n",
                state.planeA[0], state.planeA[1],
                state.planeA[2], state.planeA[3],
                state.planeB[0], state.planeB[1],
                state.planeB[2], state.planeB[3]);

            lagi::platform::logging::writef(
                "[D5RBGXformA] T0=%f,%f,%f,%f T1=%f,%f,%f,%f "
                "K=%f,%f,%f\n",
                state.transformA[0], state.transformA[1],
                state.transformA[2], state.transformA[3],
                state.transformA[4], state.transformA[5],
                state.transformA[6], state.transformA[7],
                state.coefficientA[0], state.coefficientA[1],
                state.coefficientA[2]);
            lagi::platform::logging::writef(
                "[D5RBGXformB] T0=%f,%f,%f,%f T1=%f,%f,%f,%f "
                "K=%f,%f,%f\n",
                state.transformB[0], state.transformB[1],
                state.transformB[2], state.transformB[3],
                state.transformB[4], state.transformB[5],
                state.transformB[6], state.transformB[7],
                state.coefficientB[0], state.coefficientB[1],
                state.coefficientB[2]);

            const unsigned char* liveVram = getVdp2Vram(0);
            const unsigned int coefficientSizeB =
                (state.ktctl & 0x200u) ? 2u : 4u;
            const unsigned int coefficientBaseB =
                ((state.ktaof >> 8) & 0x7u) *
                coefficientSizeB * 0x10000u;

            const unsigned int ys[] = {112u, 128u, 160u, 192u, 223u};
            const unsigned int xs[] = {0u, 176u, 351u};

            for (unsigned int yi = 0;
                 yi < sizeof(ys) / sizeof(ys[0]); ++yi) {
                for (unsigned int xi = 0;
                     xi < sizeof(xs) / sizeof(xs[0]); ++xi) {
                    const unsigned int y = ys[yi];
                    const unsigned int x = xs[xi];

                    const std::uint32_t accum =
                        static_cast<std::uint32_t>(paramB.m54) +
                        static_cast<std::uint32_t>(paramB.m58) * y +
                        static_cast<std::uint32_t>(paramB.m5C) * x;
                    const unsigned int index = accum >> 16;
                    const unsigned int addr =
                        (coefficientBaseB +
                         index * coefficientSizeB) & 0x7FFFFu;

                    const std::uint32_t raw =
                        static_cast<std::uint32_t>(liveVram[addr]) |
                        (static_cast<std::uint32_t>(
                            liveVram[(addr + 1u) & 0x7FFFFu]) << 8) |
                        (static_cast<std::uint32_t>(
                            liveVram[(addr + 2u) & 0x7FFFFu]) << 16) |
                        (static_cast<std::uint32_t>(
                            liveVram[(addr + 3u) & 0x7FFFFu]) << 24);

                    std::int32_t k =
                        static_cast<std::int32_t>(raw & 0x00FFFFFFu);
                    if ((k & 0x00800000) != 0)
                        k |= static_cast<std::int32_t>(0xFF000000u);

                    lagi::platform::logging::writef(
                        "[D5RBGCoeffB] xy=%u,%u accum=%08X "
                        "idx=%04X addr=%05X raw=%08X k=%f\n",
                        x, y, accum, index, addr, raw,
                        static_cast<float>(k) / 65536.0f);

                    const unsigned int noOffsetAddr =
                        (index * coefficientSizeB) & 0x7FFFFu;
                    const std::uint32_t rawNoOffset =
                        static_cast<std::uint32_t>(
                            liveVram[noOffsetAddr]) |
                        (static_cast<std::uint32_t>(
                            liveVram[(noOffsetAddr + 1u) & 0x7FFFFu]) << 8) |
                        (static_cast<std::uint32_t>(
                            liveVram[(noOffsetAddr + 2u) & 0x7FFFFu]) << 16) |
                        (static_cast<std::uint32_t>(
                            liveVram[(noOffsetAddr + 3u) & 0x7FFFFu]) << 24);
                    std::int32_t kNoOffset =
                        static_cast<std::int32_t>(
                            rawNoOffset & 0x00FFFFFFu);
                    if ((kNoOffset & 0x00800000) != 0)
                        kNoOffset |=
                            static_cast<std::int32_t>(0xFF000000u);
                    lagi::platform::logging::writef(
                        "[D5RBGCoeffB0] xy=%u,%u addr=%05X "
                        "raw=%08X k=%f\n",
                        x, y, noOffsetAddr, rawNoOffset,
                        static_cast<float>(kNoOffset) / 65536.0f);
                }
            }

            // Compare Azel's exact signed 16.16 coordinate pipeline
            // against the float form sent to Neptune at representative B
            // pixels. This isolates transform precision/order from tile
            // decoding and window selection.
            auto truncFPDiag = [](s32 v) -> s32 {
                return v & static_cast<s32>(0xFFFFFFC0u);
            };
            auto signExt14fpDiag = [](s16 v) -> s32 {
                s32 x = static_cast<s32>(v) & 0x3FFF;
                if (x & 0x2000)
                    x |= static_cast<s32>(0xFFFFC000u);
                return x << 16;
            };
            auto truncMxDiag = [](s32 v) -> s32 {
                return (v & 0x3FFFFFC0) |
                    ((v & 0x20000000) ?
                        static_cast<s32>(0xE0000000u) : 0);
            };
            auto fpMulDiag = [](s32 a, s32 b) -> s32 {
                return static_cast<s32>(
                    (static_cast<long long>(a) *
                     static_cast<long long>(b)) >> 16);
            };

            const s32 A_Bd = truncFPDiag(paramB.m1C);
            const s32 B_Bd = truncFPDiag(paramB.m20);
            const s32 C_Bd = truncFPDiag(paramB.m24);
            const s32 D_Bd = truncFPDiag(paramB.m28);
            const s32 E_Bd = truncFPDiag(paramB.m2C);
            const s32 F_Bd = truncFPDiag(paramB.m30);
            const s32 Px_Bd = signExt14fpDiag(paramB.m34);
            const s32 Py_Bd = signExt14fpDiag(paramB.m36);
            const s32 Pz_Bd = signExt14fpDiag(paramB.m38);
            const s32 Cx_Bd = signExt14fpDiag(paramB.m3C);
            const s32 Cy_Bd = signExt14fpDiag(paramB.m3E);
            const s32 Cz_Bd = signExt14fpDiag(paramB.m40);
            const s32 Xp_Bd =
                fpMulDiag(A_Bd, Px_Bd - Cx_Bd) +
                fpMulDiag(B_Bd, Py_Bd - Cy_Bd) +
                fpMulDiag(C_Bd, Pz_Bd - Cz_Bd) +
                Cx_Bd + truncMxDiag(paramB.m44);
            const s32 Yp_Bd =
                fpMulDiag(D_Bd, Px_Bd - Cx_Bd) +
                fpMulDiag(E_Bd, Py_Bd - Cy_Bd) +
                fpMulDiag(F_Bd, Pz_Bd - Cz_Bd) +
                Cy_Bd + truncMxDiag(paramB.m48);
            const s32 baseXmul_Bd =
                truncFPDiag(paramB.m0) - Px_Bd;
            const s32 baseYmul_Bd =
                truncFPDiag(paramB.m4) - Py_Bd;
            const s32 zrel_Bd =
                truncFPDiag(paramB.m8_Zst) - Pz_Bd;
            const s32 Cval_Bd = fpMulDiag(C_Bd, zrel_Bd);
            const s32 Fval_Bd = fpMulDiag(F_Bd, zrel_Bd);
            const s32 dX_Bd =
                fpMulDiag(A_Bd, truncFPDiag(paramB.m14)) +
                fpMulDiag(B_Bd, truncFPDiag(paramB.m18));
            const s32 dY_Bd =
                fpMulDiag(D_Bd, truncFPDiag(paramB.m14)) +
                fpMulDiag(E_Bd, truncFPDiag(paramB.m18));
            const s32 dXst_Bd = truncFPDiag(paramB.mC);
            const s32 dYst_Bd = truncFPDiag(paramB.m10);
            const s32 dKAst_Bd = truncFPDiag(paramB.m58);
            const s32 dKAx_Bd = truncFPDiag(paramB.m5C);
            const s32 KAst_Bd = truncFPDiag(paramB.m54);

            const unsigned int testYs[] = {112u, 128u, 160u, 192u, 223u};
            const unsigned int testXs[] = {0u, 176u, 351u};
            for (unsigned int yi = 0;
                 yi < sizeof(testYs) / sizeof(testYs[0]); ++yi) {
                const unsigned int y = testYs[yi];
                const s32 xmulLine =
                    baseXmul_Bd + static_cast<s32>(
                        static_cast<std::int64_t>(dXst_Bd) * y);
                const s32 ymulLine =
                    baseYmul_Bd + static_cast<s32>(
                        static_cast<std::int64_t>(dYst_Bd) * y);
                const s32 Xsp =
                    fpMulDiag(A_Bd, xmulLine) +
                    fpMulDiag(B_Bd, ymulLine) + Cval_Bd;
                const s32 Ysp =
                    fpMulDiag(D_Bd, xmulLine) +
                    fpMulDiag(E_Bd, ymulLine) + Fval_Bd;

                for (unsigned int xi = 0;
                     xi < sizeof(testXs) / sizeof(testXs[0]); ++xi) {
                    const unsigned int x = testXs[xi];

                    const std::uint32_t accum =
                        static_cast<std::uint32_t>(KAst_Bd) +
                        static_cast<std::uint32_t>(dKAst_Bd) * y +
                        static_cast<std::uint32_t>(dKAx_Bd) * x;
                    const unsigned int coeffIndex = accum >> 16;
                    const unsigned int coeffAddr =
                        (coeffIndex * 4u) & 0x7FFFFu;
                    const std::uint32_t rawCoeff =
                        static_cast<std::uint32_t>(
                            liveVram[coeffAddr]) |
                        (static_cast<std::uint32_t>(
                            liveVram[(coeffAddr + 1u) & 0x7FFFFu]) << 8) |
                        (static_cast<std::uint32_t>(
                            liveVram[(coeffAddr + 2u) & 0x7FFFFu]) << 16) |
                        (static_cast<std::uint32_t>(
                            liveVram[(coeffAddr + 3u) & 0x7FFFFu]) << 24);
                    s32 kx =
                        static_cast<s32>(rawCoeff & 0x00FFFFFFu);
                    if (kx & 0x00800000)
                        kx |= static_cast<s32>(0xFF000000u);

                    const s32 XspPixel =
                        Xsp + fpMulDiag(
                            dX_Bd, static_cast<s32>(x << 16));
                    const s32 YspPixel =
                        Ysp + fpMulDiag(
                            dY_Bd, static_cast<s32>(x << 16));
                    const s32 rawX =
                        fpMulDiag(kx, XspPixel) + Xp_Bd;
                    const s32 rawY =
                        fpMulDiag(kx, YspPixel) + Yp_Bd;
                    const int exactX = (rawX >> 16) & 0x7FF;
                    const int exactY = (rawY >> 16) & 0x7FF;

                    const float kf =
                        static_cast<float>(kx) / 65536.0f;
                    const float floatRotX =
                        state.transformB[0] +
                        state.transformB[4] * static_cast<float>(y) +
                        state.transformB[2] * static_cast<float>(x);
                    const float floatRotY =
                        state.transformB[1] +
                        state.transformB[5] * static_cast<float>(y) +
                        state.transformB[3] * static_cast<float>(x);
                    const float floatMapX =
                        kf * floatRotX + state.transformB[6];
                    const float floatMapY =
                        kf * floatRotY + state.transformB[7];
                    int approxX =
                        static_cast<int>(std::floor(floatMapX)) & 0x7FF;
                    int approxY =
                        static_cast<int>(std::floor(floatMapY)) & 0x7FF;

                    lagi::platform::logging::writef(
                        "[D5RBGCoordB] xy=%u,%u idx=%04X k=%f "
                        "exact=%d,%d float=%d,%d delta=%d,%d\n",
                        x, y, coeffIndex,
                        static_cast<float>(kx) / 65536.0f,
                        exactX, exactY,
                        approxX, approxY,
                        approxX - exactX,
                        approxY - exactY);

                    // Mirror sampleTileAtCoordinate() for this D5 format:
                    // CHSZ=1, CHCN=1, PNB=1, CNSM=0, SCN=8,
                    // PLSZ=0, mapwh=4, plane base 0x60000.
                    const unsigned int sampleX =
                        static_cast<unsigned int>(exactX) & 0x7FFu;
                    const unsigned int sampleY =
                        static_cast<unsigned int>(exactY) & 0x7FFu;
                    const unsigned int planeX = sampleX / 512u;
                    const unsigned int planeY = sampleY / 512u;
                    const unsigned int inPlaneX = sampleX % 512u;
                    const unsigned int inPlaneY = sampleY % 512u;
                    const unsigned int patternX = inPlaneX / 16u;
                    const unsigned int patternY = inPlaneY / 16u;
                    const unsigned int dotX = inPlaneX % 16u;
                    const unsigned int dotY = inPlaneY % 16u;
                    const unsigned int planeNumber =
                        planeY * 4u + planeX;
                    const unsigned int planeBase =
                        state.planeB[planeNumber & 15u];
                    const unsigned int patternAddr =
                        (planeBase +
                         (patternY * 32u + patternX) * 2u) & 0x7FFFFu;
                    const unsigned int patternName =
                        (static_cast<unsigned int>(liveVram[patternAddr]) << 8) |
                        static_cast<unsigned int>(
                            liveVram[(patternAddr + 1u) & 0x7FFFFu]);
                    const unsigned int flip =
                        (patternName >> 10) & 3u;
                    const unsigned int charNumber =
                        ((patternName & 0x3FFu) << 2) |
                        (8u & 3u) |
                        ((8u & 0x1Cu) << 10);
                    unsigned int sx = dotX;
                    unsigned int sy = dotY;
                    if (flip != 0u) {
                        sy &= 15u;
                        if (flip & 2u) {
                            if ((sy & 8u) == 0u)
                                sy = 7u - sy + 16u;
                            else
                                sy = 15u - sy;
                        } else if (sy & 8u) {
                            sy += 8u;
                        }

                        if (flip & 1u) {
                            if ((sx & 8u) == 0u)
                                sy += 8u;
                            sx &= 7u;
                            sx = 7u - sx;
                        } else if (sx & 8u) {
                            sy += 8u;
                            sx &= 7u;
                        } else {
                            sx &= 7u;
                        }
                    } else {
                        sy &= 15u;
                        if (sy & 8u)
                            sy += 8u;
                        if (sx & 8u)
                            sy += 8u;
                        sx &= 7u;
                    }
                    const unsigned int charAddr =
                        (charNumber * 0x20u + sy * 8u + sx) & 0x7FFFFu;
                    const unsigned int dotColor = liveVram[charAddr];
                    const unsigned int paladdr =
                        (patternName & 0x7000u) >> 4;
                    const unsigned int paletteEntry =
                        paladdr | dotColor;
                    const unsigned int cramAddr =
                        0x80000u + (paletteEntry * 2u);
                    const unsigned int cramOffset =
                        cramAddr - 0x80000u;
                    const unsigned char* liveCram =
                        getVdp2Cram(0);
                    const unsigned int color =
                        (static_cast<unsigned int>(
                            liveCram[cramOffset & 0xFFFu]) << 8) |
                        static_cast<unsigned int>(
                            liveCram[(cramOffset + 1u) & 0xFFFu]);

                    lagi::platform::logging::writef(
                        "[D5RBGSampleB] xy=%u,%u map=%u,%u plane=%u "
                        "paddr=%05X pname=%04X flip=%u char=%u "
                        "caddr=%05X dot=%02X pal=%03X color=%04X\n",
                        x, y, sampleX, sampleY, planeNumber,
                        patternAddr, patternName, flip, charNumber,
                        charAddr, dotColor, paletteEntry, color);
                }
            }

            loggedD5RbgParameterB = true;
        }

        if (d5NameSequenceActive)
            lagi::platform::renderer::frontend_set_rbg0_state(state);
        else {
            unsigned incrementalScope=0;
#if LAGI_VDP2_INCREMENTAL_COMPARE
            // Admission only for the hardware-exercised battle producers.
            // This is an opt-in performance experiment, not a claim that
            // other native tasks or all mutable pointer writers are covered.
            if(gGameStatus.m0_gameMode==4 && gBattleManager &&
               !battleCoverActive && !retainBattleLoadingScene && !saveMenuActive &&
               gBattleManager->m10_battleOverlay &&
               gBattleManager->m10_battleOverlay->m4_battleEngine &&
               gBattleManager->m10_battleOverlay->m1C_envTask)
                incrementalScope=lagi::vdp2_dirty::battleScope(4,
                    gBattleManager->m2_currentBattleOverlayId,
                    gBattleManager->m6_subBattleId,true);
#endif
            lagi::platform::renderer::presentation_set_vdp2_background(
                state, getVdp2Vram(0), getVdp2Cram(0),
                (regs->m20_BGON & 0x10u) != 0u &&
                (regs->mFC_PRIR & 7u) != 0u,incrementalScope,frameIndex);
        }
    }

    if (titleActive || d5NameSequenceActive) {
        // Layout 0 = title. Layout 2 = complete FLD_D5 name-entry sequence.
        // Bit 0 of flags is Azel's native NBG0 keyboard visibility.
        lagi::platform::renderer::frontend_present_vdp2(
            getVdp2Vram(0),
            getVdp2Cram(0),
            d5NameSequenceActive ? 2u : 0u,
            nameKeyboardVisible
                ? (vdp2Controls.m20_registers[0].m70_SCXN0 >> 16)
                : 0,
            nameKeyboardVisible
                ? (vdp2Controls.m20_registers[0].m74_SCYN0 >> 16)
                : 0,
            nameKeyboardVisible ? 1u : 0u,
            static_cast<unsigned int>(
                vdp2Controls.m20_registers[0].m0_TVMD));
    } else if (gGameStatus.m0_gameMode == 0 &&
               fileInfoStruct.mC_gfsHandle == nullptr) {
        // The native movie task closes its stream at the start of the exit
        // fade. Re-submit the retained final frame only while the movie-mode
        // state machine still owns presentation.
        lagi::platform::renderer::movie_republish_frame();
    } else if (nativeTransitionFrame || lagi::native_scene_mode(gGameStatus.m0_gameMode)) {
        // The frame that *enters* a native scene began as a movie/module-manager
        // frame and therefore did not acquire the scene producer slot. Release
        // the retained movie immediately, but publish only on a frame that
        // began in a supported native scene mode.
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceMovieClearStart=sceKernelGetProcessTimeWide();
#endif
        lagi::platform::renderer::movie_clear_frame();
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    traceMovieClearEnd=sceKernelGetProcessTimeWide();
#endif
        if (nativeSceneFrame) {
            lagi::platform::renderer::presentation_profile_field_phase(
                nativeTransitionFrame || gGameStatus.m0_gameMode == -1,
                battleCoverActive, pauseEngine[2] != 0,
                !g_fadeControls.m0_fade0.m20_stopped ||
                !g_fadeControls.m24_fade1.m20_stopped);
            // All scene adapters write staging state. Acquire the render slot
            // only at the publish boundary so a scene->movie/module transition
            // inside runTasks() cannot deadlock against movie presentation.
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
            traceSlotStart=sceKernelGetProcessTimeWide();
#endif
            lagi::platform::renderer::presentation_wait_frame_slot();
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
            traceSlotEnd=sceKernelGetProcessTimeWide();
#endif
            lagi::azel_bridge::publish_frame(retainBattleLoadingScene);
            lagi::NativeVdp1Control frameControl{};
#if LAGI_BATTLE_BUILD_EXECUTE_A3
            if(!retainBattleLoadingScene && gGameStatus.m0_gameMode!=-1)
                frameControl=lagiCaptureNativeVdp1Control();
#endif
            lagi::platform::renderer::presentation_set_native_vdp1_control(frameControl);
            lagi::platform::renderer::presentation_publish_frame();
#if LAGI_BATTLE_POSITION_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
            traceBattlePosition(retainBattleLoadingScene);
#endif
#if LAGI_BATTLE_BUILD_EXECUTE_A3
            // The effect belongs to THIS pose. Wait for its receipt only
            // after releasing the producer slot; normal frames stay pipelined.
            if(frameControl.request) {
#if LAGI_BATTLE_VFX_TRACE
                traceControl=frameControl;
                tracePublishEnd=sceKernelGetProcessTimeWide();
#endif
                const auto receipt=lagi::platform::renderer::presentation_wait_vdp1_retention_receipt(frameControl);
                lagiCompleteNativeVdp1Retention(receipt);
#if LAGI_BATTLE_VFX_TRACE
                traceReceipt=receipt;traceReceiptEnd=sceKernelGetProcessTimeWide();
#endif
            }
#endif

            static unsigned int sceneHeartbeat = 0;
            if ((sceneHeartbeat++ % 60u) == 0u) {
                lagi::platform::logging::writef(
                    "[AzelScene] mode=%d heartbeat tasks=%d submissions=%u\n",
                    static_cast<int>(gGameStatus.m0_gameMode),
                    numActiveTask,
                    static_cast<unsigned int>(
                        lagi::azel_bridge::published_submissions().size()));
            }
        }
    } else if (gGameStatus.m0_gameMode == 5 && lagi::change::current &&
               !graphicEngineStatus.m40AC.m0_menuId) {
        lagi::platform::renderer::present_still(lagi::change::current->data(),
            lagi::change::width, lagi::change::height);
    } else if (saveMenuActive) {
        // Continue (mode 9) has no 3D scene owner, but the native save task
        // still emits complete VDP2/VDP1 state and therefore owns a frame.
        lagi::platform::renderer::movie_clear_frame();
        lagi::platform::renderer::presentation_wait_frame_slot();
        lagi::azel_bridge::publish_frame();
        lagi::platform::renderer::presentation_set_native_vdp1_control({});
        lagi::platform::renderer::presentation_publish_frame();
    } else if (gGameStatus.m0_gameMode != 0) {
        // Other native gameplay modes are not yet presented by Neptune.
        lagi::platform::renderer::movie_clear_frame();
    }

    // Upstream PDS.cpp services the sound interrupt side after the host frame
    // is presented. Keep that split here so the emulated 68000/SCSP command
    // handshake advances with the same frame lifecycle.
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    const auto traceSoundStart=sceKernelGetProcessTimeWide();
#endif
    updateSoundInterrupt();
#if LAGI_BATTLE_VFX_TRACE && LAGI_BATTLE_BUILD_EXECUTE_A3
    if(traceControl.request && (traceControl.request<=8u || traceControl.request%16u==0u || !traceReceipt.accepted)) {
        const auto end=sceKernelGetProcessTimeWide();
        platform::logging::writef("[BattleVfxProducer] frame=%llu request=%llu receipt=%u "
            "startUs=%llu taskStartUs=%llu tasksEndUs=%llu slotStartUs=%llu slotEndUs=%llu "
            "publishEndUs=%llu receiptEndUs=%llu soundStartUs=%llu endUs=%llu\n",
            static_cast<unsigned long long>(traceReceipt.publication),
            static_cast<unsigned long long>(traceControl.request),unsigned(traceReceipt.accepted),
            static_cast<unsigned long long>(traceFrameStart),
            static_cast<unsigned long long>(taskFrameStartUs),static_cast<unsigned long long>(traceTasksEnd),
            static_cast<unsigned long long>(traceSlotStart),static_cast<unsigned long long>(traceSlotEnd),
            static_cast<unsigned long long>(tracePublishEnd),static_cast<unsigned long long>(traceReceiptEnd),
            static_cast<unsigned long long>(traceSoundStart),static_cast<unsigned long long>(end));
        const auto us=[](std::uint64_t a,std::uint64_t b)->unsigned {
            return a && b>=a?static_cast<unsigned>(b-a):0u;
        };
        platform::logging::writef("[BattleVfxPrep] frame=%llu request=%llu "
            "preCapture=%u vdp1Capture=%u sceneBridge=%u preSound=%u soundUpdate=%u "
            "vdp2Update=%u lastUpdate=%u staging=%u movieClear=%u postClear=%u total=%u\n",
            static_cast<unsigned long long>(traceReceipt.publication),
            static_cast<unsigned long long>(traceControl.request),
            us(traceTasksEnd,traceCaptureStart),us(traceCaptureStart,traceCaptureEnd),
            us(traceCaptureEnd,traceSceneEnd),us(traceSceneEnd,traceSoundUpdateStart),
            us(traceSoundUpdateStart,traceSoundUpdateEnd),us(traceSoundUpdateEnd,traceVdp2End),
            us(traceVdp2End,traceLastUpdateEnd),us(traceLastUpdateEnd,traceMovieClearStart),
            us(traceMovieClearStart,traceMovieClearEnd),us(traceMovieClearEnd,traceSlotStart),
            us(traceTasksEnd,traceSlotStart));
#if LAGI_VDP2_STAGING_TRACE
        lagi::platform::renderer::presentation_vdp2_staging_trace_report(traceReceipt.publication,traceControl.request);
#endif
    }
#endif

    ++startupFrame;
}

} // namespace lagi::azel

void lagiMarkFieldRadarCommands(const void* begin, const void* end)
{
    // Radar task and LCS task emit separate ranges in the same frame.
    // Accumulate ownership by command slot; never overwrite the earlier range.
    const auto base = reinterpret_cast<std::uintptr_t>(mainContextVdp1[0].data());
    const auto first = reinterpret_cast<std::uintptr_t>(begin);
    const auto last = reinterpret_cast<std::uintptr_t>(end);
    const auto limit = base + mainContextVdp1[0].size() * sizeof(s_vdp1Command);
    if (first < base || last < first || last > limit ||
        (first - base) % sizeof(s_vdp1Command) ||
        (last - base) % sizeof(s_vdp1Command)) return;
    for (auto i = (first - base) / sizeof(s_vdp1Command);
         i < (last - base) / sizeof(s_vdp1Command) && i < lagi::azel::radarCommandOwned.size(); ++i)
        lagi::azel::radarCommandOwned[i] = true;
}

void lagiMarkBattleHudExtension(const void* command, unsigned kind)
{
    if(kind<1 || kind>2)return;
    const auto base=reinterpret_cast<std::uintptr_t>(mainContextVdp1[0].data());
    const auto address=reinterpret_cast<std::uintptr_t>(command);
    const auto limit=base+mainContextVdp1[0].size()*sizeof(s_vdp1Command);
    if(address<base || address>=limit || (address-base)%sizeof(s_vdp1Command))return;
    const auto index=(address-base)/sizeof(s_vdp1Command);
    if(index<lagi::azel::battleHudExtensionOwned.size())
        lagi::azel::battleHudExtensionOwned[index]=static_cast<std::uint8_t>(kind);
}

void lagiAnchorVdp1CommandLeft(const void* command, s16 nativeLeft)
{
    const auto base=reinterpret_cast<std::uintptr_t>(mainContextVdp1[0].data());
    const auto address=reinterpret_cast<std::uintptr_t>(command);
    const auto limit=base+mainContextVdp1[0].size()*sizeof(s_vdp1Command);
    if(address<base || address>=limit || (address-base)%sizeof(s_vdp1Command))return;
    const auto index=(address-base)/sizeof(s_vdp1Command);
    if(index>=lagi::azel::leftEdgeCommandOwned.size())return;
    lagi::azel::leftEdgeCommandOwned[index]=true;
    lagi::azel::leftEdgeCommandOrigin[index]=nativeLeft;
}

void lagiRecordVdp1WorldDepth(const void* command, const float viewZ[4])
{
    const auto base = reinterpret_cast<std::uintptr_t>(mainContextVdp1[0].data());
    const auto address = reinterpret_cast<std::uintptr_t>(command);
    const auto limit = base + mainContextVdp1[0].size() * sizeof(s_vdp1Command);
    if (address < base || address >= limit || (address - base) % sizeof(s_vdp1Command)) return;
    const auto index = (address - base) / sizeof(s_vdp1Command);
    if (index >= lagi::azel::worldCommandDepthValid.size()) return;
    std::copy(viewZ, viewZ + 4, lagi::azel::worldCommandViewZ[index].begin());
    lagi::azel::worldCommandDepthValid[index] = true;
}
