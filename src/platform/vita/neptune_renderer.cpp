#include "lagi/platform.h"
#include "lagi/native_clear_schedule.h"
#include "lagi/vdp2_text_banks.h"
#if LAGI_VDP2_NEON_BLOCK_COMPARE
#include "lagi/vdp2_block_equal.h"
#endif
#include "lagi/vdp2_dirty_audit.h"
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
#include "lagi/vdp2_snapshot_copy.h"
#endif
#include "lagi/vdp1_priority_coverage.h"
#include "lagi/vdp1_surface_priority_audit.h"
#include "lagi/ui_lut_palette.h"
#include "lagi/ui_texture_cache_index.h"
#include "lagi/vdp1_color_calculation.h"
#include "lagi/rbg_format.h"
#include "lagi/saturn_presentation.h"
#include "lagi/rbg_decoded_page.h"
#if LAGI_NATIVE_RBG_RESOLVE_REUSE
#include "lagi/native_rbg_resolve_reuse.h"
#endif
#include "lagi/native_scene_mode.h"
#include "lagi/native_vdp1_sprite_slots.h"
#if LAGI_WORLD_SPRITE_TRACE
#include "lagi/world_sprite_coverage.h"
#endif
#include "lagi/native_vdp1_render_history.h"
#if LAGI_VDP1_RETAIN_COLOR_PROBE
#include "lagi/vdp1_retain_color_probe.h"
#endif
#include "neptune/subdivision_topology.h"
#include "neptune/subdivision_streams.h"
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
#include "neptune/geometry_submission_epoch.h"
#include "neptune/resident_geometry_cache.h"
#endif
#if NEPTUNE_GEOMETRY_ARENA_PROBE
#include "neptune/geometry_arena.h"
#include <optional>
#include <list>
#include <iterator>
#endif
#if NEPTUNE_GEOMETRY_OBSERVE
#include "neptune/geometry_resource_key.h"
#endif
#if LAGI_FIELD_SUBDIV_CACHE
#include "lagi/field_subdivision_cache.h"
#endif
#if LAGI_FIELD_PLACEMENT_CACHE
#include "lagi/field_placement_cache.h"
#endif
#if LAGI_FIELD_CACHE_TRACE
#include "lagi/field_cache_history.h"
#endif
#if LAGI_FIELD_MOTION_TRACE
#include "lagi/motion_cadence.h"
#endif
#include "lagi/frontend_font.h"
#include "lagi/battle_hud_extensions.h"
#if LAGI_BATTLE_HUD_EXTENSIONS
#include "lagi_battle_hud_art.h"
#endif
#include "lagi/menu_backing_cache.h"
#ifndef LAGI_MENU_BACKING_CACHE
#define LAGI_MENU_BACKING_CACHE 0
#endif

unsigned char* getVdp1Pointer(unsigned int EA);
#include "lagi/debug_mesh.h"
#include "lagi/ui_edge_anchor.h"
#include "lagi/shared_color_offset.h"
#include "lagi/nbg0_line_rows.h"
#include "lagi/vdp1_renderer.h"
#include "lagi/lagi_town_runtime.h"
#include "lagi/lagi_render_bridge.h"
#include "lagi/lagi_point_light.h"
#include "lagi/lagi_corner_point_light.h"
#if LAGI_NATIVE_POINT_RANGE_REJECT
#include "lagi/native_point_corner_exact.h"
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
#include "lagi/native_gpu_lighting.h"
#if LAGI_NATIVE_GPU_LIGHTING_AB
#include "lagi/native_gpu_lighting_ab.h"
#endif
#endif
#endif
#if LAGI_NATIVE_FRAME_CORNER_CACHE
#include "lagi/native_frame_corner_cache.h"
#if LAGI_NATIVE_INDEXED_LIGHTING_AUDIT
#include "lagi/native_indexed_lighting.h"
#endif
#endif
#if LAGI_NATIVE_PRIMARY_CORNER_CACHE
#include "lagi/native_primary_corner_cache.h"
#endif
#include "lagi/lagi_screen_depth.h"
#include "lagi/lagi_projection_offset.h"
#include "lagi/lagi_vdp1_quad_geometry.h"
#include "lagi/lagi_live_model_adapter.h"
#include "neptune_texture_pool.h"
#include "neptune_texture_pixels.h"
#include "neptune_texture_dependencies.h"

#include <psp2/display.h>
#include <psp2/gxm.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr/thread.h>
#include <psp2/kernel/threadmgr/semaphore.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <cmath>
#include <limits>
#include <optional>
#include <unordered_set>
#include <unordered_map>
#include <atomic>
#include <utility>
#include <vector>

#ifndef NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
#define NEPTUNE_RESIDENT_PARTIAL_CERTIFIED 0
#endif
#ifndef LAGI_NATIVE_BILLBOARD_BASIS_REUSE
#define LAGI_NATIVE_BILLBOARD_BASIS_REUSE 0
#endif
#ifndef LAGI_NATIVE_POINT_VIEW_REUSE
#define LAGI_NATIVE_POINT_VIEW_REUSE 0
#endif
#ifndef NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT
#define NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT 0
#endif
#ifndef LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE
#define LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE 0
#endif
#ifndef LAGI_NEPTUNE_OPTIMIZED
#define LAGI_NEPTUNE_OPTIMIZED 0
#endif
#ifndef LAGI_VDP2_SPRITE_COMPOSITE
#define LAGI_VDP2_SPRITE_COMPOSITE 0
#endif
#ifndef LAGI_GPU_PASS_TIMING
#define LAGI_GPU_PASS_TIMING 0
#endif
#ifndef LAGI_BATTLE_VFX_TRACE
#define LAGI_BATTLE_VFX_TRACE 0
#endif
#ifndef LAGI_VDP1_REPLAY_SKIP_CLEAR
#define LAGI_VDP1_REPLAY_SKIP_CLEAR 0
#endif
#ifndef LAGI_RBG_DECODED_PAGES
#define LAGI_RBG_DECODED_PAGES 0
#endif
#ifndef LAGI_RBG_COEFFICIENT_ROWS
#define LAGI_RBG_COEFFICIENT_ROWS 0
#endif
#ifndef LAGI_RBG_LINE_COLOR_NATIVE_MAP
#define LAGI_RBG_LINE_COLOR_NATIVE_MAP 0
#endif
#ifndef LAGI_RBG_LINE_ROW_COMPOSITE
#define LAGI_RBG_LINE_ROW_COMPOSITE 0
#endif
#include "lagi/native_ground_effect.h"
#ifndef LAGI_NATIVE_OCCLUSION_AUDIT
#define LAGI_NATIVE_OCCLUSION_AUDIT 0
#endif
#ifndef LAGI_NATIVE_OCCLUSION_FAST_AUDIT
#define LAGI_NATIVE_OCCLUSION_FAST_AUDIT 0
#endif
#ifndef LAGI_NATIVE_OCCLUSION_WINDING
#define LAGI_NATIVE_OCCLUSION_WINDING 0
#endif
#if LAGI_NATIVE_OCCLUSION_AUDIT
#include "neptune/occlusion_audit_grid.h"
#if LAGI_NATIVE_COARSE_AUDIT
#include "neptune/coarse_occlusion.h"
#endif
#endif
#if LAGI_NATIVE_ORDERED_RANGE_INDEX
#include "lagi/native_ordered_range_index.h"
#endif
#if LAGI_NATIVE_SHADOW_TRACE
#include "lagi/native_draw_audit.h"
#endif
#ifndef LAGI_GROUND_EFFECT_DEPTH_BIAS
#define LAGI_GROUND_EFFECT_DEPTH_BIAS 0
#endif
#ifndef LAGI_RBG_SIMPLE_ADD_COMPOSITE
#define LAGI_RBG_SIMPLE_ADD_COMPOSITE 0
#endif
#include "lagi/rbg_line_color_native_map.h"
#include "lagi/rbg_coefficient_rows.h"
#if LAGI_GROUND_PROJECTION_TRACE
#include "lagi/ground_projection_audit.h"
#endif
#include "lagi/rbg_window_spans.h"

// Diagnostic samples drain at scene boundaries. These are CPU wall/wait
// intervals, not GPU timestamp queries or normal overlapping frame timings.
static bool g_gpuPassSample=false;
static unsigned g_gpuPassWorldWaitUs=0;
static std::uint64_t g_gpuPassFinalStartUs=0;

#if LAGI_NATIVE_POINT_NEON_ROTATE || LAGI_NATIVE_NEON_SHADE_GRID
namespace lagi {
unsigned native_neon_candidate_probe();
extern bool g_nativeNeonShadeGridReady;
bool native_neon_shade_grid(const float corner[4][3],
    float r[9],float g[9],float b[9]);
}
#endif
namespace lagi::platform::renderer {

extern "C" {
extern const unsigned char _binary_lagi_color_v_gxp_start[];
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
extern const unsigned char _binary_lagi_native_corner_0_v_gxp_start[];
extern const unsigned char _binary_lagi_native_corner_1_v_gxp_start[];
extern const unsigned char _binary_lagi_native_corner_2_v_gxp_start[];
#endif
extern const unsigned char _binary_lagi_color_f_gxp_start[];
extern const unsigned char _binary_lagi_color_mesh_f_gxp_start[];
extern const unsigned char _binary_lagi_texture_v_gxp_start[];
extern const unsigned char _binary_lagi_texture_f_gxp_start[];
extern const unsigned char _binary_lagi_stochastic_f_gxp_start[];
extern const unsigned char _binary_lagi_stochastic_gouraud_f_gxp_start[];
extern const unsigned char _binary_lagi_stochastic_gouraud_mesh_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_gouraud_subdiv_mesh_f_gxp_start[];
extern const unsigned char _binary_lagi_mesh_f_gxp_start[];
extern const unsigned char _binary_lagi_cinepak_f_gxp_start[];
extern const unsigned char _binary_lagi_vdp2_nbg_f_gxp_start[];
extern const unsigned char _binary_lagi_rgba_present_f_gxp_start[];
extern const unsigned char _binary_lagi_scene_nbg0_f_gxp_start[];
extern const unsigned char _binary_lagi_sprite_composite_f_gxp_start[];
extern const unsigned char _binary_lagi_rbg_ratio_composite_f_gxp_start[];
extern const unsigned char _binary_lagi_rbg_line_map_composite_f_gxp_start[];
extern const unsigned char _binary_lagi_rbg_line_row_composite_f_gxp_start[];
#if LAGI_RBG_SIMPLE_ADD_COMPOSITE
extern const unsigned char _binary_lagi_rbg_simple_add_composite_f_gxp_start[];
#endif
extern const unsigned char _binary_lagi_rbg_diagnostic_f_gxp_start[];
extern const unsigned char _binary_lagi_vdp2_ui_priority_f_gxp_start[];
extern const unsigned char _binary_lagi_vdp2_nbg1_dot_0_f_gxp_start[];
extern const unsigned char _binary_lagi_vdp2_nbg1_dot_1_f_gxp_start[];
extern const unsigned char _binary_lagi_vdp2_rbg0_tile16_8bit_f_gxp_start[];
extern const unsigned char _binary_lagi_vdp2_rbg0_pages_f_gxp_start[];
extern const unsigned char _binary_lagi_vdp2_rbg0_rows_f_gxp_start[];
extern const unsigned char _binary_lagi_vdp2_rbg0_f_gxp_start[];
extern const unsigned char _binary_lagi_gouraud_payload_v_gxp_start[];
extern const unsigned char _binary_lagi_gouraud_subdiv_v_gxp_start[];
extern const unsigned char _binary_lagi_textured_gouraud_subdiv_f_gxp_start[];
extern const unsigned char _binary_lagi_gouraud_subdiv_gray_f_gxp_start[];
extern const unsigned char _binary_lagi_gouraud_debug_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_lit_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_lit_opaque_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_lit_half_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_lit_newton_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_payload_probe_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_gouraud_noinverse_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_gouraud_noquant_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_rgb555_nogouraud_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_gouraud_finalquant_f_gxp_start[];
extern const unsigned char _binary_lagi_textured_gouraud_scanline_f_gxp_start[];
extern const unsigned char _binary_lagi_gouraud_scanline_gray_f_gxp_start[];
}

static constexpr int kWidth = 960;
static constexpr int kHeight = 544;
static constexpr int kPitch = 960;
static constexpr int kGxmPitch = 1024;
// Lagi presents Saturn-era content directly; MSAA only adds bandwidth and
// fragment cost here, so keep every Neptune render path single-sampled.
static constexpr SceGxmMultisampleMode kMultisampleMode =
    SCE_GXM_MULTISAMPLE_NONE;
static constexpr std::size_t kFrameBytes =
    static_cast<std::size_t>(kPitch) * kHeight * sizeof(std::uint32_t);
static constexpr int kMaxStatus = 64;
static constexpr int kStatusRowsPerColumn = 32;
static constexpr int kStatusLineHeight = 14;
static constexpr int kStatusColumnX[2] = {40, 520};

struct StatusLine {
    char text[78];
    std::uint32_t color;
};

static SceUID g_frameMem[2] = { -1, -1 };
static std::uint32_t* g_frameBuffer[2] = { nullptr, nullptr };
static int g_drawBuffer = 0;

// One-slot game -> render pipeline. The game thread may simulate the next
// Azel frame while the render thread owns the previously published frame.
static SceUID g_renderThread = -1;
static SceUID g_renderFrameReadySema = -1;
static SceUID g_renderFrameFreeSema = -1;
static volatile bool g_renderThreadRunning = false;
static bool g_renderThreadStarted = false;
static unsigned int g_renderStartupFrame = 0;
#if LAGI_BATTLE_VFX_TRACE
// Producer writes queued timestamp under the free slot; renderer reads
// after the ready semaphore. Wake timestamp is renderer-owned.
static std::uint64_t g_battleVfxQueuedUs=0,g_battleVfxWakeUs=0;
#endif
static int renderThreadMain(SceSize args, void* argp);

static bool g_azelAlive = false;
static bool g_discAlive = false;
static bool g_debugVisible = true;
static StatusLine g_status[kMaxStatus]{};
static int g_statusCount = 0;
static bool g_suppressGxmInitPassStatus = false;
static void launcherReleaseGpu();
static bool g_launcherPresentedGxm = false;
static bool g_gxmProbeAttempted = false;
static bool g_gxmInitialized = false;
static SceUID g_probeVdmUid = -1;
static SceUID g_probeVertexUid = -1;
static SceUID g_probeFragmentUid = -1;
static SceUID g_probeFragmentUsseUid = -1;
static void* g_probeVdm = nullptr;
static void* g_probeVertex = nullptr;
static void* g_probeFragment = nullptr;
static void* g_probeFragmentUsse = nullptr;
static SceGxmContext* g_probeContext = nullptr;
static void* g_probeContextHost = nullptr;
static SceGxmRenderTarget* g_probeRenderTarget = nullptr;
static SceGxmRenderTarget* g_probeRenderTargetHalf = nullptr;
// Front-end presentation uses its selected single-sample target. Cinepak
// final presentation has a dedicated 640x368 render/scanout mode.
// Cinepak is reconstructed at source resolution first, then sampled from an
// ordinary RGBA texture for the final bilinear presentation pass.
static SceGxmRenderTarget* g_movieRenderTarget = nullptr;
static constexpr int kCinepakOutputWidth = 640;
static constexpr int kCinepakOutputHeight = 368;
static SceGxmRenderTarget* g_cinepakPresentationRenderTarget = nullptr;
static SceGxmColorSurface g_cinepakPresentationColorSurface{};
static SceGxmColorSurface g_cinepakPresentationColorSurface2{};
// Cinepak reconstruction stays at its source-sized 480x272 resolve surface.
static SceGxmRenderTarget* g_cinepakResolveRenderTarget = nullptr;
static SceGxmRenderTarget* g_frontendHighRenderTarget = nullptr;
static SceGxmRenderTarget* g_sceneRbg0RenderTarget = nullptr;
static SceUID g_probeColorUid = -1;
static std::uint32_t* g_probeColorBuffer = nullptr;
static SceGxmColorSurface g_probeColorSurface{};
static SceGxmColorSurface g_probeColorSurfaceHalf{};
static SceGxmColorSurface g_movieColorSurface{};
static SceGxmColorSurface g_frontendHighColorSurface{};
static SceGxmSyncObject* g_probeSync = nullptr;
static SceUID g_probeColorUid2 = -1;
static std::uint32_t* g_probeColorBuffer2 = nullptr;
static SceGxmColorSurface g_probeColorSurface2{};
static SceGxmColorSurface g_probeColorSurfaceHalf2{};
static SceGxmColorSurface g_movieColorSurface2{};
static SceGxmColorSurface g_frontendHighColorSurface2{};
static SceGxmSyncObject* g_probeSync2 = nullptr;
static int g_gxmDrawBuffer = 1;
static SceUID g_probeDepthUid = -1;
static SceUID g_probeStencilUid = -1;
static void* g_probeDepth = nullptr;
static void* g_probeStencil = nullptr;
static SceGxmDepthStencilSurface g_probeDepthSurface{};
static SceGxmDepthStencilSurface g_probeDepthSurfaceHalf{};
static SceGxmShaderPatcher* g_probeShaderPatcher = nullptr;
static SceUID g_probePatcherBufferUid = -1;
static SceUID g_probePatcherVertexUsseUid = -1;
static SceUID g_probePatcherFragmentUsseUid = -1;
static void* g_probePatcherBuffer = nullptr;
static void* g_probePatcherVertexUsse = nullptr;
static void* g_probePatcherFragmentUsse = nullptr;
static SceGxmShaderPatcherId g_probeVertexProgramId{};
static SceGxmShaderPatcherId g_probeFragmentProgramId{};
static bool g_probeVertexRegistered = false;
static bool g_probeFragmentRegistered = false;
static SceGxmVertexProgram* g_probeVertexProgram = nullptr;
static SceGxmFragmentProgram* g_probeFragmentProgram = nullptr;
static SceGxmShaderPatcherId g_solidMeshFragmentProgramId{};
static bool g_solidMeshFragmentRegistered=false;
static SceGxmFragmentProgram* g_solidMeshFragmentProgram=nullptr;
static SceGxmFragmentProgram* g_fadeFragmentProgram = nullptr;
static SceGxmFragmentProgram* g_colorOffsetAddFragmentProgram = nullptr;
static SceGxmFragmentProgram* g_colorOffsetSubtractFragmentProgram = nullptr;
static const SceGxmProgramParameter* g_probeWvpParam = nullptr;
static SceUID g_fadeVertexUid = -1;
static SceUID g_fadeIndexUid = -1;
static azel::DebugColorVertex* g_fadeVertices = nullptr;
static unsigned g_overlayVertexSlot = 0;
static constexpr unsigned kOverlayVertexSlots = 8;
static std::uint16_t* g_fadeIndices = nullptr;

static SceGxmShaderPatcherId g_textureVertexProgramId{};
static SceGxmShaderPatcherId g_textureFragmentProgramId{};
static SceGxmShaderPatcherId g_stochasticFragmentProgramId{};
static SceGxmShaderPatcherId g_stochasticGouraudFragmentProgramId{};
static SceGxmShaderPatcherId g_cinepakFragmentProgramId{};
static SceGxmShaderPatcherId g_vdp2NbgFragmentProgramId{};
static SceGxmShaderPatcherId g_vdp2Rbg0FragmentProgramId{};
static bool g_textureVertexRegistered = false;
static bool g_textureFragmentRegistered = false;
static bool g_stochasticFragmentRegistered = false;
static bool g_stochasticGouraudFragmentRegistered = false;
static bool g_cinepakFragmentRegistered = false;
static bool g_vdp2NbgFragmentRegistered = false;
static bool g_rgbaPresentRegistered = false;
static bool g_sceneNbg0Registered = false;
static SceGxmShaderPatcherId g_sceneNbg0Id{};
static SceGxmFragmentProgram* g_sceneNbg0ResolveProgram = nullptr;
static void* g_nbg0RowsPixels=nullptr;
static SceUID g_nbg0RowsUid=-1;
static SceGxmTexture g_nbg0RowsTexture{};
static SceGxmShaderPatcherId g_rgbaPresentId{};
static const SceGxmProgramParameter* g_rgbaPresentInfo = nullptr;
static bool g_vdp2Rbg0FragmentRegistered = false;
static bool g_vdp2Rbg0Available = false;
static SceGxmVertexProgram* g_textureVertexProgram = nullptr;
static SceGxmFragmentProgram* g_textureFragmentProgram = nullptr;
static SceGxmFragmentProgram* g_stochasticFragmentProgram = nullptr;
static SceGxmFragmentProgram* g_stochasticGouraudFragmentProgram = nullptr;
enum NativeBlendProgram { BlendTexture, BlendStochastic, BlendSubdiv,
    BlendStochasticGouraud, BlendMesh, BlendMeshSubdiv, BlendLitHalf, BlendSolid, BlendSolidMesh, BlendCount };
static SceGxmFragmentProgram* g_nativeBlendPrograms[BlendCount]{};
#include "neptune_solid_material.inc"
static const SceGxmProgramParameter* g_stochasticTextureSizeParam = nullptr;
static const SceGxmProgramParameter* g_stochasticGouraudTextureSizeParam = nullptr;
// Subdiv opaque/blended, then stochastic opaque/blended. Only mesh sprites
// use these binaries; ordinary Full geometry has no mesh branch/uniform.
static SceGxmFragmentProgram* g_gouraudMeshPrograms[4]{};
static SceGxmShaderPatcherId g_gouraudMeshProgramIds[2]{};
static bool g_gouraudMeshRegistered[2]{};
static const SceGxmProgramParameter* g_meshStochasticTextureSizeParam = nullptr;
static SceUID g_ditherOffsetsUid = -1;
static void* g_ditherOffsetsPixels = nullptr;
static SceGxmTexture g_ditherOffsetsTexture{};
#if defined(LAGI_STOCHASTIC_FILTER) && LAGI_STOCHASTIC_FILTER
static constexpr bool kStochastic = true;
#else
static constexpr bool kStochastic = false;
#endif
static void setStochastic(unsigned w, unsigned h, bool blended=false)
{
    if (!kStochastic || !g_stochasticFragmentProgram ||
        !g_stochasticTextureSizeParam)
        return;
    sceGxmSetFragmentProgram(g_probeContext, blended ? g_nativeBlendPrograms[BlendStochastic] : g_stochasticFragmentProgram);
#if LAGI_DITHER_LOOKUP
    sceGxmSetFragmentTexture(g_probeContext, 1, &g_ditherOffsetsTexture);
#endif
    void* ub = nullptr;
    if (sceGxmReserveFragmentDefaultUniformBuffer(g_probeContext, &ub) >= 0 && ub) {
        const float size[4] = {float(w), float(h), 1.0f / float(w), 1.0f / float(h)};
        sceGxmSetUniformDataF(
            ub, g_stochasticTextureSizeParam, 0, 4, size);
    }
}
static bool setVdp2UiPriority(unsigned w,unsigned h,unsigned priority);
static bool g_spriteUiPriorityActive=false;

static void setStochasticGouraud(unsigned w, unsigned h, bool blended=false, bool mesh=false)
{
    if (!kStochastic || !g_stochasticGouraudFragmentProgram ||
        !g_stochasticGouraudTextureSizeParam)
        return;
    sceGxmSetFragmentProgram(
        g_probeContext, mesh ? g_gouraudMeshPrograms[2+(blended?1:0)] :
        (blended ? g_nativeBlendPrograms[BlendStochasticGouraud] : g_stochasticGouraudFragmentProgram));
#if LAGI_DITHER_LOOKUP
    sceGxmSetFragmentTexture(g_probeContext, 1, &g_ditherOffsetsTexture);
#endif
    void* ub = nullptr;
    if (sceGxmReserveFragmentDefaultUniformBuffer(
            g_probeContext, &ub) >= 0 && ub) {
        const float size[4] = {float(w), float(h), 1.0f / float(w), 1.0f / float(h)};
        sceGxmSetUniformDataF(
            ub, mesh ? g_meshStochasticTextureSizeParam : g_stochasticGouraudTextureSizeParam, 0, 4, size);
    }
}

// Movie/front-end variants are explicitly single-sample. The normal texture
// program uses kMultisampleMode, which is also single-sample globally.
static SceGxmFragmentProgram* g_movieTextureFragmentProgram = nullptr;
static SceGxmFragmentProgram* g_cinepakFragmentProgram = nullptr;
static SceGxmFragmentProgram* g_vdp2NbgFragmentProgram = nullptr;
static SceGxmFragmentProgram* g_vdp2Rbg0FragmentProgram = nullptr;
static const SceGxmProgramParameter* g_cinepakMovieInfoParam = nullptr;
static const SceGxmProgramParameter* g_vdp2InfoParam = nullptr;
static const SceGxmProgramParameter* g_sceneNbg0Param = nullptr;
static SceGxmFragmentProgram* g_sceneNbg0AddProgram = nullptr;
static SceGxmFragmentProgram* g_sceneNbg0OverProgram = nullptr;
static lagi::SceneNbg0State g_pendingSceneNbg0{},g_sceneNbg0{};
static SceUID g_sceneNbg0Uid=-1;
static void* g_sceneNbg0Pixels=nullptr;
static SceGxmColorSurface g_sceneNbg0Surface{};
static SceGxmTexture g_sceneNbg0Texture{};
static const SceGxmProgramParameter* g_vdp2Rbg0PlaneParam[4] = {
    nullptr, nullptr, nullptr, nullptr
};
static const SceGxmProgramParameter* g_vdp2Rbg0Transform0Param = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0Transform1Param = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0CoefficientParam = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0SwitchCoefficientParam = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0SwitchInfoParam = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0BParam[9]{};
static const SceGxmProgramParameter* g_vdp2Rbg0InfoParam = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0FormatParam = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0LayerWindowParam = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0LayerWindowInfoParam = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0PatternBanksParam = nullptr;
static const SceGxmProgramParameter* g_vdp2Rbg0CharacterBanksParam = nullptr;
static void releaseRbgTileProgram();
static SceGxmShaderPatcherId g_meshFragmentProgramId{};
static bool g_meshFragmentRegistered = false;
static SceGxmFragmentProgram* g_meshTextureFragmentProgram = nullptr;
static SceGxmFragmentProgram* g_meshSubdivFragmentProgram = nullptr;
static SceGxmShaderPatcherId g_gouraudPayloadVertexProgramId{};
static bool g_gouraudPayloadVertexRegistered = false;
static SceGxmVertexProgram* g_gouraudPayloadVertexProgram = nullptr;
static const SceGxmProgramParameter* g_gouraudPayloadWvpParam = nullptr;

static SceGxmShaderPatcherId g_gouraudSubdivVertexProgramId{};
static bool g_gouraudSubdivVertexRegistered = false;
static SceGxmVertexProgram* g_gouraudSubdivVertexProgram = nullptr;
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
static SceGxmVertexProgram* g_splitSubdivVertexProgram = nullptr;
#endif
static const SceGxmProgramParameter* g_gouraudSubdivWvpParam = nullptr;
static SceGxmShaderPatcherId g_texturedGouraudSubdivFragmentProgramId{};
static bool g_texturedGouraudSubdivFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedGouraudSubdivFragmentProgram = nullptr;
static SceGxmShaderPatcherId g_gouraudSubdivGrayFragmentProgramId{};
static bool g_gouraudSubdivGrayFragmentRegistered = false;
static SceGxmFragmentProgram* g_gouraudSubdivGrayFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_gouraudDebugFragmentProgramId{};
static bool g_gouraudDebugFragmentRegistered = false;
static SceGxmFragmentProgram* g_gouraudDebugFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_texturedLitFragmentProgramId{};
static bool g_texturedLitFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedLitFragmentProgram = nullptr;
static SceGxmShaderPatcherId g_texturedLitOpaqueFragmentProgramId{};
static bool g_texturedLitOpaqueFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedLitOpaqueFragmentProgram = nullptr;
static SceGxmShaderPatcherId g_texturedLitHalfFragmentProgramId{};
static bool g_texturedLitHalfFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedLitHalfFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_texturedLitNewtonFragmentProgramId{};
static bool g_texturedLitNewtonFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedLitNewtonFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_texturedPayloadProbeFragmentProgramId{};
static bool g_texturedPayloadProbeFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedPayloadProbeFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_texturedGouraudNoInverseFragmentProgramId{};
static bool g_texturedGouraudNoInverseFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedGouraudNoInverseFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_texturedGouraudNoQuantFragmentProgramId{};
static bool g_texturedGouraudNoQuantFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedGouraudNoQuantFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_texturedRgb555NoGouraudFragmentProgramId{};
static bool g_texturedRgb555NoGouraudFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedRgb555NoGouraudFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_texturedGouraudFinalQuantFragmentProgramId{};
static bool g_texturedGouraudFinalQuantFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedGouraudFinalQuantFragmentProgram = nullptr;

static SceGxmShaderPatcherId g_texturedGouraudScanlineFragmentProgramId{};
static bool g_texturedGouraudScanlineFragmentRegistered = false;
static SceGxmFragmentProgram* g_texturedGouraudScanlineFragmentProgram = nullptr;
static SceGxmShaderPatcherId g_gouraudScanlineGrayFragmentProgramId{};
static bool g_gouraudScanlineGrayFragmentRegistered = false;
static SceGxmFragmentProgram* g_gouraudScanlineGrayFragmentProgram = nullptr;

static const SceGxmProgramParameter* g_textureWvpParam = nullptr;
static bool g_probeScenePassed = false;
static azel::BasicWingDebugMesh g_basicWingCpuMesh{};
static bool g_basicWingCpuReady = false;
static azel::StaticRoomDebugMesh g_staticRoomCpuMesh{};
static bool g_staticRoomCpuReady = false;
static azel::BasicWingDebugMesh g_edgeIdleCpuMesh{};
static bool g_edgeIdleCpuReady = false;
static azel::BasicWingDebugMesh g_edgeShadowCpuMesh{};
static bool g_edgeShadowCpuReady = false;
static std::vector<std::uint16_t> g_edgeShadowTownTextureIndices;
static azel::BasicWingDebugMesh g_sceneCpuMesh{};

struct LivePolygonLightState {
    lagi::AdditionalModelLight additionalLight{};
    std::int32_t additionalPointParams[5]{};
    std::int32_t additionalPointView[12]{};
    bool additionalPointPerCorner=false;
    bool nativePrimaryPointPerCorner=false;
    std::array<lagi::AdditionalModelLight, lagi::kMaxTransientLaserLights> transientLaserLights{};
    std::uint8_t transientLaserLightCount=0;
    std::array<lagi::TransientLaserLight, lagi::kMaxTransientLaserLights> transientLaserSources{};
    std::int32_t modelBasis[9]{};
    std::int32_t vector[3]{};
    std::uint16_t color[3]{};
    std::uint32_t falloff[3]{};
    lagi::NativeFalloffSnapshot interpolatedFalloff;

    // Rigid FLD_A3 grid objects use Azel's native object-origin view depth
    // for distance falloff. Dynamic/billboard submissions keep the existing
    // per-polygon fallback because they do not publish this native depth.
    std::int32_t nativeViewDepthRaw = 0;
    bool hasNativeViewDepth = false;

    bool valid = false;
};
// A submission shares one captured light state across all its polygons.
// Keep only a compact index per polygon; copying the full transient arrays
// into every polygon made both dynamic append and static refresh scale with
// polygon count even though the source state is identical within a model.
static std::vector<LivePolygonLightState> g_liveTownLightStates;
static std::vector<std::uint32_t> g_liveTownPolygonLightIndices;
// A static CPU cache hit does not imply that an offscreen quad has had its
// current positions written to the reused subdivision GPU buffer.
static std::vector<std::uint8_t> g_sceneSubdivPositionValid;
#if LAGI_FIELD_SUBDIV_CACHE
static std::vector<lagi::FieldSubdivPositionSlot> g_fieldSubdivPositionSlots;
#if LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
static std::vector<lagi::FieldSubdivPositionSlot> g_nativeDynamicSubdivSlots;
#endif
static lagi::FieldSubdivUvCache g_fieldSubdivUvCache;
#endif
#if LAGI_FIELD_SUBDIV_CACHE && LAGI_FIELD_CACHE_TRACE
struct FieldSubdivCounters {
    unsigned positionCandidates=0,positionReused=0,positionWrites=0;
    unsigned uvSlotHits=0,uvTemplateHits=0,uvTemplateMisses=0,uvWrites=0,topologyQuads=0;
    unsigned uvPrefixSkipped=0,uvPrefixAudits=0,uvPrefixFaults=0;
    unsigned positionPrefixReused=0;
};
static FieldSubdivCounters g_fieldSubdivCounters;
#define LAGI_SUBDIV_COUNT(member) (++g_fieldSubdivCounters.member)
#else
#define LAGI_SUBDIV_COUNT(member) ((void)0)
#endif
struct SubdivShadeState {
    std::array<std::uint32_t,12> cornerBits{};
    bool valid = false;
};
static std::vector<SubdivShadeState> g_sceneSubdivShadeStates;
// Shade reuse belongs to a physical mapped slot, not to a polygon identity.
// Its exact key contains every corner-color bit used by midpoint interpolation.
// Rebinding geometry/UVs cannot invalidate these fields; replacing storage can.
static void prepareSubdivShadeStorage(bool reuseGeometry)
{
    if (!reuseGeometry)
        g_sceneSubdivShadeStates.clear();
}


// Render-thread-only, bounded field diagnostics. Hash explicit fields, never
// structure padding. Samples retain exact submission/local/global identity.
struct FieldPolygonProbe {
    std::size_t polygon;
    unsigned int cell, object, model, local;
};
static std::vector<FieldPolygonProbe> g_fieldPolygonProbes;
static unsigned int g_fieldProbeFrames = 0u;
// Hardware validated the visual correction. Keep probes available for a
// deliberate diagnostic build, but disable synchronous bursts during profiling.
static unsigned int g_fieldProbeBudget = 0u;
static bool g_fieldProbeActive = false;

static std::uint32_t fieldRecordHash(const azel::SaturnPolygonRecord& r)
{
    std::uint32_t hash = 2166136261u;
    const auto add = [&](std::uint32_t value) {
        hash = (hash ^ value) * 16777619u;
    };
    add(r.lightingControl); add(r.lightingCount);
    add(r.cmdCtrl); add(r.cmdPmod); add(r.cmdColr);
    add(r.cmdSrca); add(r.cmdSize); add(r.polygonInModel);
    for (unsigned int c = 0; c < 4u; ++c) {
        add(r.indices[c]); add(r.lighting[c].hasColor);
        for (unsigned int a = 0; a < 3u; ++a) {
            add(static_cast<std::uint16_t>(r.lighting[c].normal[a]));
            add(r.lighting[c].color[a]);
        }
    }
    return hash;
}

#if LAGI_FIELD_PLACEMENT_CACHE && !NEPTUNE_GEOMETRY_PAYLOAD_PROBE
static bool sameStaticPolygonRecord(const azel::SaturnPolygonRecord& retained,
    const azel::SaturnPolygonRecord& source, std::size_t modelBase)
{
    if (retained.model != modelBase ||
        retained.polygonInModel != source.polygonInModel ||
        retained.lightingControl != source.lightingControl ||
        retained.lightingCount != source.lightingCount ||
        retained.cmdCtrl != source.cmdCtrl || retained.cmdPmod != source.cmdPmod ||
        retained.cmdColr != source.cmdColr || retained.cmdSrca != source.cmdSrca ||
        retained.cmdSize != source.cmdSize ||
        !std::equal(std::begin(retained.indices),std::end(retained.indices),source.indices))
        return false;
    for (std::size_t i=0;i<4u;++i) {
        const auto& a=retained.lighting[i];
        const auto& b=source.lighting[i];
        if (a.hasColor!=b.hasColor ||
            !std::equal(std::begin(a.normal),std::end(a.normal),b.normal) ||
            !std::equal(std::begin(a.color),std::end(a.color),b.color))
            return false;
    }
    return true;
}
#endif

static void traceFieldPolygonStage(const char* stage)
{
    if (!g_fieldProbeActive) return;
    for (const auto& probe : g_fieldPolygonProbes) {
        const auto p = probe.polygon;
        if (p >= g_sceneCpuMesh.gouraud555.size() ||
            p >= g_liveTownPolygonLightIndices.size() ||
            g_liveTownPolygonLightIndices[p] >= g_liveTownLightStates.size()) continue;
        const auto& light = g_liveTownLightStates[g_liveTownPolygonLightIndices[p]];
        const auto& shade = g_sceneCpuMesh.gouraud555[p];
        logging::writef(
            "[FieldPolygonStage] frame=%u stage=%s cell=%u obj=%08X "
            "model=%08X local=%u p=%u light=%u vec=%d,%d,%d "
            "color=%u,%u,%u falloff=%u,%u,%u depth=%d/%u "
            "shade=%.5f,%.5f,%.5f/%.5f,%.5f,%.5f/"
            "%.5f,%.5f,%.5f/%.5f,%.5f,%.5f\n",
            g_fieldProbeFrames, stage, probe.cell, probe.object,
            probe.model, probe.local, static_cast<unsigned int>(p),
            light.valid, light.vector[0], light.vector[1], light.vector[2],
            light.color[0], light.color[1], light.color[2],
            light.falloff[0], light.falloff[1], light.falloff[2],
            light.nativeViewDepthRaw, light.hasNativeViewDepth,
            shade.corner[0][0], shade.corner[0][1], shade.corner[0][2],
            shade.corner[1][0], shade.corner[1][1], shade.corner[1][2],
            shade.corner[2][0], shade.corner[2][1], shade.corner[2][2],
            shade.corner[3][0], shade.corner[3][1], shade.corner[3][2]);
    }
}

static std::uint64_t g_liveTownSignature = 0;
static std::uint64_t g_liveTownStaticSignature = 0;
static std::size_t g_liveTownStaticVertexCount = 0;
static std::size_t g_liveTownStaticPolygonCount = 0;
static std::size_t g_liveTownStaticLightStateCount = 0;
static bool g_liveTownStaticRebuilt = true;
#if LAGI_NATIVE_COARSE_AUDIT
// Count rebuilds even on the 119 publications between diagnostics.
static std::uint64_t g_coarseStaticEpoch=0;
#endif
// Exact CPU prefix kept at the same vertex offsets in this scene build.
static std::size_t g_liveTownRetainedPrefixVertices = 0;
static bool g_liveTownMappedStaticPrefixValid = false;
static std::size_t g_liveTownRetainedSubdivPolygons = 0;
static bool g_liveTownCanonicalSubdivFull = false;
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
static bool g_liveTownCanonicalSubdivPrimary = false;
#endif
#if LAGI_FIELD_SUBDIV_CACHE
static std::size_t g_liveTownPreparedUvPolygons = 0;
static std::size_t g_liveTownRetainedUvPolygons = 0;
#endif
#if LAGI_FIELD_PLACEMENT_CACHE
// Only rigid, centered, explicit field placements. Other scenes and task
// objects retain their existing append path. Cache survives LOD and culling.
static lagi::FieldPlacementCache<azel::DebugColorVertex>
    g_fieldPlacementCache(4u*1024u*1024u,512u);
#if LAGI_FIELD_CACHE_TRACE
struct FieldPlacementWindow {
    unsigned frames=0,hits=0,misses=0,stored=0,bypass=0;
    std::uint64_t hitVertices=0,missVertices=0,lookupUs=0,storeUs=0;
    std::uint64_t lastEvictions=0;
    std::size_t peakBytes=0;
};
static FieldPlacementWindow g_fieldPlacementWindow;
#endif
#endif
#if LAGI_FIELD_CACHE_TRACE
static lagi::FieldCacheHistory g_fieldCacheHistory;
struct FieldCacheWindow {
    unsigned frames=0,rebuilds=0,baseline=0,lodFrames=0,lod=0,
        entryExitFrames=0,added=0,removed=0,orderFrames=0,
        resourceFrames=0,resource=0,transformFrames=0,transform=0,
        ambiguous=0,unclassified=0;
    std::uint64_t classificationUs=0,rebuildBuildUs=0,retainedBuildUs=0;
};
static FieldCacheWindow g_fieldCacheWindow;
#endif

static std::size_t g_liveTownShadowFirstPolygon = 0;
static std::size_t g_liveTownShadowPolygonCount = 0;
static std::size_t g_liveTownEdgeFirstPolygon = 0;
static std::size_t g_liveTownEdgePolygonCount = 0;

// Authentic Azel mesh-mode primitives (CMDPMOD bit 8) need Saturn-style
// ordered overdraw rather than ordinary z-buffer ownership. Track their
// source polygon ranges generically; do not attach object identity here.
struct LiveTownMeshRange {
    std::size_t first = 0;
    std::size_t count = 0;
};
static std::vector<LiveTownMeshRange> g_liveTownMeshRanges;
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
// Same physical prefix lifetime as the polygon texture indices. Never use
// scene-specific polygon numbers to assign a raster bias.
static std::vector<std::uint8_t> g_groundEffectBiasPolygons;
#endif
// Static geometry survives across frames, so its Saturn mesh-command ranges
// must survive with it.  These ranges select ordered-overdraw submission for
// CMDPMOD mesh primitives; rebuilding only the vertex/polygon prefix and then
// clearing this metadata can make cached environment meshes disappear until
// the next Azel visible-set change forces a static rebuild.
static std::vector<LiveTownMeshRange> g_liveTownStaticMeshRanges;
// Retain Azel's submission order across the static-prefix cache. A native
// frame can interleave static and dynamic submissions; appending all static
// models first must not become a different VDP1 command order.
struct SceneSubmissionRange {
    std::size_t first=0,count=0,azelOrder=0;
};
static std::vector<SceneSubmissionRange> g_sceneSubmissionRanges;
static std::vector<SceneSubmissionRange> g_sceneStaticSubmissionRanges;
static std::optional<std::size_t> g_sceneSubmissionPolygonPrefix;
#if LAGI_NATIVE_MODEL_WORK_AUDIT
// Only populated for one sampled lighting traversal per publication.
// Keep physical slots separate from producer order; no render policy depends on this.
struct NativeModelWorkSlot {unsigned requests=0,hits=0;};
static std::vector<NativeModelWorkSlot> g_nativeModelWorkSlots;
static std::uint64_t g_nativeModelWorkPublication=0;
static bool g_nativeModelWorkReady=false;
#endif
// Diagnostic readback points selected from projected overlaps of the
// previously identified circle polygons and other VDP1 submissions.
struct Vdp1CircleAuditPoint {int x=0,y=0;unsigned circle=0,other=0;};
static Vdp1CircleAuditPoint g_vdp1CircleAuditPoints[12]{};
static unsigned g_vdp1CircleAuditCount=0,g_vdp1CircleAuditScene=~0u;
#if LAGI_NATIVE_SHADOW_TRACE
struct NativeShadowProbe {unsigned x,y,shadow,ground;};
static std::array<NativeShadowProbe,12> g_nativeShadowProbes{};
static unsigned g_nativeShadowProbeCount=0;
static std::uint64_t g_nativeShadowPublication=0;
#endif
// Diagnostic mode 24: A/B sample of only the Camp circle's depth policy.
// A = production depth test/writes, B = always pass/no writes.
// The world shaders, textures and all unrelated polygon states stay identical.
static bool g_circleDepthCompareActive=false;
static unsigned g_circleDepthComparePhase=0,g_circleDepthCompareFrame=0;
static float g_circleDepthCompareRect[4]{};
static unsigned g_circleDepthCompareScene=~0u;
static bool g_liveTownPrepared = false;
static std::size_t g_edgeFirstVertex = 0;
static std::size_t g_edgeFirstPolygon = 0;

// Mode 9 submission diagnostics. Azel still owns town cell/object visibility;
// these counters describe only the final backend primitive stream.
static unsigned int g_authFlatTotalQuads = 0;
static unsigned int g_authFlatVisibleQuads = 0;
static unsigned int g_authFlatDrawCalls = 0;

// Live-town cache diagnostics. These observe Azel's existing submissions;
// they do not participate in visibility or scene ownership.
static unsigned int g_liveTownSubmissionCount = 0;
static unsigned int g_liveTownStaticSubmissionCount = 0;
static unsigned int g_liveTownBillboardSubmissionCount = 0;
static unsigned int g_liveTownStaticSubmittedPolygons = 0;
static unsigned int g_liveTownBillboardSubmittedPolygons = 0;
static bool g_liveTownHasBillboards = false;

// Material identity is independent of mutable vertex/normal snapshots and
// decoded texel generations. Include CTRL as well as the existing atlas key
// so a changed command type or flip never aliases a prior model binding.
using LiveTownMaterialDescriptor = std::array<std::uint16_t,5>;
static LiveTownMaterialDescriptor liveTownMaterialDescriptor(
    const azel::SaturnPolygonRecord& record)
{
    return {static_cast<std::uint16_t>(record.cmdCtrl),
        static_cast<std::uint16_t>(record.cmdPmod),
        static_cast<std::uint16_t>(record.cmdColr),
        static_cast<std::uint16_t>(record.cmdSrca),
        static_cast<std::uint16_t>(record.cmdSize)};
}
struct LiveTownResolvedMaterialCache {
    std::uint64_t generation = 0;
    std::uint64_t textureGeneration = 0;
    std::vector<std::uint16_t> textureIndices;
    std::vector<LiveTownMaterialDescriptor> descriptors;
    bool ordinaryOnly = true;
    bool allResolved = true;
};
static std::unordered_map<const sProcessed3dModel*, LiveTownResolvedMaterialCache>
    g_liveTownMaterialCache;
#if LAGI_FIELD_PLACEMENT_CACHE
struct StaticPrefixPlacement {
    lagi::FieldPlacementKey key;
    std::size_t vertexBegin, vertexEnd, polygonEnd, lightEnd, meshRangeEnd;
};
static std::vector<StaticPrefixPlacement> g_staticPrefixPlacements;
#endif
// Render-thread owned descriptor index. The decoded texture vector remains
// authoritative; values are its stable indices, never pointers into storage.
static std::unordered_map<std::uint64_t, std::uint16_t> g_fieldTextureIndices;
static std::size_t g_fieldTextureIndexedCount = 0u;

// Stable static-instance identity discovery for the paged-residency work.
// This is diagnostic only: Azel still selects the submissions and the current
// renderer still builds the same flattened visible mesh. The key mirrors the
// immutable state a future Neptune geometry page must own.
struct LiveTownStaticIdentity {
    sProcessed3dModel* model = nullptr;
    std::uint32_t sceneMode = 0;
    std::int8_t bundleIndex = -1;
    std::uint32_t cellIndex = 0;
    std::uint32_t objectIndex = 0;
    std::uint32_t modelTableOffset = 0;
    std::int32_t modelMatrix[12]{};

    bool operator==(const LiveTownStaticIdentity& rhs) const
    {
        return model == rhs.model &&
            sceneMode == rhs.sceneMode &&
            bundleIndex == rhs.bundleIndex &&
            cellIndex == rhs.cellIndex &&
            objectIndex == rhs.objectIndex &&
            modelTableOffset == rhs.modelTableOffset &&
            std::memcmp(
                modelMatrix,
                rhs.modelMatrix,
                sizeof(modelMatrix)) == 0;
    }
};

struct LiveTownStaticIdentityHash {
    std::size_t operator()(const LiveTownStaticIdentity& key) const
    {
        std::uint64_t hash = 1469598103934665603ull;
        const auto add = [&hash](std::uint64_t value) {
            hash ^= value;
            hash *= 1099511628211ull;
        };
        add(static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(key.model)));
        add(key.sceneMode);
        add(static_cast<std::uint8_t>(key.bundleIndex));
        add(key.cellIndex);
        add(key.objectIndex);
        add(key.modelTableOffset);
        for (const std::int32_t component : key.modelMatrix)
            add(static_cast<std::uint32_t>(component));
        return static_cast<std::size_t>(hash);
    }
};

static std::unordered_set<
    LiveTownStaticIdentity,
    LiveTownStaticIdentityHash> g_liveTownKnownStaticIdentities;


// Some native Azel submissions (cutscene actors, machinery, ordinary town
// tasks) arrive through the same addObjectToDrawList() boundary as rigid world
// geometry and may not carry an explicit dynamic flag. Classify them by actual
// transform stability instead of by game mode or area. Once an instance moves,
// keep it on the dynamic path for the lifetime of that scene so camera/fade/
// palette activity can never force the static environment to rebuild around it.
struct LiveTownInstanceKey {
    sProcessed3dModel* model = nullptr;
    std::uint32_t sceneMode = 0;
    std::int8_t bundleIndex = -1;
    std::uint32_t cellIndex = 0;
    std::uint32_t objectIndex = 0;
    std::uint32_t modelTableOffset = 0;

    bool operator==(const LiveTownInstanceKey& rhs) const
    {
        return model == rhs.model &&
            sceneMode == rhs.sceneMode &&
            bundleIndex == rhs.bundleIndex &&
            cellIndex == rhs.cellIndex &&
            objectIndex == rhs.objectIndex &&
            modelTableOffset == rhs.modelTableOffset;
    }
};

struct LiveTownInstanceKeyHash {
    std::size_t operator()(const LiveTownInstanceKey& key) const
    {
        std::uint64_t hash = 1469598103934665603ull;
        const auto add = [&hash](std::uint64_t value) {
            hash ^= value;
            hash *= 1099511628211ull;
        };
        add(static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(key.model)));
        add(key.sceneMode);
        add(static_cast<std::uint8_t>(key.bundleIndex));
        add(key.cellIndex);
        add(key.objectIndex);
        add(key.modelTableOffset);
        return static_cast<std::size_t>(hash);
    }
};

struct LiveTownTransformHistory {
    std::int32_t matrix[12]{};
    bool valid = false;
};

static std::unordered_map<
    LiveTownInstanceKey,
    LiveTownTransformHistory,
    LiveTownInstanceKeyHash> g_liveTownTransformHistory;
static std::unordered_set<
    LiveTownInstanceKey,
    LiveTownInstanceKeyHash> g_liveTownAutoDynamicIdentities;

// The identity set is owned exclusively by LagiRender. CRAM/VDP1 invalidation
// can arrive from the game/Azel side while the renderer is hashing/reserving,
// so producers only bump this epoch; buildNativeSceneFrame() performs the actual
// container clear on the render thread at the next safe frame boundary.
static std::atomic<std::uint32_t> g_liveTownStaticIdentityResetEpoch{0u};
static std::uint32_t g_liveTownStaticIdentityAppliedEpoch = 0u;

// Renderer-owned caches and GPU resources must only be invalidated by
// LagiRender. Azel/game-side callbacks publish these bits; the render thread
// consumes them as one coherent invalidation before touching renderer state.
enum : std::uint32_t {
    kRendererInvalidateCram = 1u << 0,
    kRendererInvalidateVdp1Textures = 1u << 1,
};
static std::atomic<std::uint32_t> g_rendererInvalidationFlags{0u};
static Vdp1WriteBlocks g_pendingVdp1Writes;
static CramWriteBlocks g_pendingCramWrites;

static unsigned int g_liveTownStaticIdentityHits = 0u;
static unsigned int g_liveTownStaticIdentityMisses = 0u;

// Frame profiler samples are microseconds. TASK is written after runTasks(),
// so the HUD naturally shows the previous task frame while the render samples
// describe the render currently being presented.
static unsigned int g_profileTasksUs = 0;
static unsigned int g_profilePositionSyncUs = 0;
static unsigned int g_profilePositionSyncVertices = 0;
static unsigned int g_profilePositionSyncLegacyVertices = 0;
static unsigned int g_profileGameWaitUs = 0;
static unsigned int g_profileRenderCpuPrepUs = 0;
static unsigned int g_profileBuildUs = 0;
static unsigned int g_profileFieldStreamLogUs = 0;
static unsigned int g_profileBuildScanUs = 0;
static unsigned int g_profileBuildCacheUs = 0;
static unsigned int g_profileBuildEdgeUs = 0;
static unsigned int g_profileBuildValidateUs = 0;
static unsigned int g_profileTextureRefreshUs = 0;
static unsigned int g_profileTextureRefreshCount = 0;
static unsigned int g_profileBuildUploadUs = 0;
static unsigned int g_profilePrepareReleaseUs = 0;
static unsigned int g_profilePrepareBaseAllocUs = 0;
static unsigned int g_profilePrepareWireUs = 0;
static unsigned int g_profilePrepareTextureUploadUs = 0;
static unsigned int g_profilePrepareTexturedAllocUs = 0;
static unsigned int g_profilePrepareTexturedBuildUs = 0;
static unsigned int g_profilePrepareSubdivAllocUs = 0;
static unsigned int g_profilePrepareSubdivBuildUs = 0;
static unsigned int g_profilePrepareCopyUs = 0;
static bool g_profilePrepareReusedTextures = false;
static bool g_profilePrepareReusedGeometry = false;
static bool g_profilePrepareSkippedBasePayload = false;
static unsigned int g_profileEdgeCopyUs = 0;
static unsigned int g_profileEdgeAnimUs = 0;
static unsigned int g_profileEdgeAppendUs = 0;
static unsigned int g_profileObjectAppendUs = 0;
static bool g_profileAppendSample = false;
static std::uint64_t g_profileAppendSetupUs = 0, g_profileAppendStorageUs = 0;
static std::uint64_t g_profileAppendTransformUs = 0, g_profileAppendLightUs = 0;
static std::uint64_t g_profileAppendBindingUs = 0;
static unsigned int g_profileObjectMaterialResolveUs = 0;
static unsigned int g_profileObjectMaterialCacheMisses = 0;
static unsigned int g_profileLightingUs = 0;
static unsigned int g_profileTransientMaxPerPolygon = 0;
static unsigned int g_profileTransientLitPolygons = 0;
static unsigned int g_profileTransientCornerTests = 0;
static unsigned int g_profilePrimaryCornerTests = 0;
static unsigned int g_profilePrimaryCornerReuses = 0;
static unsigned int g_profileTransientCornerHits = 0;
static unsigned int g_profileTransientCornerReuses = 0;
static unsigned int g_profileSubmitUs = 0;
static unsigned int g_profileGouraudProjectUs = 0;
static unsigned int g_profileGouraudPayloadUs = 0;
static unsigned int g_profileGouraudBucketUs = 0;
static unsigned int g_profileGouraudIndexUs = 0;
static unsigned int g_profileGouraudDrawUs = 0;
static unsigned int g_profileGouraudVisibleQuads = 0;
static unsigned int g_profileGouraudTotalQuads = 0;
static unsigned int g_profileGouraudPrepUs = 0;
static unsigned int g_profileSubdivShadeReusedQuads = 0;
static unsigned int g_profileSubdivShadeWrittenQuads = 0;
static unsigned int g_profileClearUs = 0;
static unsigned int g_profileBeginSceneUs = 0;
static unsigned int g_profileComposeUs = 0;
static unsigned int g_profileMenuBackingDecodeUs = 0;
static unsigned int g_profileMenuTextDecodeUs = 0;
static unsigned int g_profileMenuSubmitUs = 0;
static unsigned int g_profileMenuTransferUs = 0;
static unsigned int g_profileGxmWaitUs = 0;
static unsigned int g_profileGxmEndSceneUs = 0;
static unsigned int g_profileGxmFinishUs = 0;
// Per-frame CPU-side timing for the native VDP2 background pipeline.
// Resolve measures command recording and any BeginScene stall, not GPU execution.
static unsigned int g_profileRbgPrepareUs = 0;
static unsigned int g_profileRbgResolveUs = 0;
static unsigned int g_profileNbg0ResolveUs = 0;
static unsigned int g_profileRenderUs = 0;
static unsigned int g_profilePresentUs = 0;
static unsigned int g_profileFramePublishUs = 0;
static std::uint64_t g_pendingPublishStartUs = 0;

enum class ResidentVdp1Model {
    None,
    BasicWing,
    StaticRoomDiagnostic,
    LiveTown,
};
static ResidentVdp1Model g_residentVdp1Model = ResidentVdp1Model::None;
static SceUID g_vdp1VertexUid = -1;
static SceUID g_vdp1LightingVertexUid = -1;
static SceUID g_vdp1IndexUid = -1;
static azel::DebugColorVertex* g_vdp1Vertices = nullptr;
static azel::DebugColorVertex* g_vdp1LightingVertices = nullptr;
static std::uint16_t* g_vdp1Indices = nullptr;
static unsigned int g_vdp1VertexCapacity = 0u;
static unsigned int g_vdp1IndexCapacity = 0u;

static SceUID g_vdp1TextureVertexUid = -1;
static SceUID g_vdp1GouraudVertexUid = -1;
static SceUID g_vdp1TextureIndexUid = -1;
static azel::DebugTextureVertex* g_vdp1TextureVertices = nullptr;
static azel::DebugGouraudPayloadVertex* g_vdp1GouraudVertices = nullptr;
static std::uint16_t* g_vdp1TextureIndices = nullptr;
static unsigned int g_vdp1TextureVertexCapacity = 0u;
static unsigned int g_vdp1TextureIndexCapacity = 0u;

using SubdivGouraudVertex = neptune::SubdivisionInterleavedVertex;

// Full mode always samples a source quad at u/v = 0, 1/2, 1. Build those
// exact nine bilinear points with midpoint arithmetic instead of evaluating
// the general bilinear formula for every scalar at every vertex.
static inline void fillMidpointGrid3x3(
    float a, float b, float c, float d, float out[9])
{
    out[0] = a;
    out[1] = (a + b) * 0.5f;
    out[2] = b;
    out[3] = (a + d) * 0.5f;
    out[5] = (b + c) * 0.5f;
    out[6] = d;
    out[7] = (d + c) * 0.5f;
    out[8] = c;
    out[4] = (out[1] + out[7]) * 0.5f;
}
static SceUID g_vdp1SubdivVertexUid = -1;
static SceUID g_vdp1SubdivIndexUid = -1;
static SubdivGouraudVertex* g_vdp1SubdivVertices = nullptr;
static std::uint16_t* g_vdp1SubdivIndices = nullptr;
static unsigned int g_vdp1SubdivVertexCapacity = 0u;
static unsigned int g_vdp1SubdivIndexCapacity = 0u;
static std::vector<std::uint16_t> g_vdp1SubdivQuadIndices;
struct SubdivUvState {
    unsigned int width = 0u, height = 0u, flip = 0u;
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ && LAGI_FIELD_SUBDIV_CACHE
    bool pending = false; // Dimensions describe the requested payload.
#endif
};
static std::vector<SubdivUvState> g_sceneSubdivUvStates;

static SceUID g_vdp1SubdivWireVertexUid = -1;
static SceUID g_vdp1SubdivWireIndexUid = -1;
static azel::DebugColorVertex* g_vdp1SubdivWireVertices = nullptr;
static std::uint16_t* g_vdp1SubdivWireIndices = nullptr;
static unsigned int g_vdp1SubdivWireVertexCapacity = 0u;
static unsigned int g_vdp1SubdivWireIndexCapacity = 0u;

struct TextureBatch {
    unsigned int firstIndex = 0;
    unsigned int indexCount = 0;
};

struct GpuMode1Texture {
    SceUID uid = -1;
    void* data = nullptr;
    SceGxmTexture texture{};
    unsigned int width = 0;
    unsigned int height = 0;
    bool opaque = false;
    bool mesh = false;
    // Native palette/RGB selector coverage, computed at decode/upload time.
    // Used to audit composed-image priority without inspecting GPU memory.
    std::uint8_t nativeSelectorMask = 0;
    std::uint16_t cmdPmod = 0, cmdColr = 0, cmdSrca = 0, cmdSize = 0;
};

static std::vector<TextureBatch> g_vdp1TextureBatches;
static std::vector<GpuMode1Texture> g_vdp1GpuTextures;
struct FieldTextureSlab {
    SceUID uid = -1;
    void* data = nullptr;
    std::size_t bytes = 0u, used = 0u;
    bool startupArena = false;
};
static std::vector<FieldTextureSlab> g_fieldTextureSlabs;
static bool g_vdp1TexturedReady = false;
static bool g_vdp1TextureDataDirty = false;
static std::uint64_t g_nativeTextureGeneration = 1u;
static std::vector<std::uint64_t> g_nativeDecodedTextureGenerations;
static std::vector<std::uint64_t> g_nativeGpuTextureGenerations;
static unsigned int g_nativeTextureUploadCount = 0u;
static bool g_vdp1BaseTexturedPayloadValid = false;
#if LAGI_FIELD_CRAM_REVERSE_INDEX
static std::array<std::vector<std::uint16_t>, CramWriteBlocks::Blocks> g_cramUsers;
static std::vector<std::uint16_t> g_cramUnknown;
static std::size_t g_cramIndexedCount=0;
static void resetCramUsers()
{
    for(auto& users:g_cramUsers)users.clear();
    g_cramUnknown.clear();
    g_cramIndexedCount=0;
}
#endif
#if LAGI_FIELD_CACHE_TRACE
struct FieldPrepareCounters {
    unsigned cram=0,vdp1=0,format=0,deferred=0,prepared=0,signature=0,
        dirty=0,count=0,notReady=0,base=0,uploadCalls=0,zeroUploads=0,
        uploaded=0,refreshed=0,prefixSkipped=0,cramFast=0,cramCandidates=0,cramAffected=0,cramFallback=0;
    std::uint64_t invalidateUs=0,uploadUs=0;
};
static FieldPrepareCounters g_fieldPrepareFrame,g_fieldPrepareWindow;
static unsigned g_fieldPrepareFrames=0;
#endif

// Lightweight VDP1 2D/UI translator. These resources are separate from the
// resident 3D town mesh so UI commands never invalidate or rebuild it.
struct Vdp1UiTextureCacheEntry {
    bool contentsDirty = false;
    std::uint16_t cmdPmod = 0;
    std::uint16_t cmdColr = 0;
    std::uint16_t cmdSrca = 0;
    std::uint16_t cmdSize = 0;
    lagi::UiLutPalette palette{};
    bool hasPalette = false;
    GpuMode1Texture gpu{};
};
static std::vector<Vdp1UiTextureCacheEntry> g_vdp1UiTextureCache;
static lagi::UiTextureCacheIndex g_vdp1UiTextureIndex;
// Replacement and original descriptors deliberately have separate cache keys.
static lagi::UiTextureCacheIndex g_battleHudExtensionTextureIndex;
static lagi::UiSpriteProfile g_profileSprites;
#if LAGI_WORLD_SPRITE_TRACE
struct WorldSpriteTrace {
    unsigned draws=0,failed=0,half=0,mesh=0,shaded=0;
    double area=0,halfArea=0,meshArea=0;
    std::uint64_t bbox=0;
};
static WorldSpriteTrace g_worldSpriteTrace{};
#endif
static SceUID g_vdp1UiVertexUid = -1;
static SceUID g_vdp1UiIndexUid = -1;
static azel::DebugTextureVertex* g_vdp1UiVertices = nullptr;
static SubdivGouraudVertex* g_vdp1UiGouraudVertices = nullptr;
static SceUID g_vdp1UiGouraudVertexUid = -1;
static std::uint16_t* g_vdp1UiIndices = nullptr;
static SceUID g_vdp1UiLineVertexUid = -1;
static SceUID g_vdp1UiLineIndexUid = -1;
static azel::DebugColorVertex* g_vdp1UiLineVertices = nullptr;
static std::uint16_t* g_vdp1UiLineIndices = nullptr;

static constexpr unsigned int kVdp2Nbg1AtlasWidth = lagi::nbg1UiAtlasWidth;
static constexpr unsigned int kVdp2Nbg1AtlasHeight = lagi::nbg1UiAtlasHeight;
static constexpr unsigned int kVdp2Nbg1MaxTiles = lagi::nbg1UiAtlasTiles;
static constexpr unsigned int kVdp2Nbg1MaxCells = lagi::nbg1UiMaxCells;
static SceUID g_vdp2Nbg1AtlasUid = -1;
static std::uint32_t* g_vdp2Nbg1AtlasPixels = nullptr;
static SceGxmTexture g_vdp2Nbg1AtlasTexture{};
static SceUID g_vdp2Nbg1VertexUid = -1;
static SceUID g_vdp2Nbg1IndexUid = -1;
static azel::DebugTextureVertex* g_vdp2Nbg1Vertices = nullptr;
static std::uint16_t* g_vdp2Nbg1Indices = nullptr;

static constexpr unsigned int kVdp2TextLayerWidth = 352u;
static constexpr unsigned int kVdp2TextLayerHeight = 224u;
// CPU-only cached scratch. GPU textures retain their independent uncached
// allocations; reuse scratch only after publishing the completed surface.
alignas(64) static std::array<std::uint32_t,
    kVdp2TextLayerWidth * kVdp2TextLayerHeight> g_menuCompositionPixels{};
static SceUID g_vdp2TextLayerUid = -1;
static std::uint32_t* g_vdp2TextLayerPixels = nullptr;
static SceGxmTexture g_vdp2TextLayerTexture{};
static SceUID g_vdp2MenuBackgroundUid = -1;
static std::uint32_t* g_vdp2MenuBackgroundPixels = nullptr;
static SceGxmTexture g_vdp2MenuBackgroundTexture{};
static bool g_vdp2MenuBackgroundValid = false;
static SceUID g_vdp2TextLayerVertexUid = -1;
static SceUID g_vdp2TextLayerIndexUid = -1;
static azel::DebugTextureVertex* g_vdp2TextLayerVertices = nullptr;
static std::uint16_t* g_vdp2TextLayerIndices = nullptr;
static SceUID g_vdp2BarVertexUid = -1;
static SceUID g_vdp2BarIndexUid = -1;
static azel::DebugColorVertex* g_vdp2BarVertices = nullptr;
static azel::DebugColorVertex* g_menuCanvasMaskVertices = nullptr;
static std::uint16_t* g_menuCanvasMaskIndices = nullptr;
static SceUID g_menuCanvasMaskVertexUid = -1;
static SceUID g_menuCanvasMaskIndexUid = -1;
static std::uint16_t* g_vdp2BarIndices = nullptr;

// Phase 1 movie presentation owns a separate dynamic RGBA texture. It does
// not invalidate Neptune's resident VDP1 town mesh, VDP1 UI cache, VDP2 text
// atlas, cinematic bars, or fade resources.
static SceUID g_movieTextureUid = -1;
static SceUID g_movieVertexUid = -1;
static SceUID g_movieIndexUid = -1;
static void* g_movieTextureData = nullptr;
static azel::DebugTextureVertex* g_movieVertices = nullptr;
static std::uint16_t* g_movieIndices = nullptr;
static SceUID g_vdp2WindowVertexUid = -1;
static SceUID g_vdp2WindowIndexUid = -1;
static azel::DebugTextureVertex* g_vdp2WindowVertices = nullptr;
static std::uint16_t* g_vdp2WindowIndices = nullptr;
static SceGxmTexture g_movieTexture{};

// Cinepak's compact payload cannot be filtered directly because its texels
// contain codebook/mode data rather than display pixels. Reconstruct it into
// this 480x272-capable RGBA surface at the movie's native source dimensions,
// then bilinear-filter that conventional image during final presentation.
static SceUID g_cinepakResolveColorUid = -1;
static std::uint32_t* g_cinepakResolveColorBuffer = nullptr;
static SceGxmColorSurface g_cinepakResolveColorSurface{};
static SceGxmTexture g_cinepakResolveTexture{};
static SceUID g_cinepakResolveVertexUid = -1;
static SceUID g_cinepakResolveIndexUid = -1;
static azel::DebugTextureVertex* g_cinepakResolveVertices = nullptr;
static std::uint16_t* g_cinepakResolveIndices = nullptr;

// Title NBG0 is decoded once from Azel's exact VRAM/CRAM representation into
// a conventional RGBA surface. Raw Saturn memory remains point-exact during
// decode; SGX performs only the final presentation-scale bilinear sample.
static constexpr unsigned int kTitleDecodedWidth = 704u;
static constexpr unsigned int kTitleDecodedHeight = 448u;
static SceUID g_titleDecodedUid = -1;
static std::uint32_t* g_titleDecodedPixels = nullptr;
static SceGxmTexture g_titleDecodedTexture{};
static bool g_titleDecodedValid = false;

static unsigned int g_movieWidth = 0;
static unsigned int g_movieHeight = 0;
static unsigned int g_movieStridePixels = 0;
static unsigned int g_moviePayloadWidth = 0;
static unsigned int g_moviePayloadHeight = 0;
static bool g_movieUsesCinepakPayload = false;
static bool g_movieUsesVdp2Title = false;
static bool g_movieFrameVisible = false;
static float g_movieVdp2Info[4] = {};
static unsigned int g_movieVdp2Tvmd = 0u;
struct RbgGpuState {
    bool enabled=true;
    unsigned layerEnable=0;
    unsigned backColor=0;
    float parameterFormat[2]{};
    float planesA[16]{}, planesB[16]{}, ctrl[16]{}, plsz = 0.0f;
    std::uint16_t ramctl=0;
    float format[4]{}, transformA[8]{}, transformB[8]{};
    float coefficientA[4]{}, coefficientB[4]{};
    lagi::RbgFixedCoefficient fixedCoefficientA{}, fixedCoefficientB{};
};
static RbgGpuState g_movieRbg0;
static unsigned g_frontendSpriteSlot=0;
static RbgGpuState g_pendingSceneRbg0, g_sceneRbg0;
static constexpr unsigned int kRawVdp2Bytes = 0x81000u;
static constexpr unsigned int kSceneVdp2BlockBytes = 4096u;
static constexpr unsigned int kSceneVdp2BlockCount =
    (kRawVdp2Bytes + kSceneVdp2BlockBytes - 1u) / kSceneVdp2BlockBytes;
#if LAGI_NATIVE_RBG_RESOLVE_REUSE
static lagi::NativeRbgResolveReuse<RbgGpuState,kSceneVdp2BlockCount> g_nativeRbgResolveReuse;
#endif
static unsigned char g_sceneVdp2RawBuffers[2][kRawVdp2Bytes]{};
static unsigned char* g_pendingSceneVdp2Raw = g_sceneVdp2RawBuffers[0];
static unsigned char* g_sceneVdp2Raw = g_sceneVdp2RawBuffers[1];
static std::uint32_t g_sceneVdp2BlockGenerationBuffers[2][kSceneVdp2BlockCount]{};
static std::uint32_t* g_pendingSceneVdp2BlockGenerations =
    g_sceneVdp2BlockGenerationBuffers[0];
static std::uint32_t* g_sceneVdp2BlockGenerations =
    g_sceneVdp2BlockGenerationBuffers[1];
// Producer-owned history. The game thread performs the exact comparison while
// both Azel's source and the staging destination are ordinary cached memory.
// The render thread consumes only the published generation array and therefore
// never scans the entire 528 KiB snapshot merely to discover changed blocks.
alignas(64) static unsigned char g_stagedSceneVdp2RawShadow[kRawVdp2Bytes]{};
static std::uint32_t g_stagedSceneVdp2BlockGenerations[kSceneVdp2BlockCount]{};
static bool g_stagedSceneVdp2RawInitialized = false;
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
static lagi::vdp2_snapshot::CopyDebt g_bgCopyDebt;
#endif
static bool g_pendingSceneVdp2RawDirty = false;
static bool g_pendingSceneRbg0Enabled = false, g_sceneRbg0Enabled = false;
static void* g_sceneVdp2GpuRaw = nullptr;
static std::uint32_t g_uploadedSceneVdp2BlockGenerations[kSceneVdp2BlockCount]{};
static bool g_sceneVdp2GpuRawInitialized = false;
static unsigned int g_profileRbgRawUpdatedBytes = 0u;
static SceUID g_sceneVdp2RawUid = -1;
static SceGxmTexture g_sceneVdp2Texture{};
static SceGxmTexture g_sceneVdp2ByteTexture{};
static bool g_sceneVdp2ByteTextureValid=false;
static bool g_rbgDecodedPagesReady=false;
static bool g_frontendRbgDecodedReady=false;
alignas(64) static unsigned char g_frontendVdp2RawShadow[kRawVdp2Bytes]{};
static std::uint32_t g_frontendVdp2Generations[kSceneVdp2BlockCount]{};
static bool g_frontendVdp2RawInitialized=false;
static SceGxmTexture g_rbgDecodedAtlasTexture{};
static SceGxmTexture g_rbgCoefficientRowsTexture{};
static SceGxmTexture g_rbgCoefficientLookupTexture{};
static bool g_rbgCoefficientLookupReady=false;
static float g_rbgLookupPlaneCode[2]={0.f,1.f};
static SceGxmTexture g_rbgPaletteLutTexture{};
static void* g_rbgPaletteLutPixels=nullptr;
static SceUID g_rbgPaletteLutUid=-1;
static bool g_rbgPaletteLutInitialized=false;
static unsigned char g_rbgPaletteLutSource[0x1000]{};
static void releaseRbgPaletteLut();
static bool prepareRbgPaletteLut(const void* rawTextureData);
static bool g_rbgCoefficientRowsReady=false;
static void releaseRbgCoefficientRows();
static float g_rbgDecodedPlanesA[16]{},g_rbgDecodedPlanesB[16]{};
static void releaseRbgDecodedPages();
static azel::DebugTextureVertex* g_sceneVdp2Vertices = nullptr;
static SceUID g_sceneVdp2VertexUid = -1;
static std::uint16_t* g_sceneVdp2Indices = nullptr;
static SceUID g_sceneVdp2IndexUid = -1;
static constexpr unsigned int kSceneRbg0Width = 352u;
static constexpr unsigned int kSceneRbg0Height = 224u;
static constexpr unsigned int kSceneRbg0Pitch = 384u;
static SceUID g_sceneRbg0ColorUid = -1;
static unsigned int g_sceneGameMode = 0u;
static std::uint32_t* g_sceneRbg0ColorBuffer = nullptr;

static SceGxmColorSurface g_sceneRbg0ColorSurface{};
static SceGxmTexture g_sceneRbg0ResolvedTexture{};
static std::atomic<unsigned int> g_azelColorOffsetEnable{0};
static std::atomic<unsigned int> g_azelColorOffsetSelect{0};
static std::atomic<int> g_azelColorOffsetARed{0};
static std::atomic<int> g_azelColorOffsetAGreen{0};
static std::atomic<int> g_azelColorOffsetABlue{0};
static std::atomic<int> g_azelColorOffsetBRed{0};
static std::atomic<int> g_azelColorOffsetBGreen{0};
static std::atomic<int> g_azelColorOffsetBBlue{0};
static SceUID g_movieFrameSema = -1;
static bool g_movieUploadLogged = false;
static bool g_movieRenderLogged = false;

class MovieFrameGuard {
public:
    MovieFrameGuard()
    {
        locked_ = g_movieFrameSema >= 0 &&
            sceKernelWaitSema(g_movieFrameSema, 1, nullptr) >= 0;
    }

    ~MovieFrameGuard()
    {
        if (locked_)
            sceKernelSignalSema(g_movieFrameSema, 1);
    }

    explicit operator bool() const { return locked_; }

private:
    bool locked_ = false;
};

class MovieRenderSlotGuard {
public:
    MovieRenderSlotGuard()
    {
        if (!g_renderThreadStarted || g_renderFrameFreeSema < 0 ||
            g_renderFrameReadySema < 0) {
            acquired_ = true;
            return;
        }

        acquired_ =
            sceKernelWaitSema(g_renderFrameFreeSema, 1, nullptr) >= 0;
        ownsFreeSlot_ = acquired_;
    }

    ~MovieRenderSlotGuard()
    {
        if (ownsFreeSlot_)
            sceKernelSignalSema(g_renderFrameFreeSema, 1);
    }

    explicit operator bool() const { return acquired_; }

    bool publish()
    {
        if (!acquired_)
            return false;
        if (!ownsFreeSlot_)
            return true;

        if (sceKernelSignalSema(g_renderFrameReadySema, 1) < 0)
            return false;

        // The render thread now owns the slot and will return it after the
        // submitted movie frame has finished using renderer-owned state.
        ownsFreeSlot_ = false;
        return true;
    }

private:
    bool acquired_ = false;
    bool ownsFreeSlot_ = false;
};

static bool g_probeDisplayingGxm = false;
static bool g_preserveLoadingScanout = false;
static bool g_viewerReady = false;
static float g_viewYaw = 0.0f;
static float g_viewPitch = 0.0f;
static float g_viewDistance = 3.0f;

static float g_basicWingViewCenter[3]{};
static float g_basicWingFitDistance = 3.0f;
static float g_staticRoomViewCenter[3]{};
static float g_staticRoomFitDistance = 3.0f;

// First playable-town runtime slice. The recovered Edge transform is kept
// mutable here instead of baking movement into the reconstructed room mesh.
static bool g_townPlayerReady = false;
static bool g_pendingScenePlayerPresent = false;
static bool g_scenePlayerPresent = false;
static bool g_townCameraReady = false;

static float g_townPlayerPosition[3]{};
static float g_townPlayerYaw = 0.0f;
static float g_townCameraPosition[3]{};
static float g_townCameraRawPosition[3]{};
static float g_townCameraTarget[3]{};
static float g_townCameraUp[3]{};
static float g_townCameraYaw = 0.0f;
static float g_townCameraPitch = 0.0f;
static float g_townCameraDistance = 0.0f;
static float g_nativeSceneNearPlane = 0.0f;
static float g_nativeSceneFarPlane = 0.0f;
static bool g_nativeSceneViewValid = false;
static float g_nativeSceneViewMatrix[12]{};
static float g_azelProjectionFovDegrees = 80.0f;
static bool g_townPlayerGrounded = false;
static unsigned int g_townCollisionContacts = 0;
static unsigned int g_townEdgeAnimation = 0;
static unsigned int g_townEdgeAnimationFrame = 0;
static unsigned int g_townEdgePreviousAnimation = 0;
static unsigned int g_townEdgePreviousFrame = 0;
static float g_townEdgeTransition = 1.0f;

// Game-thread presentation staging. presentation_set_* only writes these fields.
// presentation_publish_frame() atomically defines the serial frame boundary by copying
// them into the renderer-owned state above. This avoids a future render thread
// reading task-owned state while the next Azel frame is mutating it.
static float g_pendingTownPlayerPosition[3]{};
static float g_pendingTownPlayerYaw = 0.0f;
static float g_pendingTownCameraPosition[3]{};
static float g_pendingTownCameraRawPosition[3]{};
static float g_pendingTownCameraTarget[3]{};
static float g_pendingTownCameraUp[3]{};
static float g_pendingTownCameraYaw = 0.0f;
static float g_pendingTownCameraPitch = 0.0f;
static float g_pendingTownCameraDistance = 0.0f;
static float g_pendingNativeSceneNearPlane = 0.0f;
static float g_pendingNativeSceneFarPlane = 0.0f;
static bool g_pendingNativeSceneViewValid = false;
static float g_pendingNativeSceneViewMatrix[12]{};
#if LAGI_GROUND_PROJECTION_TRACE
struct GroundProjectionTraceState {
    int widthPx=0,heightPx=0;
    std::uint32_t producerFrame=0;
};
static GroundProjectionTraceState g_pendingGroundProjection{},g_groundProjection{};
#endif
static bool g_pendingTownPlayerGrounded = false;
static unsigned int g_pendingTownCollisionContacts = 0;
static unsigned int g_pendingTownEdgeAnimation = 0;
static unsigned int g_pendingTownEdgeAnimationFrame = 0;
static unsigned int g_pendingTownEdgePreviousAnimation = 0;
static unsigned int g_pendingTownEdgePreviousFrame = 0;
static float g_pendingTownEdgeTransition = 1.0f;
static bool g_pendingTownPresentationValid = false;
static unsigned int g_pendingSceneGameMode = 0u;
static unsigned int g_pendingNativeFrameVblanks = 2u;
static unsigned int g_nativeFrameVblanks = 2u;
static int g_pendingViewMode = 7;
static unsigned int g_pendingProfileTasksUs = 0u;
static unsigned int g_pendingProfileGameWaitUs = 0u;

static constexpr std::size_t kVdp2TextSnapshotBytes = 0x80000u;
static constexpr std::size_t kVdp2CramSnapshotBytes = 0x1000u;
static lagi::vdp2_snapshot::TextBanks<kVdp2TextSnapshotBytes,kVdp2CramSnapshotBytes> g_textBanks;
#if LAGI_TEXT_BANK_TRIAL
static bool g_textExchanged=false;
static unsigned g_textBlocks=0, g_textUs=0, g_bridgeUs=0;
#endif

static bool g_pendingVdp2TextValid = false;
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
// Producer-only debt between the logical pending and published text arrays.
// Frontend writes to published text invalidate this debt under the slot.
static lagi::vdp2_dirty::Mask g_textPublishDebt{{~std::uint64_t{0},~std::uint64_t{0},1}};
static lagi::vdp2_dirty::ScanPolicy g_textScanPolicy;
static bool g_textStageInitialized=false;
#endif
static lagi::MenuNbg2State g_pendingMenuNbg2{},g_menuNbg2{};
static lagi::Vdp2SpriteColorState g_pendingSpriteColor{},g_spriteColor{};
static lagi::NativeVdp1ControlMailbox g_pendingVdp1Control;
static lagi::NativeVdp1PublishedControl g_sceneVdp1Control{};
// Written under the frame-slot protocol; read only after reacquiring it.
static lagi::NativeVdp1RetentionReceipt g_sceneVdp1Receipt{};
static std::uint32_t nativeSpriteMetadata(std::uint32_t rgba,unsigned code) {
    if(!LAGI_VDP2_SPRITE_COMPOSITE)return rgba;
    return (g_spriteColor.spctl&15)==0 ? lagi::spriteType0Metadata(rgba,code)
        : lagi::spriteType3Metadata(rgba,code);
}
static void releaseSpriteComposite();
static bool g_vdp2TextValid = false;
static unsigned int g_pendingVdp2MenuId = 0u;
static unsigned int g_vdp2MenuId = 0u;
static bool g_pendingVdp2SaveLayout = false;
static bool g_vdp2SaveLayout = false;
static int g_pendingVdp2MenuScroll[6]{};
static int g_vdp2MenuScroll[6]{};

static constexpr std::size_t kVdp2LineScrollBytes = 0x400u;
static std::uint8_t g_pendingVdp2LineScroll[kVdp2LineScrollBytes]{};
static std::uint8_t g_vdp2LineScroll[kVdp2LineScrollBytes]{};

// Script-owned town fade command. The game thread stages commands here; the
// completed-frame publish copies them across the render handoff. This remains
// separate from VDP2 layer selection because Azel's primary scene fade is a
// full-presentation effect.

static int g_pendingSceneColorOffset[3]{};
static int g_sceneColorOffset[3]{};

static int g_viewMode = 7;
#if defined(LAGI_FULLRES) && LAGI_FULLRES
static constexpr bool g_halfResolution = false;
#else
static constexpr bool g_halfResolution = true;
#endif
// Compact timing HUD used for capture/video analysis of the game/render split.
// Hidden by default; Select toggles it at runtime.
static bool g_showThreadTimingOsd = false;
// Retain the larger legacy diagnostics in code, but keep them inaccessible
// during normal play. Logs/status collection remain active.
static constexpr bool kShowTownDiagnostics = false;
static unsigned int g_basicWingAnimationFrame = 0;

static Vdp1ModelSource basicWingVdp1Source()
{
    Vdp1ModelSource source{};
    source.vertices = g_basicWingCpuMesh.vertices.data();
    source.lightingVertices = g_basicWingCpuMesh.lightingVertices.data();
    source.vertexCount = g_basicWingCpuMesh.vertices.size();
    source.polygons = g_basicWingCpuMesh.polygonRecords.data();
    source.gouraud555 = g_basicWingCpuMesh.gouraud555.data();
    source.polygonCount = g_basicWingCpuMesh.polygons;
    source.textures = g_basicWingCpuMesh.decodedTextureData.data();
    source.textureCount = g_basicWingCpuMesh.decodedTextureData.size();
    source.polygonTextureIndices = g_basicWingCpuMesh.polygonTextureIndices.data();
    source.polygonTextureIndexCount = g_basicWingCpuMesh.polygonTextureIndices.size();
    return source;
}

static Vdp1ModelSource staticRoomVdp1Source(bool authenticCamera)
{
    Vdp1ModelSource source{};
    source.vertices = authenticCamera
        ? g_staticRoomCpuMesh.worldVertices.data()
        : g_staticRoomCpuMesh.vertices.data();
    source.lightingVertices = authenticCamera
        ? g_staticRoomCpuMesh.worldLightingVertices.data()
        : g_staticRoomCpuMesh.lightingVertices.data();
    source.vertexCount = authenticCamera
        ? g_staticRoomCpuMesh.worldVertices.size()
        : g_staticRoomCpuMesh.vertices.size();
    source.polygons = g_staticRoomCpuMesh.polygonRecords.data();
    source.gouraud555 = g_staticRoomCpuMesh.gouraud555.data();
    source.polygonCount = g_staticRoomCpuMesh.polygons;

    if (g_staticRoomCpuMesh.texturesFullyResolved) {
        source.textures = g_staticRoomCpuMesh.decodedTextureData.data();
        source.textureCount = g_staticRoomCpuMesh.decodedTextureData.size();
        source.polygonTextureIndices =
            g_staticRoomCpuMesh.polygonTextureIndices.data();
        source.polygonTextureIndexCount =
            g_staticRoomCpuMesh.polygonTextureIndices.size();
    }

    return source;
}

static bool g_presentClockInitialized = false;
static unsigned int g_lastPresentVcount = 0;
constexpr unsigned kUnknownFieldScene = ~0u;
struct FlightTimingContext {
    unsigned area = kUnknownFieldScene;
    unsigned phase = 0u;
    bool operator==(const FlightTimingContext& other) const {
        return area == other.area && phase == other.phase;
    }
};
static FlightTimingContext g_pendingFlightTimingContext, g_flightTimingContext;

struct FlightSubmissionProfile {
    std::uint64_t epoch = 0u;
    std::uint64_t preflightUs = 0u;
    std::uint64_t residentPrepareUs = 0u;
    std::uint64_t restoreXYZUs = 0u;
    unsigned audits = 0u;
    unsigned forcedRuns = 0u;
    unsigned fallbackRuns = 0u;
    unsigned restoredXYZ = 0u;
    unsigned restoredUV = 0u;
};
static FlightSubmissionProfile g_flightSubmissionProfile;

// Defined below with the textured-viewer helpers; shutdown() needs it earlier.
static void freeVdp1Textures(bool releaseArena = false);
static void freeMovieResources();
static void updateLiveTownAzelLighting();
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
static void releaseGpuCorners();
static void prepareGpuCorners();
static void compareGpuCorners();
#if LAGI_NATIVE_GPU_LIGHTING_AB
static bool useIndependentLighting();
#endif
#endif
#if LAGI_NATIVE_INDEXED_LIGHTING_AUDIT
static void measureIndexedLighting();
#endif
static bool ensureVdp2UiGpuBuffers();
static int viewerRenderWidth();
static int viewerRenderHeight();
static int viewerRenderPitch();

static void waitForPresentSlot(unsigned int intervalVblanks)
{
    // The Vita display scans at 60 Hz. Queueing with NEXTFRAME makes the
    // buffer become front on the following vblank. Pre-wait only N-1 ticks
    // since the previous scanout. Native menus request1; gameplay requests2.
    // Rendering time already consumed counts toward that interval.
    const unsigned int preQueueVblanks=intervalVblanks>0u ? intervalVblanks-1u : 1u;
    unsigned int now =
        static_cast<unsigned int>(sceDisplayGetVcount());

    if (!g_presentClockInitialized) {
        g_lastPresentVcount = now;
        g_presentClockInitialized = true;
    }

    while (static_cast<unsigned int>(
               now - g_lastPresentVcount) < preQueueVblanks) {
        sceDisplayWaitVblankStart();
        now = static_cast<unsigned int>(
            sceDisplayGetVcount());
    }
}

static void waitFor30HzPresentSlot()
{
    waitForPresentSlot(2u);
}

static void markPresented()
{
    g_lastPresentVcount =
        static_cast<unsigned int>(sceDisplayGetVcount());
    g_presentClockInitialized = true;
}

static void recordFlightPresentation(
    bool nativeField, std::uint64_t nowUs, unsigned int postRenderUs = 0u)
{
    struct ContextTotals {
        FlightTimingContext context{};
        bool boundary = false;
        unsigned intervals = 0u, late = 0u, early = 0u, maxVblanks = 0u;
        std::uint64_t totalUs = 0u, maxUs = 0u;

        void add(unsigned vblanks, std::uint64_t intervalUs) {
            ++intervals;
            late += vblanks > 2u;
            early += vblanks < 2u;
            maxVblanks = std::max(maxVblanks, vblanks);
            totalUs += intervalUs;
            maxUs = std::max(maxUs, intervalUs);
        }
    };
    struct Window {
        std::uint64_t lastUs = 0u, lastFrame = 0u, totalUs = 0u, maxUs = 0u;
        std::uint64_t totalPreRender = 0u, totalPostRender = 0u;
        std::uint64_t totalPublish = 0u, totalPresent = 0u;
        unsigned int lastVcount = 0u, intervals = 0u;
        unsigned int over2Vblanks = 0u, maxVblanks = 0u;
        FlightTimingContext lastContext{};
        std::array<ContextTotals, 12> contexts{};
        unsigned contextCount = 0u;
        ContextTotals overflow{};
        int mode = -1;
    };
    static Window window;
    const auto reportContexts = [&] {
        const auto report = [&](const ContextTotals& totals, bool overflow) {
            logging::writef(
                "[FlightDeadlineContext] mode=%d area=%u sub=%u phase=%u boundary=%u overflow=%u "
                "intervals=%u late=%u early=%u maxVblanks=%u totalUs=%llu maxUs=%llu frame=%llu processUs=%llu\n",
                window.mode, totals.context.area >> 16, totals.context.area & 0xffffu,
                totals.context.phase, unsigned(totals.boundary), unsigned(overflow),
                totals.intervals, totals.late, totals.early, totals.maxVblanks,
                static_cast<unsigned long long>(totals.totalUs),
                static_cast<unsigned long long>(totals.maxUs),
                static_cast<unsigned long long>(window.lastFrame),
                static_cast<unsigned long long>(window.lastUs));
        };
        for (unsigned i = 0; i < window.contextCount; ++i)
            report(window.contexts[i], false);
        if (window.overflow.intervals)
            report(window.overflow, true);
        window.contextCount = 0u;
        window.overflow = {};
    };
#if LAGI_FIELD_MOTION_TRACE
    static lagi::MotionCadence<12,24> motion;
    static unsigned motionBudget=24;
    if(!nativeField || !g_nativeSceneViewValid)motion.reset();
    else if(motionBudget) {
        std::array<std::int32_t,12> view{};
        std::array<std::int32_t,24> rbg{};
        static_assert(sizeof(view)==sizeof(g_nativeSceneViewMatrix));
        std::memcpy(view.data(),g_nativeSceneViewMatrix,sizeof(view));
        // Compare transform/coefficient words exactly, without float equality
        // or hashing. This does not inspect mutable Azel memory or GPU memory.
        if(g_sceneRbg0Enabled) {
            std::memcpy(rbg.data(),g_sceneRbg0.transformA,32);
            std::memcpy(rbg.data()+8,g_sceneRbg0.transformB,32);
            std::memcpy(rbg.data()+16,g_sceneRbg0.coefficientA,16);
            std::memcpy(rbg.data()+20,g_sceneRbg0.coefficientB,16);
        }
        const unsigned key=unsigned(g_viewMode)*2+(g_sceneRbg0Enabled?1u:0u);
        const auto serial=azel_bridge::published_frame_number();
        if(motion.add(key,serial,nowUs,view,rbg)) {
            const auto& s=motion.summary;
            logging::writef(
                "[FieldSnapshot] diagnostic=1 key=%u serial=%llu intervals=%u minUs=%llu maxUs=%llu meanUs=%llu viewRepeated=%u rbgRepeated=%u viewChangedRbgRepeated=%u serialGaps=%u\n",
                key,(unsigned long long)serial,s.intervals,(unsigned long long)s.minUs,
                (unsigned long long)s.maxUs,(unsigned long long)(s.totalUs/s.intervals),
                s.aRepeated,s.bRepeated,s.aChangedBRepeated,s.serialGaps);
            --motionBudget;motion.nextWindow();
        }
    }
#endif
    if (!nativeField || window.mode != g_viewMode) {
        reportContexts();
        window = {};
        window.mode = g_viewMode;
    }
    if (!nativeField)
        return;
    // Window reset/first publication has no previous presentation endpoint.
    // Retain slow-frame evidence even when no interval can be classified yet.
    // This also ties renderer outliers to their actual presentation endpoint
    // rather than trying to align two independent 120-frame windows later.
    const std::uint64_t intervalUs = window.lastUs != 0u
        ? nowUs - window.lastUs : 0u;
    const unsigned int intervalVblanks = window.lastUs != 0u
        ? g_lastPresentVcount - window.lastVcount : 0u;
    const bool contextBoundary = !(window.lastContext == g_flightTimingContext);
    const std::uint64_t accountedUs =
        static_cast<std::uint64_t>(g_profileRenderUs) + postRenderUs + g_profilePresentUs;
    const std::uint64_t preRenderUs = intervalUs > accountedUs ? intervalUs - accountedUs : 0u;
    if (g_profileRenderUs > 30000u || intervalVblanks > 2u) {
        logging::writef(
            "[FlightPresentOutlier] mode=%u baseline=%u render=%uus "
            "build=%uus interval=%lluus vblanks=%u present=%uus "
            "rebuild=%u rbg=%u cpuprep=%u submit=%u compose=%u "
            "gxmend=%u gxmfinish=%u rbgPrep=%u rbgResolve=%u "
            "light=%u primaryTests=%u primaryReuses=%u transientMax=%u transientTests=%u transientHits=%u transientReuses=%u "
            "gourPrep=%u polys=%u spriteDraws=%u spritePixels=%llu "
            "fadeR=%d fadeG=%d fadeB=%d frame=%llu scene=%u processUs=%llu "
            "area=%u sub=%u phase=%u prevArea=%u prevSub=%u prevPhase=%u "
            "tasksUs=%u gameWaitUs=%u publishUs=%u preRenderUs=%llu postRenderUs=%u\n",
            static_cast<unsigned int>(g_viewMode), window.lastUs != 0u ? 1u : 0u,
            g_profileRenderUs, g_profileBuildUs,
            static_cast<unsigned long long>(intervalUs), intervalVblanks,
            g_profilePresentUs, g_liveTownStaticRebuilt ? 1u : 0u,
            g_sceneRbg0Enabled ? 1u : 0u,
            g_profileRenderCpuPrepUs, g_profileSubmitUs, g_profileComposeUs,
            g_profileGxmEndSceneUs, g_profileGxmFinishUs,
            g_profileRbgPrepareUs, g_profileRbgResolveUs,
            g_profileLightingUs, g_profilePrimaryCornerTests,
            g_profilePrimaryCornerReuses, g_profileTransientMaxPerPolygon,
            g_profileTransientCornerTests, g_profileTransientCornerHits,
            g_profileTransientCornerReuses,
            g_profileGouraudPrepUs,
            static_cast<unsigned>(g_sceneCpuMesh.polygonRecords.size()),
            g_profileSprites.draws,
            static_cast<unsigned long long>(g_profileSprites.bboxPixels),
            g_sceneColorOffset[0], g_sceneColorOffset[1], g_sceneColorOffset[2],
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            unsigned(g_sceneGameMode),static_cast<unsigned long long>(nowUs),
            g_flightTimingContext.area >> 16, g_flightTimingContext.area & 0xffffu,
            g_flightTimingContext.phase, window.lastContext.area >> 16,
            window.lastContext.area & 0xffffu, window.lastContext.phase,
            g_profileTasksUs, g_profileGameWaitUs, g_profileFramePublishUs,
            static_cast<unsigned long long>(preRenderUs), postRenderUs);
        logging::writef(
            "[FlightPresentSubmit] frame=%llu epoch=%llu auditHits=%u forcedRuns=%u "
            "fallbackRuns=%u restoredXYZ=%u restoredUV=%u preflightUs=%llu "
            "residentPrepareUs=%llu restoreXYZUs=%llu gourPayloadUs=%u gourIndexUs=%u gourDrawUs=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            static_cast<unsigned long long>(g_flightSubmissionProfile.epoch),
            g_flightSubmissionProfile.audits, g_flightSubmissionProfile.forcedRuns,
            g_flightSubmissionProfile.fallbackRuns, g_flightSubmissionProfile.restoredXYZ,
            g_flightSubmissionProfile.restoredUV,
            static_cast<unsigned long long>(g_flightSubmissionProfile.preflightUs),
            static_cast<unsigned long long>(g_flightSubmissionProfile.residentPrepareUs),
            static_cast<unsigned long long>(g_flightSubmissionProfile.restoreXYZUs),
            g_profileGouraudPayloadUs, g_profileGouraudIndexUs, g_profileGouraudDrawUs);
    }
    if (window.lastUs != 0u) {
        const std::uint64_t intervalUs = nowUs - window.lastUs;
        const unsigned int vblanks = g_lastPresentVcount - window.lastVcount;
        ++window.intervals;
        window.totalUs += intervalUs;
        window.maxUs = std::max(window.maxUs, intervalUs);
        window.maxVblanks = std::max(window.maxVblanks, vblanks);
        window.over2Vblanks += vblanks > 2u;
        window.totalPreRender += preRenderUs;
        window.totalPostRender += postRenderUs;
        window.totalPublish += g_profileFramePublishUs;
        window.totalPresent += g_profilePresentUs;
        unsigned i = 0u;
        while (i < window.contextCount &&
               (!(window.contexts[i].context == g_flightTimingContext) ||
                window.contexts[i].boundary != contextBoundary))
            ++i;
        if (i < window.contexts.size()) {
            if (i == window.contextCount) {
                window.contexts[i] = {g_flightTimingContext, contextBoundary};
                ++window.contextCount;
            }
            window.contexts[i].add(vblanks, intervalUs);
        } else {
            window.overflow.add(vblanks, intervalUs);
        }
    }
    window.lastUs = nowUs;
    window.lastFrame = azel_bridge::published_frame_number();
    window.lastVcount = g_lastPresentVcount;
    window.lastContext = g_flightTimingContext;
    if (window.intervals == 120u) {
        logging::writef(
            "[FlightPresentWindow] mode=%u intervals=%u mean=%lluus max=%lluus "
            "fpsMilli=%llu over2Vblanks=%u maxVblanks=%u "
            "preRender=%lluus postRender=%lluus publish=%lluus present=%lluus frame=%llu scene=%u processUs=%llu\n",
            static_cast<unsigned int>(window.mode), window.intervals,
            static_cast<unsigned long long>(window.totalUs / window.intervals),
            static_cast<unsigned long long>(window.maxUs),
            static_cast<unsigned long long>(
                window.totalUs ? 1000000000ull * window.intervals / window.totalUs : 0u),
            window.over2Vblanks, window.maxVblanks,
            static_cast<unsigned long long>(window.totalPreRender / window.intervals),
            static_cast<unsigned long long>(window.totalPostRender / window.intervals),
            static_cast<unsigned long long>(window.totalPublish / window.intervals),
            static_cast<unsigned long long>(window.totalPresent / window.intervals),
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            unsigned(g_sceneGameMode),static_cast<unsigned long long>(nowUs));
        reportContexts();
        // Retain the endpoint so the next window includes the following
        // interval, including any work or logging between these presents.
        window.intervals = window.over2Vblanks = window.maxVblanks = 0u;
        window.totalUs = window.maxUs = 0u;
        window.totalPreRender = window.totalPostRender = 0u;
        window.totalPublish = window.totalPresent = 0u;
    }
}

static void fill(std::uint32_t color)
{
    std::uint32_t* buffer = g_frameBuffer[g_drawBuffer];
    if (!buffer) return;
    for (int y = 0; y < kHeight; ++y) {
        std::uint32_t* row = buffer + y * kPitch;
        for (int x = 0; x < kWidth; ++x) row[x] = color;
    }
}

static const std::uint8_t* glyph(char c)
{
    static const std::uint8_t blank[7] = {0,0,0,0,0,0,0};
    static const std::uint8_t letters[26][7] = {
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
        {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
        {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
        {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
        {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
    };
    static const std::uint8_t digits[10][7] = {
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14}
    };
    static const std::uint8_t colon[7] = {0,4,4,0,4,4,0};
    static const std::uint8_t dash[7]  = {0,0,0,31,0,0,0};
    static const std::uint8_t slash[7] = {1,2,2,4,8,8,16};
    static const std::uint8_t dot[7]   = {0,0,0,0,0,6,6};
    static const std::uint8_t lbr[7]   = {14,8,8,8,8,8,14};
    static const std::uint8_t rbr[7]   = {14,2,2,2,2,2,14};

    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c == ':') return colon;
    if (c == '-') return dash;
    if (c == '/') return slash;
    if (c == '.') return dot;
    if (c == '[') return lbr;
    if (c == ']') return rbr;
    return blank;
}

static void drawChar(int x, int y, char c, std::uint32_t color, int scale = 2)
{
    const std::uint8_t* rows = glyph(c);
    for (int gy = 0; gy < 7; ++gy) {
        for (int gx = 0; gx < 5; ++gx) {
            if (!(rows[gy] & (1u << (4 - gx)))) continue;
            for (int sy = 0; sy < scale; ++sy) {
                const int py = y + gy * scale + sy;
                if (py < 0 || py >= kHeight) continue;
                for (int sx = 0; sx < scale; ++sx) {
                    const int px = x + gx * scale + sx;
                    if (px >= 0 && px < kWidth)
                        g_frameBuffer[g_drawBuffer][py * kPitch + px] = color;
                }
            }
        }
    }
}

static void drawText(int x, int y, const char* text, std::uint32_t color, int scale = 2)
{
    if (!text) return;
    const int advance = 6 * scale;
    for (const char* p = text; *p; ++p) {
        drawChar(x, y, *p, color, scale);
        x += advance;
        if (x > kWidth - advance) break;
    }
}

// 4:3 nearest-neighbour enlargement for the 5x7 debug font. This makes the
// scale-1 UI roughly 33% larger without changing the scale-2 title font.
static void drawCharSmall(int x, int y, char c, std::uint32_t color)
{
    const std::uint8_t* rows = glyph(c);
    for (int gy = 0; gy < 7; ++gy) {
        const int py = y + gy;
        if (py < 0 || py >= kHeight)
            continue;
        for (int gx = 0; gx < 5; ++gx) {
            if (!(rows[gy] & (1u << (4 - gx))))
                continue;
            const int px = x + gx;
            if (px >= 0 && px < kWidth)
                g_frameBuffer[g_drawBuffer][py * kPitch + px] = color;
        }
    }
}

static void drawTextSmall(int x, int y, const char* text, std::uint32_t color)
{
    if (!text) return;
    static constexpr int advance = 6;
    for (const char* p = text; *p; ++p) {
        drawCharSmall(x, y, *p, color);
        x += advance;
        if (x > kWidth - advance)
            break;
    }
}

static int measureFrontendText(const char* text)
{
    return lagi::frontend::font().ready() ? lagi::frontend::font().measure(text) :
        (text ? static_cast<int>(std::strlen(text))*6 : 0);
}

static void drawFrontendText(int x,int y,const char* text,std::uint32_t color)
{
    const auto& font=lagi::frontend::font();
    if(font.ready())font.draw(g_frameBuffer[g_drawBuffer],kWidth,kHeight,kPitch,x,y,text,color);
    else drawTextSmall(x,y,text,color);
}

static void drawFrontendLoading()
{
    const auto& font=lagi::frontend::font();
    const int height=font.ready()?lagi::frontend::LatinFont::height:7;
    drawFrontendText(kWidth-16-measureFrontendText("Loading..."),kHeight-14-height,
        "Loading...",0xFFFFFFFFu);
}

static void drawCharSmallToBuffer(
    std::uint32_t* buffer,
    int pitch,
    int x,
    int y,
    char c,
    std::uint32_t color)
{
    if (!buffer)
        return;

    const std::uint8_t* rows = glyph(c);
    const int width = g_halfResolution ? (kWidth / 2) : kWidth;
    const int height = g_halfResolution ? (kHeight / 2) : kHeight;
    for (int gy = 0; gy < 7; ++gy) {
        const int py = y + gy;
        if (py < 0 || py >= height)
            continue;
        for (int gx = 0; gx < 5; ++gx) {
            if (!(rows[gy] & (1u << (4 - gx))))
                continue;
            const int px = x + gx;
            if (px >= 0 && px < width)
                buffer[py * pitch + px] = color;
        }
    }
}

static void drawTextSmallToBuffer(
    std::uint32_t* buffer,
    int pitch,
    int x,
    int y,
    const char* text,
    std::uint32_t color)
{
    if (!buffer || !text)
        return;

    static constexpr int advance = 6;
    const int width = g_halfResolution ? (kWidth / 2) : kWidth;
    for (const char* p = text; *p; ++p) {
        drawCharSmallToBuffer(buffer, pitch, x, y, *p, color);
        x += advance;
        if (x > width - advance)
            break;
    }
}

static int viewerRenderWidth();
static int viewerRenderHeight();

static const char* viewerModeLabel(int mode)
{
    switch (mode) {
    case 7:  return "FULL";
    case 8:  return "TEXTURES";
    case 10: return "GREYSCALE LIGHTING";
    case 12: return "COLOR LIGHTING";
    case 13: return "VDP1 RAW";
    case 14: return "VDP1 / COMPOSITE SPLIT";
    case 15: return "VDP1 / RBG0 OWNER";
    case 16: return "RBG0 / NO VDP1 UNDERLAY";
    case 17: return "RBG0 SECOND SOURCE";
    case 18: return "GARIL: CLIFF DEPTH BYPASS";
    case 19: return "GARIL: SKIP NBG0";
    case 20: return "VDP1 ORDER: CIRCLE FIRST";
    case 21: return "VDP1 CIRCLE Y: ZERO";
    case 22: return "VDP1 CIRCLE Y: -0.015";
    case 23: return "VDP1 CIRCLE Y: -0.030";
    case 24: return "CIRCLE DEPTH A/B";
    case 9:  return "QUADS";
    case 11: return "WIRES";
    default: return "";
    }
}

static void drawViewerModeOverlay(
    std::uint32_t* buffer,
    int pitch,
    int mode)
{
    if (mode == 7 || !buffer)
        return;
    const char* label = viewerModeLabel(mode);
    if (!label[0])
        return;
    static constexpr int marginX = 8;
    static constexpr int marginY = 8;
    const auto& font = lagi::frontend::font();
    const int height = font.ready() ? lagi::frontend::LatinFont::height : 7;
    const int y = viewerRenderHeight() - marginY - height;

    // The native ASCII.CGZ font is the primary diagnostic label; the small
    // built-in face remains only a fallback when that resource is unavailable.
    if (font.ready()) {
        font.draw(buffer, viewerRenderWidth(), viewerRenderHeight(), pitch,
            marginX + 1, y + 1, label, 0xFF000000u);
        font.draw(buffer, viewerRenderWidth(), viewerRenderHeight(), pitch,
            marginX, y, label, 0xFFFFFFFFu);
    } else {
        drawTextSmallToBuffer(buffer, pitch, marginX + 1, y + 1,
            label, 0xFF000000u);
        drawTextSmallToBuffer(buffer, pitch, marginX, y,
            label, 0xFFFFFFFFu);
    }
}

// Forward declarations used by the decoded title cache helpers below.
static void* probeCdramAlloc(unsigned int size, unsigned int attribs, SceUID* uid);
#if LAGI_VDP1_RETAIN_COLOR_PROBE
static bool g_vdp1RetainColorProbePassed=false;
static void runVdp1RetainedColorProbe();
#endif
static void* probeGpuAlloc(
    unsigned int size,
    unsigned int attribs,
    SceUID* uid);
static void freeMovieMappedBlock(SceUID& uid, void*& memory);
#include "neptune_geometry_arena.inc"

static bool ensureDitherOffsetsTexture()
{
#if LAGI_DITHER_LOOKUP
    if (!kStochastic || g_ditherOffsetsPixels)
        return true;
    // A power-of-two 2x2 swizzled texture has four Morton-ordered texels:
    // (0,0), (1,0), (0,1), (1,1). No linear-row padding is needed.
    g_ditherOffsetsPixels = probeGpuAlloc(
        4u * sizeof(std::uint32_t), SCE_GXM_MEMORY_ATTRIB_READ,
        &g_ditherOffsetsUid);
    if (!g_ditherOffsetsPixels)
        return false;
    auto* offsets = static_cast<std::uint32_t*>(g_ditherOffsetsPixels);
    // F16F16_GR: R is the low halfword, G is the high halfword. These encode
    // (-.25,-.5), (0,.25), (.25,0), (-.5,-.25) without UNORM rounding.
    offsets[0] = 0xB800B400u;
    offsets[1] = 0x34000000u;
    offsets[2] = 0x00003400u;
    offsets[3] = 0xB400B800u;
    if (sceGxmTextureInitSwizzled(
            &g_ditherOffsetsTexture, g_ditherOffsetsPixels,
            SCE_GXM_TEXTURE_FORMAT_F16F16_GR, 2, 2, 0) < 0) {
        freeMovieMappedBlock(g_ditherOffsetsUid, g_ditherOffsetsPixels);
        return false;
    }
    sceGxmTextureSetMinFilter(&g_ditherOffsetsTexture, SCE_GXM_TEXTURE_FILTER_POINT);
    sceGxmTextureSetMagFilter(&g_ditherOffsetsTexture, SCE_GXM_TEXTURE_FILTER_POINT);
    sceGxmTextureSetUAddrMode(&g_ditherOffsetsTexture, SCE_GXM_TEXTURE_ADDR_REPEAT);
    sceGxmTextureSetVAddrMode(&g_ditherOffsetsTexture, SCE_GXM_TEXTURE_ADDR_REPEAT);
#endif
    return true;
}
static std::uint32_t vdp2Rgb555ToAbgr(std::uint16_t color);

static std::uint16_t readVdp2Be16(
    const std::uint8_t* bytes,
    std::size_t offset)
{
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes[offset]) << 8) |
        static_cast<std::uint16_t>(bytes[offset + 1]));
}


static bool ensureTitleDecodedTexture()
{
    if (g_titleDecodedPixels)
        return true;

    const unsigned int bytes =
        kTitleDecodedWidth * kTitleDecodedHeight *
        sizeof(std::uint32_t);
    g_titleDecodedPixels = static_cast<std::uint32_t*>(
        probeGpuAlloc(
            bytes,
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_titleDecodedUid));
    if (!g_titleDecodedPixels)
        return false;

    if (sceGxmTextureInitLinear(
            &g_titleDecodedTexture,
            g_titleDecodedPixels,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
            kTitleDecodedWidth,
            kTitleDecodedHeight,
            0) < 0) {
        void* pixels = g_titleDecodedPixels;
        freeMovieMappedBlock(g_titleDecodedUid, pixels);
        g_titleDecodedPixels = nullptr;
        return false;
    }

    sceGxmTextureSetMinFilter(
        &g_titleDecodedTexture, SCE_GXM_TEXTURE_FILTER_LINEAR);
    sceGxmTextureSetMagFilter(
        &g_titleDecodedTexture, SCE_GXM_TEXTURE_FILTER_LINEAR);
    return true;
}

static bool updateTitleDecodedTexture(
    const unsigned char* vram,
    const unsigned char* cram)
{
    if (!vram || !cram || !ensureTitleDecodedTexture())
        return false;

    // The title NBG0 artwork is static for the lifetime of this front-end
    // resource set. Dynamic PRESS START/menu text and selectors are separate
    // VDP2/VDP1 layers, so unrelated VRAM changes must not rebuild 704x448.
    if (g_titleDecodedValid)
        return true;

    for (unsigned int y = 0; y < kTitleDecodedHeight; ++y) {
        const unsigned int patternY = y >> 4;
        const unsigned int py = y & 15u;
        const unsigned int cellY = py >> 3;
        const unsigned int inCellY = py & 7u;

        for (unsigned int x = 0; x < kTitleDecodedWidth; ++x) {
            const unsigned int planeX =
                x >= 512u ? x - 512u : x;
            const unsigned int planeBase =
                x >= 512u ? 0x10800u : 0x10000u;
            const unsigned int patternX = planeX >> 4;
            const unsigned int patternAddress =
                planeBase + (patternY * 32u + patternX) * 2u;
            const std::uint16_t patternName =
                readVdp2Be16(vram, patternAddress);

            // Title: PNB=1, CNSM=1, CHSZ=1. Each 16x16 pattern is four
            // consecutive 8x8 cells, 8bpp, with the dot value selecting
            // Azel's 256-entry TITLEE palette at CRAM 0.
            const unsigned int characterNumber =
                static_cast<unsigned int>(patternName & 0x0FFFu) * 4u;
            const unsigned int px = planeX & 15u;
            const unsigned int cellX = px >> 3;
            const unsigned int cellIndex = cellX + cellY * 2u;
            const unsigned int dotAddress =
                characterNumber * 32u +
                cellIndex * 64u +
                inCellY * 8u +
                (px & 7u);
            const unsigned int paletteEntry =
                static_cast<unsigned int>(vram[dotAddress & 0x7FFFFu]);
            const std::uint16_t color =
                readVdp2Be16(cram, paletteEntry * 2u);
            g_titleDecodedPixels[
                y * kTitleDecodedWidth + x] =
                vdp2Rgb555ToAbgr(color);
        }
    }

    g_titleDecodedValid = true;

    static bool logged = false;
    if (!logged) {
        logging::writef(
            "[VDP2Title] decoded %ux%u RGBA cache; SGX LINEAR presentation\n",
            kTitleDecodedWidth,
            kTitleDecodedHeight);
        logged = true;
    }
    return true;
}

static std::uint32_t vdp2Rgb555ToAbgr(std::uint16_t color)
{
    const std::uint32_t r =
        static_cast<std::uint32_t>(color & 0x1Fu) * 255u / 31u;
    const std::uint32_t g =
        static_cast<std::uint32_t>((color >> 5) & 0x1Fu) * 255u / 31u;
    const std::uint32_t b =
        static_cast<std::uint32_t>((color >> 10) & 0x1Fu) * 255u / 31u;
    return 0xFF000000u | (b << 16) | (g << 8) | r;
}


static std::uint32_t decodeVdp2Chsz1Pixel(
    std::uint16_t patternName,
    int px,
    int py,
    unsigned int caos,
    unsigned int supplementalCharacterName,
    unsigned* outDot=nullptr,
    bool* outCramMsb=nullptr,
    bool noFlip=false);

static std::uint32_t decodeStatusMenuNbgPixel(
    std::size_t mapBase,
    int logicalX,
    int logicalY,
    int scrollX,
    int scrollY)
{
    int mapX = (logicalX + scrollX) % 512;
    int mapY = (logicalY + scrollY) % 512;
    if (mapX < 0) mapX += 512;
    if (mapY < 0) mapY += 512;

    const int tileX = mapX >> 4;
    const int tileY = mapY >> 4;
    const std::size_t mapAddress =
        mapBase + static_cast<std::size_t>(
            (tileY * 32 + tileX) * 2);
    if (mapAddress + 1u >= kVdp2TextSnapshotBytes)
        return 0u;

    const std::uint16_t patternName =
        readVdp2Be16(g_textBanks.front().vram, mapAddress);
    if (!patternName)
        return 0u;

    // setupVdp2ForMenu(): CHCN=0, CHSZ=1, PNB=1, CNSM=0,
    // SCN=12, CAOS=6.
    // Use the same proven 16x16 character/flip decoder as Town NBG1.
    return decodeVdp2Chsz1Pixel(
        patternName,
        mapX & 15,
        mapY & 15,
        6u,
        12u);
}

static std::uint32_t decodeSaveMenuNbgPixel(
    std::size_t mapBase,
    int logicalX,
    int logicalY,
    int scrollX,
    int scrollY)
{
    int mapX = (logicalX + scrollX) % 512;
    int mapY = (logicalY + scrollY) % 512;
    if (mapX < 0) mapX += 512;
    if (mapY < 0) mapY += 512;

    const int tileX = mapX >> 4;
    const int tileY = mapY >> 4;
    const std::size_t mapAddress =
        mapBase + static_cast<std::size_t>((tileY * 32 + tileX) * 2);
    if (mapAddress + 1u >= kVdp2TextSnapshotBytes)
        return 0u;

    const std::uint16_t patternName =
        readVdp2Be16(g_textBanks.front().vram, mapAddress);
    int x = mapX & 15;
    int y = mapY & 15;

    // loadSaveBackground(): CHCN=1, CHSZ=1, PNB=1, CNSM=1,
    // SCN=0, CAOS=5. This mirrors sampleTileAtCoordinate()'s native
    // 16x16/no-flip 8bpp path exactly.
    y &= 15;
    if (y & 8)
        y += 8;
    if (x & 8)
        y += 8;
    x &= 7;

    const unsigned int characterNumber =
        static_cast<unsigned int>(patternName & 0x0FFFu) << 2;
    const std::size_t dotOffset =
        static_cast<std::size_t>(characterNumber) * 0x20u +
        static_cast<std::size_t>(y * 8 + x);
    if (dotOffset >= kVdp2TextSnapshotBytes)
        return 0u;

    const unsigned int colorIndex = g_textBanks.front().vram[dotOffset];
    if (!colorIndex)
        return 0u;
    const unsigned int paladdr =
        static_cast<unsigned int>(patternName & 0x7000u) >> 4;
    const unsigned int paletteEntry =
        5u * 0x100u + (paladdr | colorIndex);
    const std::size_t cramOffset =
        static_cast<std::size_t>(paletteEntry) * 2u;
    if (cramOffset + 1u >= kVdp2CramSnapshotBytes)
        return 0u;
    return vdp2Rgb555ToAbgr(readVdp2Be16(g_textBanks.front().cram, cramOffset));
}

static void overlayAzelTextPlane(int scrollX, int scrollY, std::uint32_t* pixels)
{
    constexpr int kTileSize = 8;
    constexpr int kMapColumns = 64;
    constexpr int kMapRows = 64;
    constexpr std::size_t kTextMapOffset = 0x6000u;
    constexpr std::size_t kFontPaletteOffset = 0x0E00u;

    for (unsigned int sy = 0; sy < kVdp2TextLayerHeight; ++sy) {
        int mapY = (static_cast<int>(sy) + scrollY) % (kMapRows * kTileSize);
        if (mapY < 0) mapY += kMapRows * kTileSize;
        for (unsigned int sx = 0; sx < kVdp2TextLayerWidth; ++sx) {
            int mapX = (static_cast<int>(sx) + scrollX) %
                (kMapColumns * kTileSize);
            if (mapX < 0) mapX += kMapColumns * kTileSize;
            const std::size_t mapOffset = kTextMapOffset +
                static_cast<std::size_t>(((mapY >> 3) * kMapColumns +
                    (mapX >> 3)) * 2);
            if (mapOffset + 1u >= kVdp2TextSnapshotBytes)
                continue;
            const std::uint16_t patternName =
                readVdp2Be16(g_textBanks.front().vram, mapOffset);
            if (!patternName)
                continue;
            const unsigned int palette = (patternName >> 12) & 0x0Fu;
            const unsigned int tile = patternName & 0x0FFFu;
            const std::size_t dotOffset =
                static_cast<std::size_t>(tile) * 32u +
                static_cast<std::size_t>((mapY & 7) * 4 + (mapX & 7) / 2);
            if (dotOffset >= kVdp2TextSnapshotBytes)
                continue;
            const std::uint8_t packed = g_textBanks.front().vram[dotOffset];
            const unsigned int colorIndex = (mapX & 1)
                ? static_cast<unsigned int>(packed & 0x0Fu)
                : static_cast<unsigned int>(packed >> 4);
            if (!colorIndex)
                continue;
            const std::size_t cramOffset = kFontPaletteOffset +
                static_cast<std::size_t>((palette * 16u + colorIndex) * 2u);
            if (cramOffset + 1u >= kVdp2CramSnapshotBytes)
                continue;
            pixels[sy * kVdp2TextLayerWidth + sx] =
                vdp2Rgb555ToAbgr(readVdp2Be16(g_textBanks.front().cram, cramOffset));
        }
    }
}

static std::uint32_t decodeMenuNbg2Pixel(int x,int y)
{
    if (!lagi::menuNbg2VisibleAt(g_menuNbg2,x,y)) return 0;
    const auto address=lagi::menuNbg2PatternAddress(g_menuNbg2,x,y);
    if (address+1>=kVdp2TextSnapshotBytes) return 0;
    return decodeVdp2Chsz1Pixel(readVdp2Be16(g_textBanks.front().vram,address),
        (x+int(g_menuNbg2.scrollX))&15,(y+int(g_menuNbg2.scrollY))&15,
        (g_menuNbg2.craofa>>8)&7,g_menuNbg2.pncn&31);
}

static lagi::MenuBackingCache g_menuBackingCache;

// Per-published-snapshot palette expansion, not a cross-frame tile cache.
// Resolve map/character/palette metadata once per eight-pixel run, not per dot.
struct MenuRowRaster {
    std::uint32_t palette[kVdp2CramSnapshotBytes / 2];
    MenuRowRaster() {
        for (std::size_t i=0;i<kVdp2CramSnapshotBytes/2;++i)
            palette[i]=vdp2Rgb555ToAbgr(readVdp2Be16(g_textBanks.front().cram,i*2));
    }
    void backing(std::uint32_t* out,unsigned width,int logicalY,
        std::size_t mapBase,int scrollX,int scrollY,bool save,
        const lagi::MenuNbg2State* map=nullptr,
        lagi::MenuBackingCache* dependencies=nullptr) const {
        const unsigned wrap=map?1023u:511u;
        const unsigned my=(unsigned(logicalY)+unsigned(scrollY))&wrap;
        for(unsigned sx=0;sx<width;) {
            const unsigned mx=(sx+unsigned(scrollX))&wrap;
            const unsigned count=std::min(width-sx,8u-(mx&7u));
            bool clipWindow=false;
            if(map && (map->wctlb&2)) {
                const int x0=(map->window[0]>>1)&511,x1=(map->window[2]>>1)&511;
                const bool yInside=logicalY>=int(map->window[1]&511) && logicalY<=int(map->window[3]&511);
                const bool anyInside=yInside && x0<=x1 && int(sx)<=x1 && int(sx+count-1)>=x0;
                const bool allInside=yInside && int(sx)>=x0 && int(sx+count-1)<=x1;
                const bool insideMode=(map->wctlb&1)!=0;
                if((insideMode && !anyInside)||(!insideMode && allInside)) {
                    std::fill_n(out+sx,count,0u);sx+=count;continue;
                }
                clipWindow=insideMode?!allInside:anyInside;
            }
            const auto address=map ? lagi::menuNbg2PatternAddress(*map,int(sx),logicalY)
                : mapBase+(((my>>4)*32+(mx>>4))*2);
            if(address+1>=kVdp2TextSnapshotBytes) {
                std::fill_n(out+sx,count,0u);sx+=count;continue;
            }
            if(dependencies)dependencies->read(address,2);
            const auto pattern=readVdp2Be16(g_textBanks.front().vram,address);
            if(!save && !map && !pattern) {
                std::fill_n(out+sx,count,0u);sx+=count;continue;
            }
            unsigned x=mx&15u,y=my&15u;
            if(!save) {
                if(pattern&0x400u)x=15-x;
                if(pattern&0x800u)y=15-y;
            }
            const unsigned cell=(y>>3)*2+(x>>3);
            const unsigned scn=map?map->pncn&31u:12u;
            const unsigned character=save ? ((pattern&0xFFFu)<<2)
                : (((pattern&0x3FFu)<<2)|(scn&3u)|((scn&0x1Cu)<<10));
            const auto row=std::size_t(character)*32+cell*(save?64u:32u)+(y&7u)*(save?8u:4u);
            const unsigned pal=save ? 5u*256+((pattern&0x7000u)>>4)
                : (map?((map->craofa>>8)&7u):6u)*256+((pattern&0xF000u)>>8);
            const bool reverse=!save && (pattern&0x400u);
            if(dependencies)dependencies->read(row,4);
            for(unsigned dot=0;dot<count;++dot) {
                const unsigned px=reverse ? (x&7u)-dot : (x&7u)+dot;
                const auto offset=row+(save?px:px/2);
                unsigned index=0;
                if(offset<kVdp2TextSnapshotBytes) {
                    const unsigned packed=g_textBanks.front().vram[offset];
                    index=save ? packed : (px&1u?packed&15u:packed>>4);
                }
                const bool visible=!clipWindow || lagi::menuNbg2VisibleAt(*map,int(sx+dot),logicalY);
                out[sx+dot]=visible && index && pal+index<kVdp2CramSnapshotBytes/2 ? palette[pal+index] : 0;
            }
            sx+=count;
        }
    }
    unsigned text(std::uint32_t* out,int scrollX,int scrollY) const {
        unsigned activeRuns=0;
        for(unsigned sy=0;sy<kVdp2TextLayerHeight;++sy) {
            const unsigned my=(sy+unsigned(scrollY))&511u;
            for(unsigned sx=0;sx<kVdp2TextLayerWidth;) {
                const unsigned mx=(sx+unsigned(scrollX))&511u;
                const unsigned count=std::min(kVdp2TextLayerWidth-sx,8u-(mx&7u));
                const auto address=0x6000u+(((my>>3)*64+(mx>>3))*2);
                const auto pattern=readVdp2Be16(g_textBanks.front().vram,address);
                if(pattern) {
                    ++activeRuns;
                    const auto row=std::size_t(pattern&0xFFFu)*32+(my&7u)*4;
                    const unsigned pal=0x700u+((pattern>>12)&15u)*16;
                    for(unsigned dot=0;dot<count;++dot) {
                        const unsigned px=(mx&7u)+dot;
                        const unsigned packed=g_textBanks.front().vram[row+px/2];
                        const unsigned index=px&1u?packed&15u:packed>>4;
                        if(index)out[sy*kVdp2TextLayerWidth+sx+dot]=palette[pal+index];
                    }
                }
                sx+=count;
            }
        }
        return activeRuns;
    }
};

static void drawAzelMenuVdp2Gpu(bool textOnly = false)
{
    if (!g_vdp2TextValid ||
        (!g_vdp2MenuId && !g_vdp2SaveLayout) ||
        !g_textureVertexProgram ||
        !g_textureFragmentProgram ||
        !g_textureWvpParam ||
        !ensureVdp2UiGpuBuffers())
        return;

    if (!textOnly && !g_vdp2MenuBackgroundValid) {
        g_menuBackingCache.invalidate();
        if (!g_vdp2MenuBackgroundPixels)
            g_vdp2MenuBackgroundPixels = static_cast<std::uint32_t*>(probeGpuAlloc(
            kVdp2TextLayerWidth * kVdp2TextLayerHeight * sizeof(std::uint32_t),
            SCE_GXM_MEMORY_ATTRIB_READ, &g_vdp2MenuBackgroundUid));
        if (!g_vdp2MenuBackgroundPixels || sceGxmTextureInitLinear(
                &g_vdp2MenuBackgroundTexture, g_vdp2MenuBackgroundPixels,
                SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
                kVdp2TextLayerWidth, kVdp2TextLayerHeight, 0) < 0) return;
        sceGxmTextureSetMinFilter(&g_vdp2MenuBackgroundTexture, SCE_GXM_TEXTURE_FILTER_LINEAR);
        sceGxmTextureSetMagFilter(&g_vdp2MenuBackgroundTexture, SCE_GXM_TEXTURE_FILTER_LINEAR);
        g_vdp2MenuBackgroundValid = true;
    }
    auto* gpuPixels = textOnly ? g_vdp2TextLayerPixels : g_vdp2MenuBackgroundPixels;
    auto* pixels = g_menuCompositionPixels.data();
    auto* texture = textOnly ? &g_vdp2TextLayerTexture : &g_vdp2MenuBackgroundTexture;
    // Admit only the audited two-plane 4bpp backing. NBG2 and save
    // composition retain the original decode/upload path.
    const bool mapPlane=!g_vdp2SaveLayout && lagi::menuNbg2Supported(g_menuNbg2);
    const bool cacheEligible=LAGI_MENU_BACKING_CACHE && !textOnly &&
        g_vdp2MenuId==1u && !g_vdp2SaveLayout && !mapPlane;
    const lagi::MenuBackingCache::Key key{
        g_vdp2MenuScroll[0],g_vdp2MenuScroll[1],
        g_vdp2MenuScroll[2],g_vdp2MenuScroll[3]};
    const auto checkStart=cacheEligible?sceKernelGetProcessTimeWide():0;
    const bool reuse=cacheEligible && g_menuBackingCache.matches(
        key,g_textBanks.front().vram,g_textBanks.front().cram+0xC00);
    const auto checkUs=cacheEligible?sceKernelGetProcessTimeWide()-checkStart:0;
    if(!textOnly && !cacheEligible)g_menuBackingCache.invalidate();
    if(!reuse) {
        auto* dependencies=cacheEligible?&g_menuBackingCache:nullptr;
        if(dependencies)dependencies->begin();
        const auto menuDecodeStartUs = sceKernelGetProcessTimeWide();
        const MenuRowRaster raster;
        if (textOnly) {
            std::memset(pixels, 0, kVdp2TextLayerWidth * kVdp2TextLayerHeight * sizeof(std::uint32_t));
            raster.text(pixels,g_vdp2MenuScroll[4],g_vdp2MenuScroll[5]);
        }
        // Both native menu families give NBG0 the higher priority. Select
        // the original map/character format, not SAVE.SCB as 4bpp tiles.
        const lagi::MenuNbg2Mixer mapMixer(g_menuNbg2,mapPlane);
        std::uint32_t row0[kVdp2TextLayerWidth],row1[kVdp2TextLayerWidth],row2[kVdp2TextLayerWidth];
        for (unsigned int y = 0; !textOnly && y < kVdp2TextLayerHeight; ++y) {
            raster.backing(row0,kVdp2TextLayerWidth,y,g_vdp2SaveLayout?0x20000u:0x71800u,
                g_vdp2MenuScroll[0],g_vdp2MenuScroll[1],g_vdp2SaveLayout,nullptr,dependencies);
            raster.backing(row1,kVdp2TextLayerWidth,y,g_vdp2SaveLayout?0x20800u:0x71000u,
                g_vdp2MenuScroll[2],g_vdp2MenuScroll[3],g_vdp2SaveLayout,nullptr,dependencies);
            if(mapPlane)raster.backing(row2,kVdp2TextLayerWidth,y,0,g_menuNbg2.scrollX,
                g_menuNbg2.scrollY,false,&g_menuNbg2);
            for (unsigned int x = 0; x < kVdp2TextLayerWidth; ++x) {
                const std::uint32_t nbg0 = row0[x],nbg1 = row1[x];
                const std::uint32_t color = mapPlane
                    ? mapMixer.compose(nbg0,nbg1,row2[x])
                    : (nbg0 ? nbg0 : nbg1);
                pixels[y * kVdp2TextLayerWidth + x] = color;
            }
        }
        const auto menuDecodedUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - menuDecodeStartUs);
        if(textOnly) g_profileMenuTextDecodeUs += menuDecodedUs;
        else g_profileMenuBackingDecodeUs += menuDecodedUs;
        // Separate backing and text allocations; GPU never samples scratch.
        const auto menuTransferStartUs = sceKernelGetProcessTimeWide();
        std::memcpy(gpuPixels,pixels,g_menuCompositionPixels.size()*sizeof(std::uint32_t));
        g_profileMenuTransferUs += static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - menuTransferStartUs);
        if(dependencies)dependencies->seal(key,g_textBanks.front().vram,g_textBanks.front().cram+0xC00);
    }
    if(cacheEligible) {
        static unsigned long long checks=0,hits=0,totalCheckUs=0;
        ++checks;hits+=reuse;totalCheckUs+=checkUs;
        if(checks<=8 || checks%120==0)
            logging::writef("[MenuBackingCache] checks=%llu hits=%llu misses=%llu reuse=%u blocks=%u checkUs=%u totalCheckUs=%llu\n",
                checks,hits,checks-hits,unsigned(reuse),unsigned(g_menuBackingCache.blocks()),
                unsigned(checkUs),totalCheckUs);
    }
    const auto menuSubmitStartUs = sceKernelGetProcessTimeWide();
    const float renderAspect =
        static_cast<float>(viewerRenderWidth()) /
        static_cast<float>(viewerRenderHeight());
    const float xExtent =
        (4.0f / 3.0f) / renderAspect;
    g_vdp2TextLayerVertices[0] =
        {-xExtent,  1.0f, 0.5f, 0.0f, 0.0f};
    g_vdp2TextLayerVertices[1] =
        { xExtent,  1.0f, 0.5f, 1.0f, 0.0f};
    g_vdp2TextLayerVertices[2] =
        { xExtent, -1.0f, 0.5f, 1.0f, 1.0f};
    g_vdp2TextLayerVertices[3] =
        {-xExtent, -1.0f, 0.5f, 0.0f, 1.0f};

    sceGxmSetVertexProgram(
        g_probeContext, g_textureVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext,g_textureFragmentProgram);
    if (kStochastic) {
        setStochastic(kVdp2TextLayerWidth, kVdp2TextLayerHeight);
        sceGxmTextureSetMinFilter(
            texture, SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMagFilter(
            texture, SCE_GXM_TEXTURE_FILTER_POINT);
    }
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);

    void* uniforms = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniforms) < 0 || !uniforms)
        return;
    static const float identity[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    sceGxmSetUniformDataF(
        uniforms, g_textureWvpParam, 0, 16, identity);
    sceGxmSetVertexStream(
        g_probeContext, 0, g_vdp2TextLayerVertices);
    sceGxmSetFragmentTexture(
        g_probeContext, 0, texture);
    sceGxmDraw(
        g_probeContext,
        SCE_GXM_PRIMITIVE_TRIANGLES,
        SCE_GXM_INDEX_FORMAT_U16,
        g_vdp2TextLayerIndices,
        6);
    g_profileMenuSubmitUs += static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - menuSubmitStartUs);
}

static void drawAzelVdp2TextLayerGpu(int outputWidth = 0, int outputHeight = 0)
{
    if (!g_vdp2TextValid ||
        !g_textureVertexProgram ||
        !g_textureFragmentProgram ||
        !g_textureWvpParam ||
        !ensureVdp2UiGpuBuffers())
        return;

    constexpr int kTileSize = 8;
    constexpr int kMapColumns = 64;
    constexpr int kVisibleColumns =
        static_cast<int>(kVdp2TextLayerWidth) / kTileSize;
    constexpr int kVisibleRows =
        static_cast<int>(kVdp2TextLayerHeight) / kTileSize;
    constexpr std::size_t kTextMapOffset = 0x6000u;
    constexpr std::size_t kFontPaletteOffset = 0x0E00u;

    std::memset(
        g_vdp2TextLayerPixels,
        0,
        kVdp2TextLayerWidth * kVdp2TextLayerHeight *
            sizeof(std::uint32_t));

    unsigned int activeCells = 0u;
    unsigned int activeRuns = 0u;
    // The menu raster already implements the same NBG3 map with integer
    // scroll/wrap. Reuse it for a frame-matched nonzero scene scroll;
    // retain the original sparse tile path for the common zero case.
    if (g_spriteColor.nbg3ScrollX || g_spriteColor.nbg3ScrollY) {
        const MenuRowRaster raster;
        activeRuns=raster.text(g_vdp2TextLayerPixels,
            g_spriteColor.nbg3ScrollX,g_spriteColor.nbg3ScrollY);
    } else for (int ty = 0; ty < kVisibleRows; ++ty) {
        for (int tx = 0; tx < kVisibleColumns; ++tx) {
            const std::size_t mapOffset =
                kTextMapOffset +
                static_cast<std::size_t>(
                    (ty * kMapColumns + tx) * 2);
            const std::uint16_t patternName =
                readVdp2Be16(g_textBanks.front().vram, mapOffset);
            if (!patternName)
                continue;
            ++activeCells;

            const unsigned int palette =
                (patternName >> 12) & 0x0Fu;
            const unsigned int tile =
                patternName & 0x0FFFu;
            const std::size_t tileOffset =
                static_cast<std::size_t>(tile) * 32u;
            if (tileOffset + 32u > kVdp2TextSnapshotBytes)
                continue;

            for (int py = 0; py < kTileSize; ++py) {
                for (int px = 0; px < kTileSize; ++px) {
                    const std::uint8_t packed =
                        g_textBanks.front().vram[
                            tileOffset +
                            static_cast<std::size_t>(
                                py * 4 + px / 2)];
                    const unsigned int colorIndex =
                        (px & 1)
                            ? static_cast<unsigned int>(
                                packed & 0x0Fu)
                            : static_cast<unsigned int>(
                                packed >> 4);
                    if (!colorIndex)
                        continue;

                    const std::size_t cramOffset =
                        kFontPaletteOffset +
                        static_cast<std::size_t>(
                            (palette * 16u + colorIndex) * 2u);
                    if (cramOffset + 1u >=
                        kVdp2CramSnapshotBytes)
                        continue;

                    const unsigned int sx =
                        static_cast<unsigned int>(
                            tx * kTileSize + px);
                    const unsigned int sy =
                        static_cast<unsigned int>(
                            ty * kTileSize + py);
                    g_vdp2TextLayerPixels[
                        sy * kVdp2TextLayerWidth + sx] =
                        vdp2Rgb555ToAbgr(
                            readVdp2Be16(
                                g_textBanks.front().cram, cramOffset));
                }
            }
        }
    }

    if (!activeCells && !activeRuns)
        return;

    const float renderAspect =
        static_cast<float>(outputWidth ? outputWidth : viewerRenderWidth()) /
        static_cast<float>(outputHeight ? outputHeight : viewerRenderHeight());
    const float xExtent =
        (4.0f / 3.0f) / renderAspect;
    g_vdp2TextLayerVertices[0] =
        {-xExtent,  1.0f, 0.5f, 0.0f, 0.0f};
    g_vdp2TextLayerVertices[1] =
        { xExtent,  1.0f, 0.5f, 1.0f, 0.0f};
    g_vdp2TextLayerVertices[2] =
        { xExtent, -1.0f, 0.5f, 1.0f, 1.0f};
    g_vdp2TextLayerVertices[3] =
        {-xExtent, -1.0f, 0.5f, 0.0f, 1.0f};

    sceGxmSetVertexProgram(
        g_probeContext, g_textureVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext,g_textureFragmentProgram);
    if (kStochastic) {
        setStochastic(kVdp2TextLayerWidth, kVdp2TextLayerHeight);
        sceGxmTextureSetMinFilter(
            &g_vdp2TextLayerTexture, SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMagFilter(
            &g_vdp2TextLayerTexture, SCE_GXM_TEXTURE_FILTER_POINT);
    }
    if(!setVdp2UiPriority(kVdp2TextLayerWidth,kVdp2TextLayerHeight,
        (g_spriteColor.bgon&8)?(g_spriteColor.prinb>>8)&7:0))return;
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);

    void* uniforms = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniforms) < 0 || !uniforms)
        return;
    static const float identity[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    sceGxmSetUniformDataF(
        uniforms, g_textureWvpParam, 0, 16, identity);
    sceGxmSetVertexStream(
        g_probeContext, 0, g_vdp2TextLayerVertices);
    sceGxmSetFragmentTexture(
        g_probeContext, 0, &g_vdp2TextLayerTexture);
    sceGxmDraw(
        g_probeContext,
        SCE_GXM_PRIMITIVE_TRIANGLES,
        SCE_GXM_INDEX_FORMAT_U16,
        g_vdp2TextLayerIndices,
        6);

    static bool reported = false;
    if (!reported) {
        logging::writef(
            "[VDP2Text] SGX bilinear logical layer %ux%u activeCells=%u activeRuns=%u\n",
            kVdp2TextLayerWidth,
            kVdp2TextLayerHeight,
            activeCells,activeRuns);
        reported = true;
    }
}


static void drawTownInputOverlay(
    std::uint32_t* buffer,
    int pitch,
    bool authenticRoomMode)
{
    if (!authenticRoomMode || !g_townPlayerReady)
        return;

    const float lx = input::analog_x();
    const float ly = input::analog_y();
    const float forward = -ly;

    const char* vertical =
        forward > 0.15f ? "FWD" :
        (forward < -0.15f ? "BACK" : "----");
    const char* horizontal =
        lx > 0.15f ? "RIGHT" :
        (lx < -0.15f ? "LEFT" : "-----");

    char line0[80];
    char line1[80];
    char line2[80];
    char line3[80];

    // Vita's compact printf path does not reliably include floating-point
    // formatting. Keep the capture overlay integer-only so recordings always
    // show usable telemetry.
    const int lx1000 =
        static_cast<int>(std::lround(lx * 1000.0f));
    const int ly1000 =
        static_cast<int>(std::lround(ly * 1000.0f));
    const int fwd1000 =
        static_cast<int>(std::lround(forward * 1000.0f));
    const int edgeX1000 =
        static_cast<int>(
            std::lround(g_townPlayerPosition[0] * 1000.0f));
    const int edgeZ1000 =
        static_cast<int>(
            std::lround(g_townPlayerPosition[2] * 1000.0f));
    const int yawDeg =
        static_cast<int>(
            std::lround(
                g_townPlayerYaw *
                (180.0f / 3.14159265358979323846f)));

    std::snprintf(
        line0, sizeof(line0),
        "STICK LX=%+04d LY=%+04d",
        lx1000,
        ly1000);
    std::snprintf(
        line1, sizeof(line1),
        "INPUT %s %s FWD=%+04d",
        vertical,
        horizontal,
        fwd1000);
    std::snprintf(
        line2, sizeof(line2),
        "EDGE X=%+05d Z=%+05d YAW=%+04d",
        edgeX1000,
        edgeZ1000,
        yawDeg);
    std::snprintf(
        line3, sizeof(line3),
        "COLL %s CONTACTS=%u Y=%+05d",
        g_townPlayerGrounded ? "GROUND" : "AIR",
        g_townCollisionContacts,
        static_cast<int>(
            std::lround(g_townPlayerPosition[1] * 1000.0f)));

    constexpr int x = 8;
    constexpr int y0 = 20;
    constexpr int lineStep = 9;

    auto shadowed = [buffer, pitch](int x, int y, const char* text) {
        drawTextSmallToBuffer(
            buffer, pitch, x + 1, y + 1,
            text, 0xFF000000u);
        drawTextSmallToBuffer(
            buffer, pitch, x, y,
            text, 0xFFFFFFFFu);
    };

    shadowed(x, y0, line0);
    shadowed(x, y0 + lineStep, line1);
    shadowed(x, y0 + lineStep * 2, line2);
    shadowed(x, y0 + lineStep * 3, line3);
}


void set_fov(float degrees)
{
    if (degrees > 1.0f && degrees < 179.0f)
        g_azelProjectionFovDegrees = degrees;
}

void invalidate_cram_range(unsigned int start, unsigned int size)
{
    // This callback can run on the Azel/game side. Do not mutate renderer
    // containers or GPU resources here; publish an invalidation request for
    // LagiRender to consume at its next frame boundary.
    g_pendingCramWrites.publish(start, size);
    g_rendererInvalidationFlags.fetch_or(
        kRendererInvalidateCram, std::memory_order_release);
}

void invalidate_vdp1_texture_range(unsigned int start, unsigned int size)
{
    azel_bridge::notify_native_texture_write();
    g_pendingVdp1Writes.publish(start, size);
    // Texture writes can also arrive off the render thread. In particular,
    // freeVdp1Textures(), material-cache clears, and static-range mutation
    // must stay render-thread owned.
    g_rendererInvalidationFlags.fetch_or(
        kRendererInvalidateVdp1Textures, std::memory_order_release);
}

static void applyPendingRendererInvalidation()
{
#if LAGI_FIELD_CACHE_TRACE
    const auto invalidationStart=sceKernelGetProcessTimeWide();
#endif
#if LAGI_FIELD_TEXTURE_DECOUPLE
    // A clean, resident normal field can defer texture-only invalidation:
    // the active descriptor/generation check in buildNativeSceneFrame decides
    // whether any actual upload is needed. Do not suppress pending failures,
    // initial preparation, transitions to other resident models or diagnostics.
    const bool deferTextureOnly=g_sceneGameMode==3u && g_viewMode==7 &&
        g_liveTownPrepared && !g_vdp1TextureDataDirty &&
        g_residentVdp1Model==ResidentVdp1Model::LiveTown &&
        g_vdp1TexturedReady;
#else
    constexpr bool deferTextureOnly=false;
#endif
    // Metadata is decoded into cached texture alpha. Crossing SPCTL formats
    // invalidates model and UI payloads on their owning render thread, even
    // if neither VRAM nor CRAM changed. Register-only changes need no decode.
    static bool decodedType0=true;
    const bool type0=(g_spriteColor.spctl&15)==0;
    if(LAGI_VDP2_SPRITE_COMPOSITE && decodedType0!=type0) {
        decodedType0=type0;
        ++g_nativeTextureGeneration;
        if(!deferTextureOnly) {
            g_liveTownSignature=0;g_liveTownPrepared=false;
            g_vdp1TextureDataDirty=true;
        }
#if LAGI_FIELD_CACHE_TRACE
        ++g_fieldPrepareFrame.format;
        g_fieldPrepareFrame.deferred=deferTextureOnly;
#endif
        for(auto& entry:g_vdp1UiTextureCache)entry.contentsDirty=true;
    }
    const std::uint32_t flags = g_rendererInvalidationFlags.exchange(
        0u, std::memory_order_acquire);
    if (flags == 0u) {
#if LAGI_FIELD_CACHE_TRACE
        if(g_fieldPrepareFrame.format)
            g_fieldPrepareFrame.invalidateUs=sceKernelGetProcessTimeWide()-invalidationStart;
#endif
        return;
    }
#if LAGI_FIELD_CACHE_TRACE
    g_fieldPrepareFrame.cram=(flags & kRendererInvalidateCram)!=0u;
    g_fieldPrepareFrame.vdp1=(flags & kRendererInvalidateVdp1Textures)!=0u;
    g_fieldPrepareFrame.deferred=deferTextureOnly;
#endif

    // Palette and VDP1 texture writes invalidate texture *contents*, not
    // world geometry. Keep the flattened static prefix, its signature, mesh
    // ranges, and stable-instance identities resident. This is essential for
    // fades, cutscenes, palette animation, and ordinary town effects: none of
    // those events changes the rigid environment topology.
    //
    // Force the GPU-side prepare path to refresh affected texture payloads,
    // while leaving CPU geometry residency untouched.
    if(!deferTextureOnly) {
        g_liveTownSignature = 0;
        g_liveTownPrepared = false;
    }

    if ((flags & kRendererInvalidateVdp1Textures) != 0u) {
        // Native VRAM writes change decoded contents, not the descriptor
        // table's indices. Versioned models validate their own descriptor
        // identity; unresolved bindings retry after a texture epoch change.
        // The dependency walk below still invalidates affected CPU/GPU texels.
#if LAGI_FIELD_SUBDIV_CACHE
        g_liveTownPreparedUvPolygons = 0;
#endif
#if LAGI_FIELD_PLACEMENT_CACHE
        g_staticPrefixPlacements.clear();
#endif
        // Keep the append-only descriptor index. It is reset when the
        // authoritative table is replaced or a speculative append rolls back.
        // Keep mapped texture storage until prepare validates the refreshed
        // descriptor table. Content invalidation need not churn allocations.
    }

    // CRAM changes alter decoded color only. Existing polygon/material indices
    // remain valid; prepare_vdp1_model() will refresh the resident texture data.
    if(!deferTextureOnly)g_vdp1TextureDataDirty = true;
    const auto pixelWrites = g_pendingVdp1Writes.consume();
    const auto paletteWrites = g_pendingCramWrites.consume();
    for (auto& entry : g_vdp1UiTextureCache)
        entry.contentsDirty |= uiTextureDependsOnWrites(entry.cmdPmod,entry.cmdColr,
            entry.cmdSrca,entry.cmdSize,pixelWrites,paletteWrites,
            (flags & kRendererInvalidateVdp1Textures)!=0u,
            (flags & kRendererInvalidateCram)!=0u);
#if LAGI_FIELD_CRAM_REVERSE_INDEX
    // Targeted palette writes leave the global epoch unchanged. Explicitly
    // invalidate both copies; a successful active decode restores the epoch.
    if(deferTextureOnly && flags==kRendererInvalidateCram &&
        !CramWriteBlocks::empty(paletteWrites) &&
        Vdp1WriteBlocks::empty(pixelWrites)) {
        const auto& textures=g_staticRoomCpuMesh.decodedTextureData;
        if(g_cramIndexedCount>textures.size())resetCramUsers();
        while(g_cramIndexedCount<textures.size()) {
            const auto i=g_cramIndexedCount++;
            const auto& t=textures[i];
            const unsigned mode=(t.cmdPmod>>3u)&7u;
            if(!t.nativeDependenciesKnown || (t.cmdSize!=0u && mode>5u))
                g_cramUnknown.push_back(static_cast<std::uint16_t>(i));
            else if(t.cmdSize!=0u && mode!=5u)
                for(unsigned b=0;b<CramWriteBlocks::Blocks;++b)
                    if(t.nativeCramDependencies[b/32u]&(1u<<(b%32u)))
                        g_cramUsers[b].push_back(static_cast<std::uint16_t>(i));
        }
        auto stale=[&](std::uint16_t i) {
#if LAGI_FIELD_CACHE_TRACE
            ++g_fieldPrepareFrame.cramCandidates;
            if(i<g_nativeDecodedTextureGenerations.size() &&
                g_nativeDecodedTextureGenerations[i]==g_nativeTextureGeneration)
                ++g_fieldPrepareFrame.cramAffected;
#endif
            if(i<g_nativeDecodedTextureGenerations.size())
                g_nativeDecodedTextureGenerations[i]=0u;
            if(i<g_nativeGpuTextureGenerations.size())
                g_nativeGpuTextureGenerations[i]=0u;
        };
        for(auto i:g_cramUnknown)stale(i);
        for(unsigned b=0;b<CramWriteBlocks::Blocks;++b)
            if(paletteWrites[b/32u]&(1u<<(b%32u)))
                for(auto i:g_cramUsers[b])stale(i);
#if LAGI_FIELD_CACHE_TRACE
        ++g_fieldPrepareFrame.cramFast;
        g_fieldPrepareFrame.invalidateUs=sceKernelGetProcessTimeWide()-invalidationStart;
#endif
        return;
    }
#endif
#if LAGI_FIELD_CACHE_TRACE
    if(flags&kRendererInvalidateCram)++g_fieldPrepareFrame.cramFallback;
#endif
    const auto previousGeneration = g_nativeTextureGeneration++;
    // Only advance entries already valid at the previous epoch. Older stale
    // entries must remain stale until first use decodes them. GPU generations
    // advance independently so unaffected resident bytes are not re-uploaded.
    const auto& textures = g_staticRoomCpuMesh.decodedTextureData;
    for (std::size_t index = 0; index < textures.size(); ++index) {
        if (textureDependsOnWrites(textures[index], pixelWrites, paletteWrites,
                (flags & kRendererInvalidateVdp1Textures) != 0u,
                (flags & kRendererInvalidateCram) != 0u)) continue;
        if (index < g_nativeDecodedTextureGenerations.size() &&
            g_nativeDecodedTextureGenerations[index] == previousGeneration)
            g_nativeDecodedTextureGenerations[index] = g_nativeTextureGeneration;
        if (index < g_nativeGpuTextureGenerations.size() &&
            g_nativeGpuTextureGenerations[index] == previousGeneration)
            g_nativeGpuTextureGenerations[index] = g_nativeTextureGeneration;
    }
#if LAGI_FIELD_CACHE_TRACE
    g_fieldPrepareFrame.invalidateUs=sceKernelGetProcessTimeWide()-invalidationStart;
#endif
}

bool init()
{
    logging::writef(
        "[NeptuneBuild] optimized=%u fieldDescriptorIndex=1 sharedRbg0=1 "
        "rbg0NativeResolve=1 pooledFieldTextures=1 coefficientRows=%u motionTrace=%u "
        "lightStateIndex=1 transientCornerPrep=1 deadlineOutlier30=1 "
        "spriteComposite=%u decodedPages=%u\n",
        static_cast<unsigned int>(LAGI_NEPTUNE_OPTIMIZED),
        static_cast<unsigned int>(LAGI_RBG_COEFFICIENT_ROWS),
        static_cast<unsigned int>(LAGI_FIELD_MOTION_TRACE),
        static_cast<unsigned int>(LAGI_VDP2_SPRITE_COMPOSITE),
        static_cast<unsigned int>(LAGI_RBG_DECODED_PAGES));
    logging::writef(
        "[NativeTownCandidates] shadowPlane=%u groundAlign=%u orderedRangeIndex=%u gpuTiming=%u shadowTrace=%u spriteTrace=%u\n",
        unsigned(LAGI_NATIVE_SHADOW_PLANE_ALIGN),unsigned(LAGI_GROUND_EFFECT_DEPTH_BIAS),
        unsigned(LAGI_NATIVE_ORDERED_RANGE_INDEX),unsigned(LAGI_GPU_PASS_TIMING),
        unsigned(LAGI_NATIVE_SHADOW_TRACE),unsigned(LAGI_WORLD_SPRITE_TRACE));
#if LAGI_NATIVE_TEMPORAL_POINT
    logging::writef("[NativeTemporalPoint] version=1 previousOnly=1 positionOnly=1\n");
#endif
#if LAGI_NATIVE_CLEAR_TRIAL
    logging::writef("[ClearTrial] version=1 block=30 stride=5\n");
#endif
    logging::writef("[NativeFrameCornerCandidate] enabled=%u identityEval=%u rangeReject=%u\n",
        unsigned(LAGI_NATIVE_FRAME_CORNER_CACHE),unsigned(LAGI_NATIVE_POINT_IDENTITY_EVAL),
        unsigned(LAGI_NATIVE_POINT_RANGE_REJECT));
    logging::writef("[NativeRbgResolveCandidate] reuse=%u\n",unsigned(LAGI_NATIVE_RBG_RESOLVE_REUSE));
    logging::writef("[NativeResidentCandidate] partialCertified=%u\n",
        unsigned(NEPTUNE_RESIDENT_PARTIAL_CERTIFIED));
#if LAGI_NATIVE_POINT_NEON_ROTATE || LAGI_NATIVE_NEON_SHADE_GRID
    const auto neonProbe=lagi::native_neon_candidate_probe();
    logging::writef("[NativeNeonProbe] rotate=%u shadeGrid=%u trials=512\n",
        unsigned((neonProbe&1u)!=0),unsigned((neonProbe&2u)!=0));
#endif
    logging::writef("[NativeOcclusionCandidate] audit=%u applied=0 grid=120x68\n",
        unsigned(LAGI_NATIVE_OCCLUSION_AUDIT));
    logging::writef("[NativeOcclusionFastCandidate] fast=%u winding=%d certified=0\n",
        unsigned(LAGI_NATIVE_OCCLUSION_FAST_AUDIT),int(LAGI_NATIVE_OCCLUSION_WINDING));
#if LAGI_NATIVE_INDEXED_LIGHTING_AUDIT
    logging::writef("[NativeIndexedStart] version=1 passes=9 applied=0\n");
#endif
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
#if LAGI_NATIVE_GPU_LIGHTING_AB
    logging::writef("[GpuLightTrial] version=1 interval=81 quartet=4 stride=5 cpuFallback=1\n");
#else
    logging::writef("[GpuLightStart] version=2 interval=60 exactQuad=1 correctedRoot=1\n");
#endif
#endif
    logging::writef("[NativeLightingCandidates] modelWork=%u exactQuotient=%u neonRotate=%u neonShadeGrid=%u\n",
        unsigned(LAGI_NATIVE_MODEL_WORK_AUDIT),unsigned(LAGI_NATIVE_POINT_EXACT_QUOTIENT),
        unsigned(LAGI_NATIVE_POINT_NEON_ROTATE),unsigned(LAGI_NATIVE_NEON_SHADE_GRID));
    logging::writef("[NativePreparationCandidates] billboardBasis=%u pointView=%u hiddenFastReject=%u dynamicSubdiv=%u\n",
        unsigned(LAGI_NATIVE_BILLBOARD_BASIS_REUSE),unsigned(LAGI_NATIVE_POINT_VIEW_REUSE),
        unsigned(NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT),unsigned(LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE));
    logging::writef("[NativeTownPerfCandidates] primaryCache=%u subdivPrep=%u\n",
        unsigned(LAGI_NATIVE_PRIMARY_CORNER_CACHE),unsigned(LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE));
    logging::writef(
        "[DitherFilter] enabled=%u pattern=screen-2x2 sampling=%s\n",
        static_cast<unsigned int>(kStochastic),
#if LAGI_DITHER_LOOKUP
        "lookup-point-v1");
#else
        "direct-point-v1");
#endif
    const std::size_t allocSize = (kFrameBytes + 0x3FFFFu) & ~0x3FFFFu;

    for (int i = 0; i < 2; ++i) {
        char name[32];
        std::snprintf(name, sizeof(name), "LagiFramebuffer%d", i);
        g_frameMem[i] = sceKernelAllocMemBlock(
            name, SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, allocSize, nullptr);
        if (g_frameMem[i] < 0) {
            shutdown();
            return false;
        }

        void* base = nullptr;
        if (sceKernelGetMemBlockBase(g_frameMem[i], &base) < 0 || !base) {
            shutdown();
            return false;
        }
        g_frameBuffer[i] = static_cast<std::uint32_t*>(base);
    }

    lagi::frontend::initializeFont();
    for (int i = 0; i < 2; ++i) {
        g_drawBuffer = i;
        fill(0xFF000000u);
        drawFrontendLoading();
    }
    g_drawBuffer = 0;

    SceDisplayFrameBuf fb{};
    fb.size = sizeof(fb);
    fb.base = g_frameBuffer[0];
    fb.pitch = kPitch;
    fb.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    fb.width = kWidth;
    fb.height = kHeight;

    // Match VitaSDK's established display path: queue the initial
    // framebuffer for the next scanout, wait until it becomes front, then
    // render into the other buffer.
    const int setResult = sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
    if (setResult < 0)
        return false;

    sceDisplayWaitVblankStart();
    g_drawBuffer = 1;

    g_renderFrameReadySema =
        sceKernelCreateSema("LagiRenderReady", 0, 0, 1, nullptr);
    g_renderFrameFreeSema =
        sceKernelCreateSema("LagiRenderFree", 0, 1, 1, nullptr);
    g_movieFrameSema =
        sceKernelCreateSema("LagiMovieFrame", 0, 1, 1, nullptr);
    if (g_renderFrameReadySema < 0 || g_renderFrameFreeSema < 0 ||
        g_movieFrameSema < 0) {
        shutdown();
        return false;
    }

    g_renderThreadRunning = true;
    g_renderThread = sceKernelCreateThread(
        "LagiRender",
        renderThreadMain,
        0x10000100,
        0x20000,
        0,
        0,
        nullptr);
    if (g_renderThread < 0) {
        g_renderThreadRunning = false;
        shutdown();
        return false;
    }

    if (sceKernelStartThread(g_renderThread, 0, nullptr) < 0) {
        g_renderThreadRunning = false;
        sceKernelDeleteThread(g_renderThread);
        g_renderThread = -1;
        shutdown();
        return false;
    }
    g_renderThreadStarted = true;
    status("[PASS] DEDICATED RENDER THREAD", 0xFF80E0FFu);
    return true;
}

void shutdown()
{
    // Stop renderer ownership before releasing any GXM/context resources.
    if (g_renderThreadStarted && g_renderThread >= 0) {
        g_renderThreadRunning = false;
        if (g_renderFrameReadySema >= 0)
            sceKernelSignalSema(g_renderFrameReadySema, 1);
        int threadStatus = 0;
        sceKernelWaitThreadEnd(g_renderThread, &threadStatus, nullptr);
        sceKernelDeleteThread(g_renderThread);
        g_renderThread = -1;
        g_renderThreadStarted = false;
    }
    if (g_renderFrameReadySema >= 0) {
        sceKernelDeleteSema(g_renderFrameReadySema);
        g_renderFrameReadySema = -1;
    }
    if (g_renderFrameFreeSema >= 0) {
        sceKernelDeleteSema(g_renderFrameFreeSema);
        g_renderFrameFreeSema = -1;
    }
    if (g_movieFrameSema >= 0) {
        sceKernelDeleteSema(g_movieFrameSema);
        g_movieFrameSema = -1;
    }

    launcherReleaseGpu();
    auto freeSimpleMappedProbe = [](SceUID& uid, void*& ptr) {
        if (uid >= 0) {
            void* mem = nullptr;
            if (sceKernelGetMemBlockBase(uid, &mem) >= 0 && mem)
                sceGxmUnmapMemory(mem);
            sceKernelFreeMemBlock(uid);
            uid = -1;
            ptr = nullptr;
        }
    };

    void* fadeVertexPtr = g_fadeVertices;
    freeSimpleMappedProbe(g_fadeVertexUid, fadeVertexPtr);
    g_fadeVertices = nullptr;
    void* fadeIndexPtr = g_fadeIndices;
    freeSimpleMappedProbe(g_fadeIndexUid, fadeIndexPtr);
    g_fadeIndices = nullptr;
    releaseSpriteComposite();
    releaseRbgTileProgram();
    releaseRbgDecodedPages();
    releaseRbgCoefficientRows();
    releaseRbgPaletteLut();
    freeMovieMappedBlock(g_nbg0RowsUid,g_nbg0RowsPixels);
    freeSimpleMappedProbe(g_sceneVdp2RawUid, g_sceneVdp2GpuRaw);
    freeSimpleMappedProbe(g_sceneNbg0Uid,g_sceneNbg0Pixels);
    g_sceneNbg0={};g_pendingSceneNbg0={};
    g_sceneVdp2ByteTextureValid=false;
    freeSimpleMappedProbe(g_ditherOffsetsUid, g_ditherOffsetsPixels);
    g_sceneVdp2GpuRawInitialized = false;
    void* sceneVertices = g_sceneVdp2Vertices;
    freeSimpleMappedProbe(g_sceneVdp2VertexUid, sceneVertices);
    g_sceneVdp2Vertices = nullptr;
    void* sceneIndices = g_sceneVdp2Indices;
    freeSimpleMappedProbe(g_sceneVdp2IndexUid, sceneIndices);
    g_sceneVdp2Indices = nullptr;

    void* vdp2AtlasPtr = g_vdp2Nbg1AtlasPixels;
    freeSimpleMappedProbe(g_vdp2Nbg1AtlasUid, vdp2AtlasPtr);
    g_vdp2Nbg1AtlasPixels = nullptr;
    void* vdp2VertexPtr = g_vdp2Nbg1Vertices;
    freeSimpleMappedProbe(g_vdp2Nbg1VertexUid, vdp2VertexPtr);
    g_vdp2Nbg1Vertices = nullptr;
    void* vdp2IndexPtr = g_vdp2Nbg1Indices;
    freeSimpleMappedProbe(g_vdp2Nbg1IndexUid, vdp2IndexPtr);
    g_vdp2Nbg1Indices = nullptr;
    void* vdp2TextLayerPtr = g_vdp2TextLayerPixels;
    freeSimpleMappedProbe(g_vdp2TextLayerUid, vdp2TextLayerPtr);
    g_vdp2TextLayerPixels = nullptr;
    void* menuBackgroundPtr = g_vdp2MenuBackgroundPixels;
    freeSimpleMappedProbe(g_vdp2MenuBackgroundUid, menuBackgroundPtr);
    g_vdp2MenuBackgroundPixels = nullptr;
    g_vdp2MenuBackgroundValid = false;
    g_menuBackingCache.invalidate();
    void* vdp2TextVertexPtr = g_vdp2TextLayerVertices;
    freeSimpleMappedProbe(g_vdp2TextLayerVertexUid, vdp2TextVertexPtr);
    g_vdp2TextLayerVertices = nullptr;
    void* vdp2TextIndexPtr = g_vdp2TextLayerIndices;
    freeSimpleMappedProbe(g_vdp2TextLayerIndexUid, vdp2TextIndexPtr);
    g_vdp2TextLayerIndices = nullptr;
    void* vdp2BarVertexPtr = g_vdp2BarVertices;
    freeSimpleMappedProbe(g_vdp2BarVertexUid, vdp2BarVertexPtr);
    g_vdp2BarVertices = nullptr;
    void* vdp2BarIndexPtr = g_vdp2BarIndices;
    freeSimpleMappedProbe(g_vdp2BarIndexUid, vdp2BarIndexPtr);
    g_vdp2BarIndices = nullptr;
    void* menuMaskVertices = g_menuCanvasMaskVertices;
    freeSimpleMappedProbe(g_menuCanvasMaskVertexUid, menuMaskVertices);
    g_menuCanvasMaskVertices = nullptr;
    void* menuMaskIndices = g_menuCanvasMaskIndices;
    freeSimpleMappedProbe(g_menuCanvasMaskIndexUid, menuMaskIndices);
    g_menuCanvasMaskIndices = nullptr;

    void* basicWingVertexPtr = g_vdp1Vertices;
    freeSimpleMappedProbe(g_vdp1VertexUid, basicWingVertexPtr);
    g_vdp1Vertices = nullptr;
    void* basicWingLightingPtr = g_vdp1LightingVertices;
    freeSimpleMappedProbe(g_vdp1LightingVertexUid, basicWingLightingPtr);
    g_vdp1LightingVertices = nullptr;
    void* basicWingIndexPtr = g_vdp1Indices;
    freeSimpleMappedProbe(g_vdp1IndexUid, basicWingIndexPtr);
    g_vdp1Indices = nullptr;

    void* textureVertexPtr = g_vdp1TextureVertices;
    freeSimpleMappedProbe(g_vdp1TextureVertexUid, textureVertexPtr);
    g_vdp1TextureVertices = nullptr;
    void* gouraudVertexPtr = g_vdp1GouraudVertices;
    freeSimpleMappedProbe(g_vdp1GouraudVertexUid, gouraudVertexPtr);
    g_vdp1GouraudVertices = nullptr;
    void* textureIndexPtr = g_vdp1TextureIndices;
    freeSimpleMappedProbe(g_vdp1TextureIndexUid, textureIndexPtr);
    g_vdp1TextureIndices = nullptr;
    void* subdivVertexPtr = g_vdp1SubdivVertices;
    freeSimpleMappedProbe(g_vdp1SubdivVertexUid, subdivVertexPtr);
    g_vdp1SubdivVertices = nullptr;
    void* subdivIndexPtr = g_vdp1SubdivIndices;
    freeSimpleMappedProbe(g_vdp1SubdivIndexUid, subdivIndexPtr);
    g_vdp1SubdivIndices = nullptr;
    g_vdp1SubdivVertexCapacity = 0u;
    g_vdp1SubdivIndexCapacity = 0u;
    g_vdp1SubdivQuadIndices.clear();
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
    g_splitMirrorsReady=false;
#endif
    g_sceneSubdivShadeStates.clear();
#if LAGI_FIELD_SUBDIV_CACHE
    g_fieldSubdivPositionSlots.clear();
#if LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
    g_nativeDynamicSubdivSlots.clear();
#endif
#endif
    freeVdp1Textures(true);
    freeMovieResources();

    if (g_probeShaderPatcher) {
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
        releaseGpuCorners();
#endif
        for(auto& program:g_gouraudMeshPrograms) {
            if(program) sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,program);
            program=nullptr;
        }
        for(unsigned i=0;i<2;++i) if(g_gouraudMeshRegistered[i]) {
            sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_gouraudMeshProgramIds[i]);
            g_gouraudMeshRegistered[i]=false;
        }
        for (auto& program : g_nativeBlendPrograms) {
            if (program) sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,program);
            program=nullptr;
        }
        if (g_gouraudScanlineGrayFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_gouraudScanlineGrayFragmentProgram);
            g_gouraudScanlineGrayFragmentProgram = nullptr;
        }
        if (g_texturedGouraudScanlineFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedGouraudScanlineFragmentProgram);
            g_texturedGouraudScanlineFragmentProgram = nullptr;
        }
        if (g_texturedGouraudFinalQuantFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedGouraudFinalQuantFragmentProgram);
            g_texturedGouraudFinalQuantFragmentProgram = nullptr;
        }
        if (g_texturedRgb555NoGouraudFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedRgb555NoGouraudFragmentProgram);
            g_texturedRgb555NoGouraudFragmentProgram = nullptr;
        }
        if (g_texturedGouraudNoQuantFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedGouraudNoQuantFragmentProgram);
            g_texturedGouraudNoQuantFragmentProgram = nullptr;
        }
        if (g_texturedGouraudNoInverseFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedGouraudNoInverseFragmentProgram);
            g_texturedGouraudNoInverseFragmentProgram = nullptr;
        }
        if (g_texturedPayloadProbeFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedPayloadProbeFragmentProgram);
            g_texturedPayloadProbeFragmentProgram = nullptr;
        }
        if (g_texturedLitNewtonFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedLitNewtonFragmentProgram);
            g_texturedLitNewtonFragmentProgram = nullptr;
        }
        if (g_texturedLitHalfFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedLitHalfFragmentProgram);
            g_texturedLitHalfFragmentProgram = nullptr;
        }
        if (g_texturedLitOpaqueFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedLitOpaqueFragmentProgram);
            g_texturedLitOpaqueFragmentProgram = nullptr;
        }
        if (g_texturedLitFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedLitFragmentProgram);
            g_texturedLitFragmentProgram = nullptr;
        }
        if (g_gouraudDebugFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_gouraudDebugFragmentProgram);
            g_gouraudDebugFragmentProgram = nullptr;
        }
        if (g_meshSubdivFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_meshSubdivFragmentProgram);
            g_meshSubdivFragmentProgram = nullptr;
        }
        if (g_meshTextureFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_meshTextureFragmentProgram);
            g_meshTextureFragmentProgram = nullptr;
        }
        if (g_vdp2Rbg0FragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_vdp2Rbg0FragmentProgram);
            g_vdp2Rbg0FragmentProgram = nullptr;
        }
        if(g_sceneNbg0AddProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_sceneNbg0AddProgram);
            g_sceneNbg0AddProgram=nullptr;
        }
        if(g_sceneNbg0ResolveProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_sceneNbg0ResolveProgram);
            g_sceneNbg0ResolveProgram=nullptr;
        }
        if(g_sceneNbg0OverProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_sceneNbg0OverProgram);
            g_sceneNbg0OverProgram=nullptr;
        }
        if (g_vdp2NbgFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_vdp2NbgFragmentProgram);
            g_vdp2NbgFragmentProgram = nullptr;
        }
        if (g_cinepakFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_cinepakFragmentProgram);
            g_cinepakFragmentProgram = nullptr;
        }
        if (g_stochasticFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_stochasticFragmentProgram);
            g_stochasticFragmentProgram=nullptr;
        }
        if (g_stochasticGouraudFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_stochasticGouraudFragmentProgram);
            g_stochasticGouraudFragmentProgram = nullptr;
        }
        if (g_movieTextureFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_movieTextureFragmentProgram);
            g_movieTextureFragmentProgram = nullptr;
        }
        if (g_textureFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_textureFragmentProgram);
            g_textureFragmentProgram = nullptr;
        }
        if (g_gouraudSubdivGrayFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_gouraudSubdivGrayFragmentProgram);
            g_gouraudSubdivGrayFragmentProgram = nullptr;
        }
        if (g_texturedGouraudSubdivFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_texturedGouraudSubdivFragmentProgram);
            g_texturedGouraudSubdivFragmentProgram = nullptr;
        }
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
        if(g_splitSubdivVertexProgram) {
            sceGxmShaderPatcherReleaseVertexProgram(g_probeShaderPatcher,g_splitSubdivVertexProgram);
            g_splitSubdivVertexProgram=nullptr;
        }
#endif
        if (g_gouraudSubdivVertexProgram) {
            sceGxmShaderPatcherReleaseVertexProgram(
                g_probeShaderPatcher, g_gouraudSubdivVertexProgram);
            g_gouraudSubdivVertexProgram = nullptr;
        }
        if (g_gouraudPayloadVertexProgram) {
            sceGxmShaderPatcherReleaseVertexProgram(
                g_probeShaderPatcher, g_gouraudPayloadVertexProgram);
            g_gouraudPayloadVertexProgram = nullptr;
        }
        if (g_textureVertexProgram) {
            sceGxmShaderPatcherReleaseVertexProgram(
                g_probeShaderPatcher, g_textureVertexProgram);
            g_textureVertexProgram = nullptr;
        }
        if (g_gouraudScanlineGrayFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_gouraudScanlineGrayFragmentProgramId);
            g_gouraudScanlineGrayFragmentRegistered = false;
        }
        if (g_texturedGouraudScanlineFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedGouraudScanlineFragmentProgramId);
            g_texturedGouraudScanlineFragmentRegistered = false;
        }
        if (g_texturedGouraudFinalQuantFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedGouraudFinalQuantFragmentProgramId);
            g_texturedGouraudFinalQuantFragmentRegistered = false;
        }
        if (g_texturedRgb555NoGouraudFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedRgb555NoGouraudFragmentProgramId);
            g_texturedRgb555NoGouraudFragmentRegistered = false;
        }
        if (g_texturedGouraudNoQuantFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedGouraudNoQuantFragmentProgramId);
            g_texturedGouraudNoQuantFragmentRegistered = false;
        }
        if (g_texturedGouraudNoInverseFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedGouraudNoInverseFragmentProgramId);
            g_texturedGouraudNoInverseFragmentRegistered = false;
        }
        if (g_texturedPayloadProbeFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedPayloadProbeFragmentProgramId);
            g_texturedPayloadProbeFragmentRegistered = false;
        }
        if (g_texturedLitNewtonFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedLitNewtonFragmentProgramId);
            g_texturedLitNewtonFragmentRegistered = false;
        }
        if (g_texturedLitHalfFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedLitHalfFragmentProgramId);
            g_texturedLitHalfFragmentRegistered = false;
        }
        if (g_texturedLitOpaqueFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedLitOpaqueFragmentProgramId);
            g_texturedLitOpaqueFragmentRegistered = false;
        }
        if (g_texturedLitFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedLitFragmentProgramId);
            g_texturedLitFragmentRegistered = false;
        }
        if (g_gouraudDebugFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_gouraudDebugFragmentProgramId);
            g_gouraudDebugFragmentRegistered = false;
        }
        if (g_meshFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_meshFragmentProgramId);
            g_meshFragmentRegistered = false;
        }
        if (g_vdp2Rbg0FragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_vdp2Rbg0FragmentProgramId);
            g_vdp2Rbg0FragmentRegistered = false;
            g_vdp2Rbg0Available = false;
        }
        if (g_vdp2NbgFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_vdp2NbgFragmentProgramId);
            g_vdp2NbgFragmentRegistered = false;
        }
        if(g_rgbaPresentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_rgbaPresentId);
            g_rgbaPresentRegistered=false;
        }
        if(g_sceneNbg0Registered) {
            sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_sceneNbg0Id);
            g_sceneNbg0Registered=false;
        }
        if (g_cinepakFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_cinepakFragmentProgramId);
            g_cinepakFragmentRegistered = false;
        }
        if (g_stochasticFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_stochasticFragmentProgramId);
            g_stochasticFragmentRegistered=false;
        }
        if (g_stochasticGouraudFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_stochasticGouraudFragmentProgramId);
            g_stochasticGouraudFragmentRegistered = false;
        }
        if (g_textureFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_textureFragmentProgramId);
            g_textureFragmentRegistered = false;
        }
        if (g_gouraudSubdivGrayFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_gouraudSubdivGrayFragmentProgramId);
            g_gouraudSubdivGrayFragmentRegistered = false;
        }
        if (g_texturedGouraudSubdivFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_texturedGouraudSubdivFragmentProgramId);
            g_texturedGouraudSubdivFragmentRegistered = false;
        }
        if (g_gouraudSubdivVertexRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_gouraudSubdivVertexProgramId);
            g_gouraudSubdivVertexRegistered = false;
        }
        if (g_gouraudPayloadVertexRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_gouraudPayloadVertexProgramId);
            g_gouraudPayloadVertexRegistered = false;
        }
        if (g_textureVertexRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_textureVertexProgramId);
            g_textureVertexRegistered = false;
        }

        if (g_colorOffsetAddFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_colorOffsetAddFragmentProgram);
            g_colorOffsetAddFragmentProgram = nullptr;
        }
        if (g_colorOffsetSubtractFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_colorOffsetSubtractFragmentProgram);
            g_colorOffsetSubtractFragmentProgram = nullptr;
        }
        if (g_fadeFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_fadeFragmentProgram);
            g_fadeFragmentProgram = nullptr;
        }
        if (g_probeFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(
                g_probeShaderPatcher, g_probeFragmentProgram);
            g_probeFragmentProgram = nullptr;
        }
        if(g_solidMeshFragmentProgram) {
            sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_solidMeshFragmentProgram);
            g_solidMeshFragmentProgram=nullptr;
        }
        if(g_solidMeshFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_solidMeshFragmentProgramId);
            g_solidMeshFragmentRegistered=false;
        }
        if (g_probeVertexProgram) {
            sceGxmShaderPatcherReleaseVertexProgram(
                g_probeShaderPatcher, g_probeVertexProgram);
            g_probeVertexProgram = nullptr;
        }

        if (g_probeFragmentRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_probeFragmentProgramId);
            g_probeFragmentRegistered = false;
        }
        if (g_probeVertexRegistered) {
            sceGxmShaderPatcherUnregisterProgram(
                g_probeShaderPatcher, g_probeVertexProgramId);
            g_probeVertexRegistered = false;
        }
        sceGxmShaderPatcherDestroy(g_probeShaderPatcher);
        g_probeShaderPatcher = nullptr;
    }

    if (g_probePatcherVertexUsseUid >= 0) {
        void* mem = nullptr;
        if (sceKernelGetMemBlockBase(g_probePatcherVertexUsseUid, &mem) >= 0 && mem)
            sceGxmUnmapVertexUsseMemory(mem);
        sceKernelFreeMemBlock(g_probePatcherVertexUsseUid);
        g_probePatcherVertexUsseUid = -1;
        g_probePatcherVertexUsse = nullptr;
    }

    if (g_probePatcherFragmentUsseUid >= 0) {
        void* mem = nullptr;
        if (sceKernelGetMemBlockBase(g_probePatcherFragmentUsseUid, &mem) >= 0 && mem)
            sceGxmUnmapFragmentUsseMemory(mem);
        sceKernelFreeMemBlock(g_probePatcherFragmentUsseUid);
        g_probePatcherFragmentUsseUid = -1;
        g_probePatcherFragmentUsse = nullptr;
    }

    if (g_probePatcherBufferUid >= 0) {
        void* mem = nullptr;
        if (sceKernelGetMemBlockBase(g_probePatcherBufferUid, &mem) >= 0 && mem)
            sceGxmUnmapMemory(mem);
        sceKernelFreeMemBlock(g_probePatcherBufferUid);
        g_probePatcherBufferUid = -1;
        g_probePatcherBuffer = nullptr;
    }

    if (g_probeSync2) {
        sceGxmSyncObjectDestroy(g_probeSync2);
        g_probeSync2 = nullptr;
    }
    if (g_probeSync) {
        sceGxmSyncObjectDestroy(g_probeSync);
        g_probeSync = nullptr;
    }

    auto freeProbeMapped = [](SceUID& uid, void*& ptr) {
        if (uid >= 0) {
            void* mem = nullptr;
            if (sceKernelGetMemBlockBase(uid, &mem) >= 0 && mem)
                sceGxmUnmapMemory(mem);
            sceKernelFreeMemBlock(uid);
            uid = -1;
            ptr = nullptr;
        }
    };

    void* cinepakResolvePtr = g_cinepakResolveColorBuffer;
    freeProbeMapped(g_cinepakResolveColorUid, cinepakResolvePtr);
    g_cinepakResolveColorBuffer = nullptr;
    g_cinepakResolveColorSurface = {};
    g_cinepakResolveTexture = {};

    void* sceneRbg0Ptr = g_sceneRbg0ColorBuffer;
    freeProbeMapped(g_sceneRbg0ColorUid, sceneRbg0Ptr);
    g_sceneRbg0ColorBuffer = nullptr;
#if LAGI_NATIVE_RBG_RESOLVE_REUSE
    g_nativeRbgResolveReuse.invalidate();
#endif
    g_sceneRbg0ColorSurface = {};
    g_sceneRbg0ResolvedTexture = {};

    void* colorPtr2 = g_probeColorBuffer2;
    freeProbeMapped(g_probeColorUid2, colorPtr2);
    g_probeColorBuffer2 = nullptr;

    void* colorPtr = g_probeColorBuffer;
    freeProbeMapped(g_probeColorUid, colorPtr);
    g_probeColorBuffer = nullptr;
    freeProbeMapped(g_probeDepthUid, g_probeDepth);
    freeProbeMapped(g_probeStencilUid, g_probeStencil);

    if (g_frontendHighRenderTarget) {
        sceGxmDestroyRenderTarget(g_frontendHighRenderTarget);
        g_frontendHighRenderTarget = nullptr;
    }
    if (g_sceneRbg0RenderTarget) {
        sceGxmDestroyRenderTarget(g_sceneRbg0RenderTarget);
        g_sceneRbg0RenderTarget = nullptr;
    }
    if (g_cinepakResolveRenderTarget) {
        sceGxmDestroyRenderTarget(g_cinepakResolveRenderTarget);
        g_cinepakResolveRenderTarget = nullptr;
    }
    if (g_movieRenderTarget) {
        sceGxmDestroyRenderTarget(g_movieRenderTarget);
        g_movieRenderTarget = nullptr;
    }
    if (g_cinepakPresentationRenderTarget) {
        sceGxmDestroyRenderTarget(g_cinepakPresentationRenderTarget);
        g_cinepakPresentationRenderTarget = nullptr;
    }
    if (g_probeRenderTargetHalf) {
        sceGxmDestroyRenderTarget(g_probeRenderTargetHalf);
        g_probeRenderTargetHalf = nullptr;
    }
    if (g_probeRenderTarget) {
        sceGxmDestroyRenderTarget(g_probeRenderTarget);
        g_probeRenderTarget = nullptr;
    }

    if (g_probeContext) {
        sceGxmDestroyContext(g_probeContext);
        g_probeContext = nullptr;
    }
    std::free(g_probeContextHost);
    g_probeContextHost = nullptr;
#if NEPTUNE_GEOMETRY_ARENA_PROBE
    releaseGeometryArena();
#endif

    if (g_probeFragmentUsseUid >= 0) {
        void* mem = nullptr;
        if (sceKernelGetMemBlockBase(g_probeFragmentUsseUid, &mem) >= 0 && mem)
            sceGxmUnmapFragmentUsseMemory(mem);
        sceKernelFreeMemBlock(g_probeFragmentUsseUid);
        g_probeFragmentUsseUid = -1;
        g_probeFragmentUsse = nullptr;
    }

    struct ProbeMappedBlock { SceUID* uid; void** ptr; };
    ProbeMappedBlock mapped[] = {
        { &g_probeVdmUid, &g_probeVdm },
        { &g_probeVertexUid, &g_probeVertex },
        { &g_probeFragmentUid, &g_probeFragment }
    };
    for (auto& block : mapped) {
        if (*block.uid >= 0) {
            void* mem = nullptr;
            if (sceKernelGetMemBlockBase(*block.uid, &mem) >= 0 && mem)
                sceGxmUnmapMemory(mem);
            sceKernelFreeMemBlock(*block.uid);
            *block.uid = -1;
            *block.ptr = nullptr;
        }
    }

    if (g_gxmInitialized) {
        sceGxmTerminate();
        g_gxmInitialized = false;
    }

    for (int i = 0; i < 2; ++i) {
        if (g_frameMem[i] >= 0) {
            sceKernelFreeMemBlock(g_frameMem[i]);
            g_frameMem[i] = -1;
        }
        g_frameBuffer[i] = nullptr;
    }
    g_drawBuffer = 0;
    g_viewerReady = false;
    g_probeDisplayingGxm = false;
    g_gxmDrawBuffer = 1;
}

void status(const char* text, unsigned int color)
{
    if (!text || g_statusCount >= kMaxStatus) return;

    if (g_suppressGxmInitPassStatus &&
        std::strncmp(text, "[PASS] GXM ", 11) == 0)
        return;

    StatusLine& line = g_status[g_statusCount++];
    std::strncpy(line.text, text, sizeof(line.text) - 1);
    line.text[sizeof(line.text) - 1] = 0;
    line.color = color;
}

void failure(const char* text)
{
    // Startup may still be showing the loading scanout: never hide the only
    // explanation for a failed native renderer behind the debug-screen toggle.
    logging::writef("[RendererFailure] %s\n", text ? text : "unknown");
    // If GXM initialization fails, stop suppressing its status stream so the
    // failure remains visible and future diagnostics are not hidden.
    g_suppressGxmInitPassStatus = false;
    status(text, 0xFF3030FFu);
}

void set_azel_alive(bool alive) { g_azelAlive = alive; }
void set_disc_alive(bool alive) { g_discAlive = alive; }

static unsigned int probeAlign4096(unsigned int size)
{
    return (size + 4095u) & ~4095u;
}

static void* probeGpuAlloc(unsigned int size, unsigned int attribs, SceUID* uid)
{
    const unsigned int bytes = probeAlign4096(size);
    *uid = sceKernelAllocMemBlock(
        "LagiGxmProbe", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,
        bytes, nullptr);
    if (*uid < 0)
        return nullptr;

    void* mem = nullptr;
    if (sceKernelGetMemBlockBase(*uid, &mem) < 0 || !mem) {
        sceKernelFreeMemBlock(*uid);
        *uid = -1;
        return nullptr;
    }

    if (sceGxmMapMemory(
            mem, bytes,
            static_cast<SceGxmMemoryAttribFlags>(attribs)) < 0) {
        sceKernelFreeMemBlock(*uid);
        *uid = -1;
        return nullptr;
    }

    return mem;
}

static void* probeCdramAlloc(unsigned int size, unsigned int attribs, SceUID* uid)
{
    const unsigned int bytes =
        (size + (256u * 1024u - 1u)) & ~(256u * 1024u - 1u);
    *uid = sceKernelAllocMemBlock(
        "LagiGxmProbeCDRAM", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,
        bytes, nullptr);
    if (*uid < 0)
        return nullptr;

    void* mem = nullptr;
    if (sceKernelGetMemBlockBase(*uid, &mem) < 0 || !mem) {
        sceKernelFreeMemBlock(*uid);
        *uid = -1;
        return nullptr;
    }

    if (sceGxmMapMemory(mem, bytes,
            static_cast<SceGxmMemoryAttribFlags>(attribs)) < 0) {
        sceKernelFreeMemBlock(*uid);
        *uid = -1;
        return nullptr;
    }
    return mem;
}

static void freeMovieMappedBlock(SceUID& uid, void*& memory)
{
    if (uid >= 0) {
        if (memory)
            sceGxmUnmapMemory(memory);
        sceKernelFreeMemBlock(uid);
    }
    uid = -1;
    memory = nullptr;
}

static void freeMovieResources()
{
    g_frontendRbgDecodedReady=false;
    g_frontendVdp2RawInitialized=false;
    freeMovieMappedBlock(g_movieTextureUid, g_movieTextureData);

    void* titlePixels = g_titleDecodedPixels;
    freeMovieMappedBlock(g_titleDecodedUid, titlePixels);
    g_titleDecodedPixels = nullptr;
    g_titleDecodedTexture = {};
    g_titleDecodedValid = false;

    void* vertices = g_movieVertices;
    freeMovieMappedBlock(g_movieVertexUid, vertices);
    g_movieVertices = nullptr;

    void* indices = g_movieIndices;
    freeMovieMappedBlock(g_movieIndexUid, indices);
    g_movieIndices = nullptr;

    void* windowVertices = g_vdp2WindowVertices;
    freeMovieMappedBlock(g_vdp2WindowVertexUid, windowVertices);
    g_vdp2WindowVertices = nullptr;

    void* windowIndices = g_vdp2WindowIndices;
    freeMovieMappedBlock(g_vdp2WindowIndexUid, windowIndices);
    g_vdp2WindowIndices = nullptr;

    void* resolveVertices = g_cinepakResolveVertices;
    freeMovieMappedBlock(g_cinepakResolveVertexUid, resolveVertices);
    g_cinepakResolveVertices = nullptr;

    void* resolveIndices = g_cinepakResolveIndices;
    freeMovieMappedBlock(g_cinepakResolveIndexUid, resolveIndices);
    g_cinepakResolveIndices = nullptr;

    g_movieTexture = {};
    g_movieWidth = 0;
    g_movieHeight = 0;
    g_movieStridePixels = 0;
    g_moviePayloadWidth = 0;
    g_moviePayloadHeight = 0;
    g_movieUsesCinepakPayload = false;
    g_movieUsesVdp2Title = false;
    g_movieFrameVisible = false;
    g_movieUploadLogged = false;
    g_movieRenderLogged = false;
}

// Caller owns the movie render slot. Do not read Azel memory on LagiRender
// or publish the scene's entire state merely to update movie subtitles.
static void publishMovieOverlaySnapshot()
{
    g_vdp2TextValid = g_pendingVdp2TextValid;
    if (!g_vdp2TextValid)
        return;
#if LAGI_TEXT_BANK_TRIAL
    g_textBanks.restore();
#endif
    std::memcpy(g_textBanks.front().vram, g_textBanks.pending().vram, sizeof(g_textBanks.front().vram));
    std::memcpy(g_textBanks.front().cram, g_textBanks.pending().cram, sizeof(g_textBanks.front().cram));
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    g_textPublishDebt.clear();
#endif
    std::memcpy(g_vdp2LineScroll, g_pendingVdp2LineScroll, sizeof(g_vdp2LineScroll));
    std::memcpy(g_vdp2MenuScroll, g_pendingVdp2MenuScroll, sizeof(g_vdp2MenuScroll));
    g_vdp2MenuId = 0u;
    g_vdp2SaveLayout = false;
    g_menuNbg2 = {};
}

bool movie_present_frame(
    const std::uint32_t* rgba,
    unsigned int width,
    unsigned int height,
    unsigned int pitchPixels)
{
    if (!g_gxmInitialized || !g_probeContext || !rgba ||
        !width || !height || pitchPixels < width)
        return false;

    // Scene presentation normally acquires this producer token in
    // presentation_wait_frame_slot(). Movie playback bypasses the scene presentation publish path,
    // so it must participate in the same one-frame ownership protocol itself.
    // Without this handoff a movie upload can race the dedicated render thread
    // or leave a ready notification disconnected from renderer ownership.
    MovieRenderSlotGuard renderSlot;
    if (!renderSlot)
        return false;

    MovieFrameGuard guard;
    if (!guard)
        return false;

    const unsigned int stridePixels = (width + 7u) & ~7u;
    if (!g_movieTextureData || width != g_movieWidth ||
        height != g_movieHeight || stridePixels != g_movieStridePixels) {
        freeMovieResources();

        const unsigned int textureBytes =
            stridePixels * height * sizeof(std::uint32_t);
        g_movieTextureData = probeGpuAlloc(
            textureBytes,
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_movieTextureUid);
        g_movieVertices = static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(
                4u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_movieVertexUid));
        g_movieIndices = static_cast<std::uint16_t*>(
            probeGpuAlloc(
                6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_movieIndexUid));

        // Each of the two complementary parameters can expose up to three
        // spans per row with two windows. Keep both geometry ranges immutable
        // until their GPU submissions finish.
        constexpr unsigned int kWindowMaxQuads = lagi::RbgWindowMaxSpans * 2u;
        g_vdp2WindowVertices = static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(
                kWindowMaxQuads * 4u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2WindowVertexUid));
        g_vdp2WindowIndices = static_cast<std::uint16_t*>(
            probeGpuAlloc(
                kWindowMaxQuads * 6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2WindowIndexUid));

        if (!g_movieTextureData || !g_movieVertices || !g_movieIndices ||
            !g_vdp2WindowVertices || !g_vdp2WindowIndices) {
            freeMovieResources();
            return false;
        }

        if (sceGxmTextureInitLinear(
                &g_movieTexture,
                g_movieTextureData,
                SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
                width,
                height,
                0) < 0) {
            freeMovieResources();
            return false;
        }
        sceGxmTextureSetMinFilter(
            &g_movieTexture, SCE_GXM_TEXTURE_FILTER_LINEAR);
        sceGxmTextureSetMagFilter(
            &g_movieTexture, SCE_GXM_TEXTURE_FILTER_LINEAR);

        // Full-screen movie presentation preserves the source aspect while
        // filling the Vita output vertically. Wider-than-display movies are
        // clipped symmetrically at the left/right edges rather than distorted.
        // Exactly two output pixels per source pixel, centered in scanout.
        const float xExtent = 2.0f * float(width) / float(kCinepakOutputWidth);
        const float yExtent = 2.0f * float(height) / float(kCinepakOutputHeight);
        g_movieVertices[0] = {-xExtent,  yExtent, 0.5f, 0.0f, 0.0f};
        g_movieVertices[1] = { xExtent,  yExtent, 0.5f, 1.0f, 0.0f};
        g_movieVertices[2] = {-xExtent, -yExtent, 0.5f, 0.0f, 1.0f};
        g_movieVertices[3] = { xExtent, -yExtent, 0.5f, 1.0f, 1.0f};
        const std::uint16_t indices[6] = {0, 1, 2, 2, 1, 3};
        std::memcpy(g_movieIndices, indices, sizeof(indices));

        g_movieWidth = width;
        g_movieHeight = height;
        g_movieStridePixels = stridePixels;
    }

    g_movieUsesCinepakPayload = false;
    g_movieUsesVdp2Title = false;
    g_moviePayloadWidth = 0;
    g_moviePayloadHeight = 0;

    auto* destination = static_cast<std::uint32_t*>(g_movieTextureData);
    for (unsigned int y = 0; y < height; ++y) {
        std::memcpy(
            destination + y * g_movieStridePixels,
            rgba + y * pitchPixels,
            width * sizeof(std::uint32_t));
    }
    g_movieFrameVisible = true;
    if (!g_movieUploadLogged) {
        logging::writef(
            "[MovieRender] first upload %ux%u pitch=%u textureStride=%u\n",
            width, height, pitchPixels, g_movieStridePixels);
        g_movieUploadLogged = true;
    }

    publishMovieOverlaySnapshot();

    if (!renderSlot.publish()) {
        logging::writef("[MovieRender] FAIL publish render slot\n");
        return false;
    }
    return true;
}

bool movie_present_cinepak_payload(
    const std::uint32_t* payload,
    unsigned int payloadWidth,
    unsigned int payloadHeight,
    unsigned int sourceWidth,
    unsigned int sourceHeight)
{
    if (!g_gxmInitialized || !g_probeContext || !payload ||
        !payloadWidth || !payloadHeight || !sourceWidth || !sourceHeight)
        return false;

    MovieRenderSlotGuard renderSlot;
    if (!renderSlot)
        return false;

    MovieFrameGuard guard;
    if (!guard)
        return false;

    // The payload texture is eight RGBA8 texels per 4x4 source block.
    // payloadWidth is therefore naturally 8-texel aligned.
    if (!g_movieTextureData ||
        sourceWidth != g_movieWidth ||
        sourceHeight != g_movieHeight ||
        payloadWidth != g_moviePayloadWidth ||
        payloadHeight != g_moviePayloadHeight ||
        !g_movieUsesCinepakPayload) {
        freeMovieResources();

        const unsigned int textureBytes =
            payloadWidth * payloadHeight * sizeof(std::uint32_t);
        g_movieTextureData = probeGpuAlloc(
            textureBytes,
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_movieTextureUid);
        g_movieVertices = static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(
                4u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_movieVertexUid));
        g_movieIndices = static_cast<std::uint16_t*>(
            probeGpuAlloc(
                6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_movieIndexUid));
        g_cinepakResolveVertices = static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(
                4u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_cinepakResolveVertexUid));
        g_cinepakResolveIndices = static_cast<std::uint16_t*>(
            probeGpuAlloc(
                6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_cinepakResolveIndexUid));
        if (!g_movieTextureData || !g_movieVertices || !g_movieIndices ||
            !g_cinepakResolveVertices || !g_cinepakResolveIndices) {
            freeMovieResources();
            return false;
        }

        if (sceGxmTextureInitLinear(
                &g_movieTexture,
                g_movieTextureData,
                SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
                payloadWidth,
                payloadHeight,
                0) < 0) {
            freeMovieResources();
            return false;
        }
        sceGxmTextureSetMinFilter(
            &g_movieTexture, SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMagFilter(
            &g_movieTexture, SCE_GXM_TEXTURE_FILTER_POINT);

        if (sourceWidth > static_cast<unsigned int>(kWidth / 2) ||
            sourceHeight > static_cast<unsigned int>(kHeight / 2)) {
            logging::writef(
                "[MovieRender] Cinepak source %ux%u exceeds resolve surface\n",
                sourceWidth, sourceHeight);
            freeMovieResources();
            return false;
        }
        if (sceGxmTextureInitLinearStrided(
                &g_cinepakResolveTexture,
                g_cinepakResolveColorBuffer,
                SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
                sourceWidth,
                sourceHeight,
                512u * sizeof(std::uint32_t)) < 0) {
            freeMovieResources();
            return false;
        }
        sceGxmTextureSetMinFilter(
            &g_cinepakResolveTexture, SCE_GXM_TEXTURE_FILTER_LINEAR);
        sceGxmTextureSetMagFilter(
            &g_cinepakResolveTexture, SCE_GXM_TEXTURE_FILTER_LINEAR);

        g_cinepakResolveVertices[0] = {-1.0f,  1.0f, 0.5f, 0.0f, 0.0f};
        g_cinepakResolveVertices[1] = { 1.0f,  1.0f, 0.5f, 1.0f, 0.0f};
        g_cinepakResolveVertices[2] = {-1.0f, -1.0f, 0.5f, 0.0f, 1.0f};
        g_cinepakResolveVertices[3] = { 1.0f, -1.0f, 0.5f, 1.0f, 1.0f};
        const std::uint16_t resolveIndices[6] = {0, 1, 2, 2, 1, 3};
        std::memcpy(
            g_cinepakResolveIndices, resolveIndices, sizeof(resolveIndices));

        // Exact 2x geometry in the dedicated 640x368 display framebuffer.
        const float xExtent = 2.0f * float(sourceWidth) / float(kCinepakOutputWidth);
        const float yExtent = 2.0f * float(sourceHeight) / float(kCinepakOutputHeight);
        g_movieVertices[0] = {-xExtent,  yExtent, 0.5f, 0.0f, 0.0f};
        g_movieVertices[1] = { xExtent,  yExtent, 0.5f, 1.0f, 0.0f};
        g_movieVertices[2] = {-xExtent, -yExtent, 0.5f, 0.0f, 1.0f};
        g_movieVertices[3] = { xExtent, -yExtent, 0.5f, 1.0f, 1.0f};
        const std::uint16_t indices[6] = {0, 1, 2, 2, 1, 3};
        std::memcpy(g_movieIndices, indices, sizeof(indices));

        g_movieWidth = sourceWidth;
        g_movieHeight = sourceHeight;
        g_movieStridePixels = 0;
        g_moviePayloadWidth = payloadWidth;
        g_moviePayloadHeight = payloadHeight;
        g_movieUsesCinepakPayload = true;
        g_movieUsesVdp2Title = false;
    }

    std::memcpy(
        g_movieTextureData,
        payload,
        static_cast<std::size_t>(payloadWidth) *
            payloadHeight * sizeof(std::uint32_t));

    g_movieFrameVisible = true;
    if (!g_movieUploadLogged) {
        logging::writef(
            "[MovieRender] SGX Cinepak payload %ux%u for %ux%u source\n",
            payloadWidth, payloadHeight, sourceWidth, sourceHeight);
        g_movieUploadLogged = true;
    }

    publishMovieOverlaySnapshot();
    if (!renderSlot.publish()) {
        logging::writef("[MovieRender] FAIL publish SGX Cinepak slot\n");
        return false;
    }
    return true;
}

bool movie_republish_frame()
{
    MovieRenderSlotGuard renderSlot;
    if (!renderSlot)
        return false;

    MovieFrameGuard guard;
    if (!guard || !g_movieFrameVisible || !g_movieTextureData)
        return false;

    if (!g_movieUsesVdp2Title)
        publishMovieOverlaySnapshot();
    return renderSlot.publish();
}

static RbgGpuState makeRbgGpuState(const FrontendRbg0State& state)
{
    RbgGpuState rbg{};
    rbg.enabled=(state.bgon&0x10u)!=0;
    rbg.layerEnable=state.bgon;
    rbg.backColor=state.backColor;
    rbg.ramctl=state.ramctl;
    static unsigned bankReports=0,lastRamctl=~0u;
    if(rbg.enabled && lastRamctl!=state.ramctl && bankReports<16) {
        ++bankReports;lastRamctl=state.ramctl;
        logging::writef("[RBG0BankAccess] RAMCTL=%04X mapA=%05X nameRoleA=%u mapB=%05X nameRoleB=%u\n",
            unsigned(state.ramctl),unsigned(state.planeA[0]),
            lagi::rbgBankRole(state.ramctl,state.planeA[0]),unsigned(state.planeB[0]),
            lagi::rbgBankRole(state.ramctl,state.planeB[0]));
    }
    for (unsigned int i = 0; i < 16u; ++i) {
        rbg.planesA[i] =
            static_cast<float>(state.planeA[i]);
        rbg.planesB[i] =
            static_cast<float>(state.planeB[i]);
    }

    // Four float4 uniforms carry only renderer-facing VDP2 register state.
    // Values are all <= 19 bits (or 16-bit registers), exactly representable
    // as floats on SGX. The shader continues to fetch tile/parameter/
    // coefficient/window data from the raw VRAM snapshot.
    rbg.ctrl[0] = static_cast<float>(state.rpmd);
    rbg.plsz = static_cast<float>(state.plsz);
    rbg.format[0] = static_cast<float>(state.chctlb);
    rbg.format[1] = static_cast<float>(state.pncr);
    rbg.format[2] = static_cast<float>(state.craofb);
    rbg.format[3] = static_cast<float>(state.plsz);
    // Low two bits are plane size, next two are the native screen-over
    // mode; bit 4 disables transparent-dot handling (R0TPON).
    const unsigned transparentDisable = (state.bgon & 0x1000u) ? 16u : 0u;
    rbg.parameterFormat[0] = static_cast<float>(
        state.plsz | (state.screenOverA << 2) | transparentDisable);
    rbg.parameterFormat[1] = static_cast<float>(
        state.plszB | (state.screenOverB << 2) | transparentDisable);
    rbg.ctrl[1] = static_cast<float>(state.ktctl);
    rbg.ctrl[2] = static_cast<float>(state.ktaof);
    rbg.ctrl[3] = static_cast<float>(state.wctlc);

    rbg.ctrl[4] = static_cast<float>(state.wctld);
    rbg.ctrl[5] =
        static_cast<float>(state.lineWindow0Address);
    rbg.ctrl[6] =
        static_cast<float>(state.lineWindow1Address);
    rbg.ctrl[7] =
        static_cast<float>(state.lineWindowMask);

    for (unsigned int i = 0; i < 4u; ++i) {
        rbg.ctrl[8u + i] =
            static_cast<float>(state.window0[i]);
        rbg.ctrl[12u + i] =
            static_cast<float>(state.window1[i]);
        rbg.coefficientA[i] = state.coefficientA[i];
        rbg.coefficientB[i] = state.coefficientB[i];
    }
    for (unsigned int i = 0; i < 8u; ++i) {
        rbg.transformA[i] = state.transformA[i];
        rbg.transformB[i] = state.transformB[i];
    }
    rbg.fixedCoefficientA = state.fixedCoefficientA;
    rbg.fixedCoefficientB = state.fixedCoefficientB;
    rbg.coefficientA[3] = static_cast<float>(state.overPatternA);
    rbg.coefficientB[3] = static_cast<float>(state.overPatternB);
    return rbg;
}

void frontend_set_rbg0_state(const FrontendRbg0State& state)
{
    g_movieRbg0 = makeRbgGpuState(state);
}

#if LAGI_VDP2_STAGING_TRACE
struct Vdp2StagingTrace {
    bool active=false;
    unsigned bgCalls=0,textCalls=0,skipped=0,blocks=0,changed=0,changedBytes=0;
    std::uint64_t stateUs=0,vramUs=0,cramUs=0,scanUs=0,shadowCopyUs=0,
        textVramUs=0,textCramUs=0,textLineUs=0;
};
static Vdp2StagingTrace g_vdp2StagingTrace{};
void presentation_vdp2_staging_trace_begin(bool active) {
    g_vdp2StagingTrace={};g_vdp2StagingTrace.active=active;
}
void presentation_vdp2_staging_trace_report(std::uint64_t frame,std::uint64_t request) {
    const auto& t=g_vdp2StagingTrace;
    if(!t.active)return;
    logging::writef("[BattleVdp2Stage] frame=%llu request=%llu bgCalls=%u textCalls=%u skipped=%u "
        "blocks=%u changed=%u changedBytes=%u state=%llu vramCopy=%llu cramCopy=%llu "
        "scan=%llu shadowCopy=%llu textVramCopy=%llu textCramCopy=%llu textLineCopy=%llu\n",
        static_cast<unsigned long long>(frame),static_cast<unsigned long long>(request),
        t.bgCalls,t.textCalls,t.skipped,t.blocks,t.changed,t.changedBytes,
        static_cast<unsigned long long>(t.stateUs),static_cast<unsigned long long>(t.vramUs),
        static_cast<unsigned long long>(t.cramUs),static_cast<unsigned long long>(t.scanUs),
        static_cast<unsigned long long>(t.shadowCopyUs),static_cast<unsigned long long>(t.textVramUs),
        static_cast<unsigned long long>(t.textCramUs),static_cast<unsigned long long>(t.textLineUs));
}
#endif
void presentation_set_vdp2_background(const FrontendRbg0State& state,
    const unsigned char* vram, const unsigned char* cram, bool enabled,
    unsigned int incrementalScope,std::uint32_t producerFrame)
{
#if LAGI_VDP2_INCREMENTAL_COMPARE
    static lagi::vdp2_dirty::ScanPolicy scanPolicy{};
#else
    (void)incrementalScope;(void)producerFrame;
#endif
    // Producer staging only; publish transfers ownership with the world frame.
    g_pendingSceneRbg0Enabled = enabled && vram && cram;
#if LAGI_VDP2_STAGING_TRACE
    auto& trace=g_vdp2StagingTrace;
    const bool measure=trace.active;
    if(measure)++trace.bgCalls;
#endif
    if (!vram || !cram || (!enabled && !(state.bgon&1u))) {
#if LAGI_VDP2_INCREMENTAL_COMPARE
        scanPolicy.skipped();
#endif
#if LAGI_VDP2_STAGING_TRACE
        if(measure)++trace.skipped;
#endif
        return;
    }
#if LAGI_VDP2_STAGING_TRACE
    auto stageStart=measure?sceKernelGetProcessTimeWide():0u;
#endif
    g_pendingSceneRbg0 = makeRbgGpuState(state);
#if LAGI_VDP2_NEON_BLOCK_COMPARE
    static bool compareReported=false;
    if(!compareReported){compareReported=true;logging::writef("[VDP2BlockCompare] exact=1 backend=%s\n",lagi::vdp2BlockCompareBackend());}
#endif
#if LAGI_VDP2_STAGING_TRACE
    if(measure){const auto now=sceKernelGetProcessTimeWide();trace.stateUs+=now-stageStart;stageStart=now;}
#endif
#if LAGI_VDP2_DIRTY_AUDIT
    static_assert(kSceneVdp2BlockCount==lagi::vdp2_dirty::blockCount &&
                  kSceneVdp2BlockBytes==lagi::vdp2_dirty::blockBytes,"VDP2 audit layout mismatch");
    if(!g_stagedSceneVdp2RawInitialized)lagi::vdp2_dirty::invalidate();
    const auto candidates=lagi::vdp2_dirty::candidates;
    lagi::vdp2_dirty::Observation audit{};
#endif
#if LAGI_VDP2_INCREMENTAL_COMPARE
    scanPolicy.noteFrame(producerFrame);
    const bool fullScan=scanPolicy.begin(incrementalScope,
        g_stagedSceneVdp2RawInitialized,LAGI_VDP2_INCREMENTAL_VERIFY!=0 || candidates.isAll());
    unsigned skippedBlocks=0;
#endif
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    const unsigned bank=g_pendingSceneVdp2Raw==g_sceneVdp2RawBuffers[0]?0u:1u;
    const bool partialCopy=!fullScan || (LAGI_VDP2_INCREMENTAL_VERIFY && incrementalScope &&
        !scanPolicy.latched && g_stagedSceneVdp2RawInitialized && !candidates.isAll());
    if(!partialCopy) {
#endif
    std::memcpy(g_pendingSceneVdp2Raw, vram, 0x80000u);
#if LAGI_VDP2_STAGING_TRACE
    if(measure){const auto now=sceKernelGetProcessTimeWide();trace.vramUs+=now-stageStart;stageStart=now;}
#endif
    std::memcpy(g_pendingSceneVdp2Raw + 0x80000u, cram, 0x1000u);
#if LAGI_VDP2_STAGING_TRACE
    if(measure){const auto now=sceKernelGetProcessTimeWide();trace.cramUs+=now-stageStart;stageStart=now;}
#endif
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    } else {
#if LAGI_VDP2_STAGING_TRACE
        if(measure)stageStart=sceKernelGetProcessTimeWide();
#endif
    }
#endif
    for (unsigned int block = 0u; block < kSceneVdp2BlockCount; ++block) {
        const std::size_t offset =
            static_cast<std::size_t>(block) * kSceneVdp2BlockBytes;
        const std::size_t bytes = std::min<std::size_t>(
            kSceneVdp2BlockBytes, kRawVdp2Bytes - offset);
#if LAGI_VDP2_INCREMENTAL_COMPARE
        if(!lagi::vdp2_dirty::shouldCompare(candidates,block,fullScan)){
            // Pending/published arrays alternate: even skipped blocks must
            // receive the latest staged generation, not a stale bank value.
            g_pendingSceneVdp2BlockGenerations[block]=
                g_stagedSceneVdp2BlockGenerations[block];
            ++skippedBlocks;
            continue;
        }
#endif
        const unsigned char* blockSource=g_pendingSceneVdp2Raw+offset;
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
        if(partialCopy)blockSource=block<128?vram+offset:cram;
#endif
        const bool different = !g_stagedSceneVdp2RawInitialized ||
#if LAGI_VDP2_NEON_BLOCK_COMPARE
            !lagi::vdp2BlockEqual(g_stagedSceneVdp2RawShadow + offset,
                blockSource, bytes)
#else
            std::memcmp(g_stagedSceneVdp2RawShadow + offset,
                blockSource, bytes) != 0
#endif
            ;
#if LAGI_VDP2_DIRTY_AUDIT
        audit.observe(candidates,block,different);
#endif
        if (different) {
#if LAGI_VDP2_STAGING_TRACE
            const auto shadowStart=measure?sceKernelGetProcessTimeWide():0u;
#endif
            std::memcpy(g_stagedSceneVdp2RawShadow + offset,blockSource,bytes);
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
            g_bgCopyDebt.changed(block);
#endif
#if LAGI_VDP2_STAGING_TRACE
            if(measure){trace.shadowCopyUs+=sceKernelGetProcessTimeWide()-shadowStart;
                ++trace.changed;trace.changedBytes+=static_cast<unsigned>(bytes);}
#endif
            // Reserve zero as the never-published value so wraparound cannot
            // accidentally look like a pristine block.
            g_stagedSceneVdp2BlockGenerations[block]=lagi::vdp2_dirty::nextGeneration(g_stagedSceneVdp2BlockGenerations[block]);
        }
        g_pendingSceneVdp2BlockGenerations[block] =
            g_stagedSceneVdp2BlockGenerations[block];
    }
#if LAGI_VDP2_STAGING_TRACE
    if(measure){
        trace.scanUs+=sceKernelGetProcessTimeWide()-stageStart;
        trace.blocks+=kSceneVdp2BlockCount
#if LAGI_VDP2_INCREMENTAL_COMPARE
            -skippedBlocks
#endif
            ;
    }
#endif
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    unsigned bgCopied=kSceneVdp2BlockCount;
    if(partialCopy){
#if LAGI_VDP2_STAGING_TRACE
        auto copyStart=measure?sceKernelGetProcessTimeWide():0u;
#endif
        bgCopied=lagi::vdp2_snapshot::copyMarked(g_pendingSceneVdp2Raw,
            g_stagedSceneVdp2RawShadow,g_bgCopyDebt.stale[bank],0,128);
#if LAGI_VDP2_STAGING_TRACE
        if(measure){const auto now=sceKernelGetProcessTimeWide();trace.vramUs+=now-copyStart;copyStart=now;}
#endif
        bgCopied+=lagi::vdp2_snapshot::copyMarked(g_pendingSceneVdp2Raw+0x80000u,
            g_stagedSceneVdp2RawShadow+0x80000u,g_bgCopyDebt.stale[bank],128,1);
#if LAGI_VDP2_STAGING_TRACE
        if(measure)trace.cramUs+=sceKernelGetProcessTimeWide()-copyStart;
#endif
    }
    unsigned verifyMismatch=0;
    if(partialCopy && LAGI_VDP2_INCREMENTAL_VERIFY){
        verifyMismatch+=lagi::vdp2_snapshot::repairMismatch(g_pendingSceneVdp2Raw,vram,0x80000u);
        verifyMismatch+=lagi::vdp2_snapshot::repairMismatch(g_pendingSceneVdp2Raw+0x80000u,cram,0x1000u);
        if(verifyMismatch){scanPolicy.mismatch();g_bgCopyDebt.invalidate(bank^1u);}
    }
    g_bgCopyDebt.completed(bank);
    static unsigned long long copyStages=0,copyBlocks=0,copyPartial=0,copyMismatch=0;
    ++copyStages;copyBlocks+=bgCopied;copyPartial+=partialCopy;copyMismatch+=verifyMismatch;
    if(copyStages<=8 || copyStages%120==0 || verifyMismatch)
        logging::writef("[VDP2SnapshotBg] stage=%llu frame=%u scope=%u bank=%u partial=%u copied=%u totalCopied=%llu partialStages=%llu verify=%u mismatch=%u totalMismatch=%llu\n",
            copyStages,unsigned(producerFrame),incrementalScope,bank,unsigned(partialCopy),bgCopied,copyBlocks,copyPartial,
            unsigned(LAGI_VDP2_INCREMENTAL_VERIFY!=0),verifyMismatch,copyMismatch);
#endif
    g_stagedSceneVdp2RawInitialized = true;
    g_pendingSceneVdp2RawDirty = true;
#if LAGI_VDP2_DIRTY_AUDIT
    lagi::vdp2_dirty::candidates.clear(); // successful background stage only
#if LAGI_VDP2_INCREMENTAL_COMPARE
    const bool newlyLatched=incrementalScope && audit.uncovered && !scanPolicy.latched;
    if(incrementalScope && audit.uncovered)scanPolicy.mismatch();
#endif
    static unsigned long long serial=0,totalTouched=0,totalChanged=0,totalMissed=0,totalConservative=0;
    static unsigned missReports=0;
    static lagi::vdp2_dirty::Mask cumulativeMisses{};
    ++serial;totalTouched+=audit.touched;totalChanged+=audit.changed;
    totalMissed+=audit.uncovered;totalConservative+=audit.conservative;
    for(unsigned i=0;i<3;++i)cumulativeMisses.words[i]|=audit.misses.words[i];
#if LAGI_VDP2_INCREMENTAL_COMPARE
    static unsigned long long fullStages=0,partialStages=0,scopedStages=0,
        scopedFullStages=0,totalCompared=0,totalSkipped=0,potentialSkipped=0;
    fullStages+=fullScan;partialStages+=!fullScan;
    scopedStages+=incrementalScope!=0;scopedFullStages+=(incrementalScope!=0 && fullScan);
    totalCompared+=kSceneVdp2BlockCount-skippedBlocks;totalSkipped+=skippedBlocks;
    if(incrementalScope)potentialSkipped+=kSceneVdp2BlockCount-audit.touched;
    if(serial<=8 || serial%120==0 || newlyLatched){
        logging::writef("[VDP2Incremental] stage=%llu frame=%u scope=%u verify=%u full=%u compared=%u skipped=%u latched=%u "
            "fullStages=%llu partialStages=%llu scopedStages=%llu scopedFullStages=%llu totalCompared=%llu totalSkipped=%llu scopedPotentialSkipped=%llu\n",
            serial,static_cast<unsigned>(producerFrame),incrementalScope,unsigned(LAGI_VDP2_INCREMENTAL_VERIFY!=0),unsigned(fullScan),
            kSceneVdp2BlockCount-skippedBlocks,skippedBlocks,unsigned(scanPolicy.latched),
            fullStages,partialStages,scopedStages,scopedFullStages,totalCompared,totalSkipped,potentialSkipped);
    }
#endif
    if(serial<=8 || serial%120==0 || (audit.uncovered && missReports<16)){
        if(audit.uncovered)++missReports;
        logging::writef("[VDP2DirtyAudit] stage=%llu touched=%u changed=%u uncovered=%u conservative=%u "
            "missMask=%016llx:%016llx:%016llx cumulativeMissMask=%016llx:%016llx:%016llx "
            "totals=%llu/%llu/%llu/%llu fullScan=%u\n",
            serial,audit.touched,audit.changed,audit.uncovered,audit.conservative,
            static_cast<unsigned long long>(audit.misses.words[2]),
            static_cast<unsigned long long>(audit.misses.words[1]),
            static_cast<unsigned long long>(audit.misses.words[0]),
            static_cast<unsigned long long>(cumulativeMisses.words[2]),
            static_cast<unsigned long long>(cumulativeMisses.words[1]),
            static_cast<unsigned long long>(cumulativeMisses.words[0]),
            totalTouched,totalChanged,totalMissed,totalConservative,
#if LAGI_VDP2_INCREMENTAL_COMPARE
            unsigned(fullScan)
#else
            1u
#endif
            );
    }
#endif
}

bool frontend_present_vdp2(
    const unsigned char* vram,
    const unsigned char* cram,
    unsigned int layout,
    int scrollX,
    int scrollY,
    unsigned int flags,
    unsigned int tvmd)
{
    if (!g_gxmInitialized || !g_probeContext || !vram || !cram)
        return false;

    MovieRenderSlotGuard renderSlot;
    if (!renderSlot)
        return false;

    // The producer owns the render slot here, so it is safe to replace the
    // published VDP1 front-end snapshot without racing the render thread.
    azel_bridge::publish_frame();

    MovieFrameGuard guard;
    if (!guard)
        return false;

    constexpr unsigned int rawWidth = 512u;
    constexpr unsigned int rawHeight = 258u;
    constexpr unsigned int rawBytes =
        rawWidth * rawHeight * sizeof(std::uint32_t);
    constexpr unsigned int vramBytes = 0x80000u;
    constexpr unsigned int cramBytes = 0x1000u;

    if (!g_movieTextureData ||
        !g_movieUsesVdp2Title ||
        g_moviePayloadWidth != rawWidth ||
        g_moviePayloadHeight != rawHeight) {
        freeMovieResources();

        // D5 name entry samples this raw Saturn image through RBG/NBG shaders.
        // Keep this VDP2-only path local; ordinary movie/selector allocation
        // paths above are deliberately unchanged.
        g_movieTextureData = probeCdramAlloc(
            rawBytes,SCE_GXM_MEMORY_ATTRIB_READ,&g_movieTextureUid);
        const bool frontendRawInCdram=g_movieTextureData!=nullptr;
        if(!g_movieTextureData)
            g_movieTextureData=probeGpuAlloc(
                rawBytes,SCE_GXM_MEMORY_ATTRIB_READ,&g_movieTextureUid);
        logging::writef("[FrontendVdp2Memory] cdram=%u payloadBytes=%u\n",
            frontendRawInCdram?1u:0u,rawBytes);
        // freeMovieResources() also releases RPMD3 coverage. The raw VDP2
        // frontend must own this allocation too, not depend on a prior RGBA
        // movie having allocated it. Otherwise A silently covers B's pixels.
        g_vdp2WindowVertices = static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(lagi::RbgWindowMaxSpans * 2u * 4u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ, &g_vdp2WindowVertexUid));
        g_vdp2WindowIndices = static_cast<std::uint16_t*>(
            probeGpuAlloc(lagi::RbgWindowMaxSpans * 2u * 6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ, &g_vdp2WindowIndexUid));
        g_movieVertices = static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(
                8u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_movieVertexUid));
        g_movieIndices = static_cast<std::uint16_t*>(
            probeGpuAlloc(
                6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_movieIndexUid));
        if (!g_movieTextureData || !g_movieVertices || !g_movieIndices ||
            !g_vdp2WindowVertices || !g_vdp2WindowIndices) {
            freeMovieResources();
            return false;
        }

        if (sceGxmTextureInitLinear(
                &g_movieTexture,
                g_movieTextureData,
                SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
                rawWidth,
                rawHeight,
                0) < 0) {
            freeMovieResources();
            return false;
        }
        sceGxmTextureSetMinFilter(
            &g_movieTexture, SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMagFilter(
            &g_movieTexture, SCE_GXM_TEXTURE_FILTER_POINT);

        // Saturn full-screen UI is displayed at 4:3 and fills the Vita
        // vertically. The movie render target is cleared to opaque black,
        // providing the pillar bars outside this quad.
        const float displayAspect =
            static_cast<float>(viewerRenderWidth()) /
            static_cast<float>(viewerRenderHeight());
        const float xExtent =
            (4.0f / 3.0f) / displayAspect;
        const float yExtent = 1.0f;
        g_movieVertices[0] = {-xExtent,  yExtent, 0.5f, 0.0f, 0.0f};
        g_movieVertices[1] = { xExtent,  yExtent, 0.5f, 1.0f, 0.0f};
        g_movieVertices[2] = {-xExtent, -yExtent, 0.5f, 0.0f, 1.0f};
        g_movieVertices[3] = { xExtent, -yExtent, 0.5f, 1.0f, 1.0f};
        // A separate mapped quad fills the native RBG resolve target; the
        // first quad retains the accepted 4:3 frontend presentation layout.
        g_movieVertices[4] = {-1, 1, 0.5f, 0, 0};
        g_movieVertices[5] = { 1, 1, 0.5f, 1, 0};
        g_movieVertices[6] = {-1,-1, 0.5f, 0, 1};
        g_movieVertices[7] = { 1,-1, 0.5f, 1, 1};
        const std::uint16_t indices[6] = {0, 1, 2, 2, 1, 3};
        std::memcpy(g_movieIndices, indices, sizeof(indices));

        g_movieWidth = 352u;
        g_movieHeight = 224u;
        g_movieStridePixels = 0u;
        g_moviePayloadWidth = rawWidth;
        g_moviePayloadHeight = rawHeight;
        g_movieUsesCinepakPayload = false;
        g_movieUsesVdp2Title = true;
        g_movieUploadLogged = false;
        g_movieRenderLogged = false;
    }

    auto* raw = static_cast<unsigned char*>(g_movieTextureData);
    std::memcpy(raw, vram, vramBytes);
    std::memcpy(raw + vramBytes, cram, cramBytes);
    if(LAGI_RBG_DECODED_PAGES && layout!=0u) {
        // Track the producer's cached-memory source, not GPU-local readback.
        // MovieFrameGuard serializes this snapshot with frontend rendering.
        for(unsigned block=0;block<kSceneVdp2BlockCount;++block) {
            const unsigned offset=block*kSceneVdp2BlockBytes;
            const unsigned bytes=std::min(kSceneVdp2BlockBytes,kRawVdp2Bytes-offset);
            const unsigned char* source=offset<vramBytes?vram+offset:cram+offset-vramBytes;
            if(!g_frontendVdp2RawInitialized ||
                std::memcmp(g_frontendVdp2RawShadow+offset,source,bytes)!=0) {
                std::memcpy(g_frontendVdp2RawShadow+offset,source,bytes);
                if(++g_frontendVdp2Generations[block]==0)++g_frontendVdp2Generations[block];
            }
        }
        g_frontendVdp2RawInitialized=true;
    }

    // VDP1 sprite color-bank decoding shares the same live VDP2 CRAM as the
    // front-end layers. Keep Neptune's CPU-side CRAM snapshot coherent with
    // the raw SGX upload so native D5 cursors/particles resolve their palette.
    static_assert(sizeof(g_textBanks.front().cram) <= cramBytes,
                  "front-end CRAM snapshot exceeds uploaded CRAM");
    static_assert(sizeof(g_textBanks.front().vram) <= vramBytes,
                  "front-end text snapshot exceeds uploaded VRAM");
#if LAGI_TEXT_BANK_TRIAL
    g_textBanks.restore();
#endif
    std::memcpy(g_textBanks.front().cram, cram, sizeof(g_textBanks.front().cram));

    // The front-end NBG1/NBG3 font map uses the same Azel-authored VRAM/CRAM
    // representation as the in-game text path. Publish that snapshot to the
    // decoded RGBA text layer so SGX can bilinear-filter the final glyph image
    // instead of filtering packed Saturn memory.
    std::memcpy(g_textBanks.front().vram, vram, sizeof(g_textBanks.front().vram));
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    g_textPublishDebt.all();
#endif
    g_vdp2TextValid = true;

    g_movieVdp2Info[0] = static_cast<float>(layout);
    g_movieVdp2Info[1] = static_cast<float>(scrollX);
    g_movieVdp2Info[2] = static_cast<float>(scrollY);
    g_movieVdp2Info[3] = static_cast<float>(flags);
    g_movieVdp2Tvmd = tvmd;

    // The title task begins publishing VDP2 state while TVMD is still in the
    // low-resolution setup mode. Do not freeze the decoded artwork at that
    // transient point: wait until Azel switches to the real HRESO=3,
    // double-density title mode, then decode the static 704x448 NBG0 once.
    const bool titleHighResReady =
        layout == 0u && (tvmd & 0x00C7u) == 0x00C3u;
    if (titleHighResReady &&
        !updateTitleDecodedTexture(vram, cram)) {
        logging::writef(
            "[VDP2Title] FAIL decoded title cache\n");
        return false;
    }

    g_movieFrameVisible = true;
    if (!g_movieUploadLogged) {
        logging::writef(
            "[VDP2FrontEnd] raw VRAM/CRAM upload %u bytes backend=SGX-VDP2 layout=%u\n",
            rawBytes, layout);
        g_movieUploadLogged = true;
    }

    if (!renderSlot.publish()) {
        logging::writef("[VDP2Title] FAIL publish render slot\n");
        return false;
    }
    return true;
}

void set_azel_color_offset_state(
    unsigned int enableMask,
    unsigned int selectMask,
    int aRed, int aGreen, int aBlue,
    int bRed, int bGreen, int bBlue)
{
    // Saturn VDP2 COAR/COAG/COAB/COBR/COBG/COBB are signed 9-bit
    // registers. Azel's host structs are wider and fade interpolation can
    // temporarily produce values outside [-256,255]. Real hardware masks the
    // write to 9 bits before interpreting the sign. Preserve that wrap here;
    // clamping (our previous behavior) destroys authentic white/black flashes.
    const auto signed9 = [](int value) -> int {
        value &= 0x1FF;
        return (value & 0x100) ? value - 0x200 : value;
    };

    g_azelColorOffsetEnable.store(enableMask, std::memory_order_relaxed);
    g_azelColorOffsetSelect.store(selectMask, std::memory_order_relaxed);
    g_azelColorOffsetARed.store(signed9(aRed), std::memory_order_relaxed);
    g_azelColorOffsetAGreen.store(signed9(aGreen), std::memory_order_relaxed);
    g_azelColorOffsetABlue.store(signed9(aBlue), std::memory_order_relaxed);
    g_azelColorOffsetBRed.store(signed9(bRed), std::memory_order_relaxed);
    g_azelColorOffsetBGreen.store(signed9(bGreen), std::memory_order_relaxed);
    g_azelColorOffsetBBlue.store(signed9(bBlue), std::memory_order_relaxed);
}

void movie_clear_frame()
{
    MovieFrameGuard guard;
    if (!guard)
        return;
    freeMovieResources();
}

static void* probeFragmentUsseAlloc(
    unsigned int size, SceUID* uid, unsigned int* offset)
{
    const unsigned int bytes = probeAlign4096(size);
    *uid = sceKernelAllocMemBlock(
        "LagiGxmProbeUSSE", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,
        bytes, nullptr);
    if (*uid < 0)
        return nullptr;

    void* mem = nullptr;
    if (sceKernelGetMemBlockBase(*uid, &mem) < 0 || !mem) {
        sceKernelFreeMemBlock(*uid);
        *uid = -1;
        return nullptr;
    }

    if (sceGxmMapFragmentUsseMemory(mem, bytes, offset) < 0) {
        sceKernelFreeMemBlock(*uid);
        *uid = -1;
        return nullptr;
    }

    return mem;
}

static void* probeVertexUsseAlloc(
    unsigned int size, SceUID* uid, unsigned int* offset)
{
    const unsigned int bytes = probeAlign4096(size);
    *uid = sceKernelAllocMemBlock(
        "LagiGxmProbeVUSSE", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,
        bytes, nullptr);
    if (*uid < 0)
        return nullptr;

    void* mem = nullptr;
    if (sceKernelGetMemBlockBase(*uid, &mem) < 0 || !mem) {
        sceKernelFreeMemBlock(*uid);
        *uid = -1;
        return nullptr;
    }

    if (sceGxmMapVertexUsseMemory(mem, bytes, offset) < 0) {
        sceKernelFreeMemBlock(*uid);
        *uid = -1;
        return nullptr;
    }

    return mem;
}

static void* probePatcherHostAlloc(void*, unsigned int size)
{
    return std::malloc(size);
}

static void probePatcherHostFree(void*, void* mem)
{
    std::free(mem);
}

static void freeVdp1Textures(bool releaseArena)
{
    for (auto& texture : g_vdp1GpuTextures) {
        if (texture.uid >= 0) {
            if (texture.data)
                sceGxmUnmapMemory(texture.data);
            sceKernelFreeMemBlock(texture.uid);
        }
        texture.uid = -1;
        texture.data = nullptr;
    }
    g_vdp1GpuTextures.clear();
    g_nativeGpuTextureGenerations.clear();
    for (auto& slab : g_fieldTextureSlabs) {
        if (slab.startupArena && !releaseArena)
            slab.used = 0u;
        else
            freeMovieMappedBlock(slab.uid, slab.data);
    }
    g_fieldTextureSlabs.erase(std::remove_if(g_fieldTextureSlabs.begin(),
        g_fieldTextureSlabs.end(), [releaseArena](const auto& slab) {
            return releaseArena || !slab.startupArena;
        }), g_fieldTextureSlabs.end());
    g_vdp1TextureBatches.clear();
    g_vdp1TexturedReady = false;
}

static bool ensureVdp1UiBuffers()
{
    if (g_vdp1UiVertices && g_vdp1UiGouraudVertices && g_vdp1UiIndices &&
        g_vdp1UiLineVertices && g_vdp1UiLineIndices)
        return true;

    g_vdp1UiVertices = static_cast<azel::DebugTextureVertex*>(
        probeGpuAlloc(
            lagi::kNativeVdp1SpriteSlots * 4u * sizeof(azel::DebugTextureVertex),
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_vdp1UiVertexUid));
    g_vdp1UiGouraudVertices = static_cast<SubdivGouraudVertex*>(
        probeGpuAlloc(lagi::kNativeVdp1SpriteSlots * 4u * sizeof(SubdivGouraudVertex),
            SCE_GXM_MEMORY_ATTRIB_READ, &g_vdp1UiGouraudVertexUid));
    g_vdp1UiIndices = static_cast<std::uint16_t*>(
        probeGpuAlloc(
            6u * sizeof(std::uint16_t),
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_vdp1UiIndexUid));
    g_vdp1UiLineVertices = static_cast<azel::DebugColorVertex*>(
        probeGpuAlloc(
            lagi::kNativeVdp1SpriteSlots * 4u * sizeof(azel::DebugColorVertex),
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_vdp1UiLineVertexUid));
    g_vdp1UiLineIndices = static_cast<std::uint16_t*>(
        probeGpuAlloc(
            8u * sizeof(std::uint16_t),
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_vdp1UiLineIndexUid));
    if (!g_vdp1UiVertices || !g_vdp1UiGouraudVertices || !g_vdp1UiIndices ||
        !g_vdp1UiLineVertices || !g_vdp1UiLineIndices)
        return false;

    static const std::uint16_t kIndices[6] = {0, 1, 2, 0, 2, 3};
    static const std::uint16_t kLineIndices[8] = {
        0,1, 1,2, 2,3, 3,0
    };
    std::memcpy(g_vdp1UiIndices, kIndices, sizeof(kIndices));
    std::memcpy(
        g_vdp1UiLineIndices, kLineIndices, sizeof(kLineIndices));
    return true;
}

static std::uint32_t readVdp2Be32(
    const std::uint8_t* bytes,
    std::size_t offset)
{
    return
        (static_cast<std::uint32_t>(bytes[offset]) << 24) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 8) |
        static_cast<std::uint32_t>(bytes[offset + 3]);
}

static bool ensureVdp2UiGpuBuffers()
{
    if (g_vdp2Nbg1AtlasPixels &&
        g_vdp2Nbg1Vertices &&
        g_vdp2Nbg1Indices &&
        g_vdp2TextLayerPixels &&
        g_vdp2TextLayerVertices &&
        g_vdp2TextLayerIndices &&
        g_vdp2BarVertices &&
        g_vdp2BarIndices)
        return true;

    const unsigned int atlasBytes =
        kVdp2Nbg1AtlasWidth *
        kVdp2Nbg1AtlasHeight *
        sizeof(std::uint32_t);
    g_vdp2Nbg1AtlasPixels =
        static_cast<std::uint32_t*>(
            probeGpuAlloc(
                atlasBytes,
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2Nbg1AtlasUid));
    g_vdp2Nbg1Vertices =
        static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(
                kVdp2Nbg1MaxCells * 4u *
                    sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2Nbg1VertexUid));
    g_vdp2Nbg1Indices =
        static_cast<std::uint16_t*>(
            probeGpuAlloc(
                kVdp2Nbg1MaxCells * 6u *
                    sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2Nbg1IndexUid));
    const unsigned int textLayerBytes =
        kVdp2TextLayerWidth * kVdp2TextLayerHeight *
        sizeof(std::uint32_t);
    g_vdp2TextLayerPixels =
        static_cast<std::uint32_t*>(
            probeGpuAlloc(
                textLayerBytes,
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2TextLayerUid));
    g_vdp2TextLayerVertices =
        static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(
                4u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2TextLayerVertexUid));
    g_vdp2TextLayerIndices =
        static_cast<std::uint16_t*>(
            probeGpuAlloc(
                6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2TextLayerIndexUid));

    g_vdp2BarVertices =
        static_cast<azel::DebugColorVertex*>(
            probeGpuAlloc(
                8u * sizeof(azel::DebugColorVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2BarVertexUid));
    g_vdp2BarIndices =
        static_cast<std::uint16_t*>(
            probeGpuAlloc(
                12u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp2BarIndexUid));

    if (!g_vdp2Nbg1AtlasPixels ||
        !g_vdp2Nbg1Vertices ||
        !g_vdp2Nbg1Indices ||
        !g_vdp2TextLayerPixels ||
        !g_vdp2TextLayerVertices ||
        !g_vdp2TextLayerIndices ||
        !g_vdp2BarVertices ||
        !g_vdp2BarIndices)
        return false;

    std::memset(
        g_vdp2Nbg1AtlasPixels, 0, atlasBytes);

    if (sceGxmTextureInitLinear(
            &g_vdp2Nbg1AtlasTexture,
            g_vdp2Nbg1AtlasPixels,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
            kVdp2Nbg1AtlasWidth,
            kVdp2Nbg1AtlasHeight,
            0) < 0)
        return false;

    // Decoded 2D presentation assets are ordinary RGBA textures at this
    // point. Linear remains the disabled-filter fallback; stochastic draws
    // switch these samplers to POINT before issuing their SGX pass.
    sceGxmTextureSetMinFilter(
        &g_vdp2Nbg1AtlasTexture,
        SCE_GXM_TEXTURE_FILTER_LINEAR);
    sceGxmTextureSetMagFilter(
        &g_vdp2Nbg1AtlasTexture,
        SCE_GXM_TEXTURE_FILTER_LINEAR);

    std::memset(g_vdp2TextLayerPixels, 0, textLayerBytes);
    if (sceGxmTextureInitLinear(
            &g_vdp2TextLayerTexture,
            g_vdp2TextLayerPixels,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
            kVdp2TextLayerWidth,
            kVdp2TextLayerHeight,
            0) < 0)
        return false;
    sceGxmTextureSetMinFilter(
        &g_vdp2TextLayerTexture,
        SCE_GXM_TEXTURE_FILTER_LINEAR);
    sceGxmTextureSetMagFilter(
        &g_vdp2TextLayerTexture,
        SCE_GXM_TEXTURE_FILTER_LINEAR);

    const std::uint16_t textIndices[6] = {0,1,2,0,2,3};
    std::memcpy(
        g_vdp2TextLayerIndices,
        textIndices,
        sizeof(textIndices));

    return true;
}

static std::uint32_t decodeVdp2Chsz1Pixel(
    std::uint16_t patternName,
    int px,
    int py,
    unsigned int caos,
    unsigned int supplementalCharacterName,
    unsigned* outDot,
    bool* outCramMsb,
    bool noFlip)
{
    if(outDot)*outDot=0u;
    if(outCramMsb)*outCramMsb=false;
    const unsigned int flip = lagi::nbg1UiFlip(patternName,noFlip);
    int x = px;
    int y = py;

    // Shared Azel renderer_vdp2.cpp 16x16 CHSZ=1 path.
    // Town and the native status menu both use this exact Saturn character
    // addressing; only their layer/map configuration and CAOS differ.
    if (flip) {
        y &= 15;
        if (flip & 2u) {
            if (!(y & 8))
                y = 7 - y + 16;
            else
                y = 15 - y;
        } else if (y & 8) {
            y += 8;
        }

        if (flip & 1u) {
            if (!(x & 8))
                y += 8;
            x &= 7;
            x = 7 - x;
        } else if (x & 8) {
            y += 8;
            x &= 7;
        } else {
            x &= 7;
        }
    } else {
        y &= 15;
        if (y & 8)
            y += 8;
        if (x & 8)
            y += 8;
        x &= 7;
    }

    // renderer_vdp2.cpp::sampleTileAtCoordinate(), PNB=1/CNSM=0/CHSZ=1.
    // The two low SCN bits select the 8x8 member inside the 16x16 pattern;
    // SCN bits 2-4 extend the character address. Omitting these bits makes
    // the native status menu read unrelated low-VRAM town characters.
    const unsigned int characterNumber = lagi::nbg1UiCharacterNumber(
        patternName,supplementalCharacterName,noFlip);
    const std::size_t characterOffset =
        static_cast<std::size_t>(
            characterNumber) * 0x20u;
    const std::size_t dotOffset =
        characterOffset +
        static_cast<std::size_t>(
            (y * 8 + x) / 2);
    if (dotOffset >= kVdp2TextSnapshotBytes)
        return 0u;

    const std::uint8_t packed =
        g_textBanks.front().vram[dotOffset];
    const unsigned int colorIndex =
        (x & 1)
            ? static_cast<unsigned int>(packed & 0x0Fu)
            : static_cast<unsigned int>(packed >> 4);
    if (!colorIndex)
        return 0u;
    if(outDot)*outDot=colorIndex;

    const unsigned int paletteEntry = lagi::nbg1UiPaletteEntry(
        patternName,supplementalCharacterName,caos,colorIndex);
    const std::size_t cramOffset =
        static_cast<std::size_t>(paletteEntry) * 2u;
    if (cramOffset + 1u >= kVdp2CramSnapshotBytes)
        return 0u;

    const auto cramColor=readVdp2Be16(g_textBanks.front().cram, cramOffset);
    if(outCramMsb)*outCramMsb=(cramColor&0x8000u)!=0u;
    return vdp2Rgb555ToAbgr(cramColor);
}

static bool nbg1SpecialCompositeActive();
static bool setNbg1DotPass(unsigned pass,unsigned width,unsigned height);
static std::uint32_t decodeVdp2Nbg1Pixel(
    std::uint16_t patternName,
    int px,
    int py)
{
    const auto& layout=g_spriteColor.nbg1Ui;
    unsigned dot=0;bool cramMsb=false;
    const auto color=decodeVdp2Chsz1Pixel(
        patternName,px,py,layout.caos,layout.supplemental,&dot,&cramMsb,layout.noFlip);
    if(!color || !nbg1SpecialCompositeActive())return color;
    // This 1-word character mode takes SCC from PNCN1's auxiliary bit 8.
    // Alpha 128 is a material selector, never physical transparency.
    const bool selected=lagi::scrollSpecialColorCalculationSelected(
        g_spriteColor,1u,true,lagi::nbg1AuxiliarySpecialColor(g_spriteColor),
        dot,cramMsb);
    return lagi::nbg1DotMaterial(color,selected);
}

static void drawAzelVdp2Nbg1Gpu()
{
    if (!g_vdp2TextValid ||
        !g_textureVertexProgram ||
        !g_textureFragmentProgram ||
        !g_textureWvpParam ||
        !ensureVdp2UiGpuBuffers())
        return;

    const auto& layout=g_spriteColor.nbg1Ui;
    if(!layout.valid)return;
    constexpr int kTileSize = lagi::nbg1UiTileSize;
    const unsigned kVisibleColumns=lagi::nbg1UiTileCount(352u,layout.scrollX);
    const unsigned kVisibleRows=lagi::nbg1UiTileCount(224u,layout.scrollY);

    std::uint16_t uniqueTiles[kVdp2Nbg1MaxTiles]{};
    unsigned int uniqueCount = 0u;
    unsigned int cellCount = 0u;
    unsigned int specialDotTexels = 0u;

    const float renderAspect =
        static_cast<float>(viewerRenderWidth()) /
        static_cast<float>(viewerRenderHeight());
    const float xCorrection =
        (4.0f / 3.0f) / renderAspect;

    // Each allocated tile is overwritten in full before issuing its draw.
    // Do not clear untouched slots of the larger atlas every frame.
    const auto findTileSlot =
        [&](std::uint16_t patternName) -> int {
            for (unsigned int i = 0; i < uniqueCount; ++i) {
                if (uniqueTiles[i] == patternName)
                    return static_cast<int>(i);
            }
            if (uniqueCount >= kVdp2Nbg1MaxTiles)
                return -1;

            const unsigned int slot = uniqueCount++;
            uniqueTiles[slot] = patternName;
            const unsigned int atlasX =
                (slot % lagi::nbg1UiAtlasColumns) * kTileSize;
            const unsigned int atlasY =
                (slot / lagi::nbg1UiAtlasColumns) * kTileSize;
            for (int py = 0; py < kTileSize; ++py) {
                for (int px = 0; px < kTileSize; ++px) {
                    const auto decoded=decodeVdp2Nbg1Pixel(patternName,px,py);
                    g_vdp2Nbg1AtlasPixels[
                        (atlasY + py) *
                            kVdp2Nbg1AtlasWidth +
                        atlasX + px] = decoded;
                    if((decoded>>24)==128u)++specialDotTexels;
                }
            }
            return static_cast<int>(slot);
        };

    for (unsigned ty = 0; ty < kVisibleRows; ++ty) {
        const auto yTile=lagi::nbg1UiClipTile(224u,layout.scrollY,ty);
        for (unsigned tx = 0; tx < kVisibleColumns; ++tx) {
            const auto xTile=lagi::nbg1UiClipTile(352u,layout.scrollX,tx);
            const std::size_t mapAddress=lagi::nbg1UiPatternAddress(
                layout.planeBases,xTile.tile,yTile.tile);
            const std::uint16_t patternName =
                readVdp2Be16(
                    g_textBanks.front().vram, mapAddress);
            if (!patternName)
                continue;
            if (cellCount >= kVdp2Nbg1MaxCells)
                break;

            const int slot = findTileSlot(patternName);
            if (slot < 0)
                continue;

            const float sx0=static_cast<float>(xTile.screenStart);
            const float sy0=static_cast<float>(yTile.screenStart);
            const float sx1=static_cast<float>(xTile.screenEnd);
            const float sy1=static_cast<float>(yTile.screenEnd);

            const float x0 =
                ((sx0 - 176.0f) / 176.0f) *
                xCorrection;
            const float x1 =
                ((sx1 - 176.0f) / 176.0f) *
                xCorrection;
            const float y0 =
                1.0f - sy0 / 112.0f;
            const float y1 =
                1.0f - sy1 / 112.0f;

            const unsigned int atlasX =
                (static_cast<unsigned int>(slot) % lagi::nbg1UiAtlasColumns) *
                kTileSize;
            const unsigned int atlasY =
                (static_cast<unsigned int>(slot) / lagi::nbg1UiAtlasColumns) *
                kTileSize;
            // Interpolate the existing inset UV endpoints when clipping a
            // partial tile. Tile-aligned and zero-scroll coverage is unchanged.
            constexpr float uvStep=(kTileSize-1.f)/kTileSize;
            const float u0=(atlasX+0.5f+xTile.localStart*uvStep)/kVdp2Nbg1AtlasWidth;
            const float v0=(atlasY+0.5f+yTile.localStart*uvStep)/kVdp2Nbg1AtlasHeight;
            const float u1=(atlasX+0.5f+xTile.localEnd*uvStep)/kVdp2Nbg1AtlasWidth;
            const float v1=(atlasY+0.5f+yTile.localEnd*uvStep)/kVdp2Nbg1AtlasHeight;

            const unsigned int base =
                cellCount * 4u;
            g_vdp2Nbg1Vertices[base + 0u] =
                {x0, y0, 0.0f, u0, v0};
            g_vdp2Nbg1Vertices[base + 1u] =
                {x1, y0, 0.0f, u1, v0};
            g_vdp2Nbg1Vertices[base + 2u] =
                {x1, y1, 0.0f, u1, v1};
            g_vdp2Nbg1Vertices[base + 3u] =
                {x0, y1, 0.0f, u0, v1};

            const unsigned int ibase =
                cellCount * 6u;
            g_vdp2Nbg1Indices[ibase + 0u] =
                static_cast<std::uint16_t>(base + 0u);
            g_vdp2Nbg1Indices[ibase + 1u] =
                static_cast<std::uint16_t>(base + 1u);
            g_vdp2Nbg1Indices[ibase + 2u] =
                static_cast<std::uint16_t>(base + 2u);
            g_vdp2Nbg1Indices[ibase + 3u] =
                static_cast<std::uint16_t>(base + 0u);
            g_vdp2Nbg1Indices[ibase + 4u] =
                static_cast<std::uint16_t>(base + 2u);
            g_vdp2Nbg1Indices[ibase + 5u] =
                static_cast<std::uint16_t>(base + 3u);
            ++cellCount;
        }
    }

    if (!cellCount)
        return;
    static unsigned previousMap=~0u,previousX=~0u,previousY=~0u;
    if(previousMap!=layout.mapBase||previousX!=layout.scrollX||previousY!=layout.scrollY){
        previousMap=layout.mapBase;previousX=layout.scrollX;previousY=layout.scrollY;
        logging::writef("[NativeNBG1UI] map=%05X CAOS=%u CNSM=%u supplemental=%02X cells=%u tiles=%u scroll=%u,%u\n",
            unsigned(layout.mapBase),layout.caos,unsigned(layout.noFlip),layout.supplemental,cellCount,uniqueCount,layout.scrollX,layout.scrollY);
    }

    sceGxmSetCullMode(
        g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetFrontPolygonMode(
        g_probeContext,
        SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(
        g_probeContext,
        SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetFrontDepthFunc(
        g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(
        g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetVertexProgram(
        g_probeContext, g_textureVertexProgram);
    sceGxmSetFragmentProgram(
        g_probeContext, g_textureFragmentProgram);
    if (kStochastic)
        setStochastic(kVdp2Nbg1AtlasWidth, kVdp2Nbg1AtlasHeight);
    // The alpha byte is a binary per-dot calculation selector. LINEAR
    // filtering would interpolate 0x80 and 0xFF across tile boundaries
    // and make one Saturn dot change the blend mode of its neighbours.
    // Require POINT for this native metadata pass even without dithering.
    const auto nbg1Filter=(kStochastic ||
        (nbg1SpecialCompositeActive() && specialDotTexels))
        ? SCE_GXM_TEXTURE_FILTER_POINT : SCE_GXM_TEXTURE_FILTER_LINEAR;
    sceGxmTextureSetMinFilter(&g_vdp2Nbg1AtlasTexture,nbg1Filter);
    sceGxmTextureSetMagFilter(&g_vdp2Nbg1AtlasTexture,nbg1Filter);
    if(!setVdp2UiPriority(kVdp2Nbg1AtlasWidth,kVdp2Nbg1AtlasHeight,
        (g_spriteColor.bgon&2)?(g_spriteColor.prina>>8)&7:0))return;

    void* uniforms = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniforms) < 0 ||
        !uniforms)
        return;

    static const float identity[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    sceGxmSetUniformDataF(
        uniforms, g_textureWvpParam,
        0, 16, identity);
    sceGxmSetVertexStream(
        g_probeContext, 0,
        g_vdp2Nbg1Vertices);
    sceGxmSetFragmentTexture(
        g_probeContext, 0,
        &g_vdp2Nbg1AtlasTexture);
    if(nbg1SpecialCompositeActive() && specialDotTexels) {
        static unsigned reportBudget=8u;
        if(reportBudget) {
            --reportBudget;
            logging::writef("[VDP2NBG1Special] selectedDots=%u uniqueTiles=%u cells=%u SFCCMD=%04X PNCN1=%04X SFCODE=%04X ratio=%u additive=%u\n",
                specialDotTexels,uniqueCount,cellCount,g_spriteColor.specialColor,
                g_spriteColor.pncn1,g_spriteColor.sfcode,
                unsigned(g_spriteColor.nbg1Ratio),unsigned((g_spriteColor.ccctl&0x100u)!=0u));
        }
        // Normal pixels and special-color pixels form disjoint masks.
        // Both passes apply VDP1's completed-pixel priority test.
        if(!setNbg1DotPass(0,kVdp2Nbg1AtlasWidth,kVdp2Nbg1AtlasHeight))return;
        sceGxmDraw(g_probeContext,SCE_GXM_PRIMITIVE_TRIANGLES,
            SCE_GXM_INDEX_FORMAT_U16,g_vdp2Nbg1Indices,cellCount*6u);
        if(!setNbg1DotPass(1,kVdp2Nbg1AtlasWidth,kVdp2Nbg1AtlasHeight))return;
    }
    sceGxmDraw(
        g_probeContext,
        SCE_GXM_PRIMITIVE_TRIANGLES,
        SCE_GXM_INDEX_FORMAT_U16,
        g_vdp2Nbg1Indices,
        cellCount * 6u);
}

static void drawAzelVdp2CinematicBarsGpu()
{
    if (!g_vdp2TextValid ||
        !g_probeVertexProgram ||
        !g_probeFragmentProgram ||
        !g_probeWvpParam ||
        !ensureVdp2UiGpuBuffers())
        return;

    // Azel's cinematic-bar transfer is configured for 0x100 bytes:
    // 64 line-scroll entries. renderer_vdp2.cpp applies those entries to
    // raw output Y and then vertically flips the rendered NBG1 surface.
    // Therefore a run of 0x01010000 entries from table index 0 becomes the
    // *bottom* dialogue bar on screen. The Saturn reference shows exactly
    // this single lower bar for the Ruins interaction.
    constexpr unsigned int kTransferredLines = 0x100u / 4u;
    unsigned int barLines = 0u;
    while (barLines < kTransferredLines &&
           readVdp2Be32(
               g_vdp2LineScroll,
               barLines * 4u) == 0x01010000u)
        ++barLines;

    if (!barLines)
        return;

    // Unlike the 4:3-corrected Saturn sprites/text, the cinematic matte is
    // a presentation mask and spans the complete Vita render target.
    const float left = -1.0f;
    const float right = 1.0f;

    // Line scroll is defined in Saturn output scanlines. Preserve that
    // vertical fraction exactly; aspect correction belongs on X only.
    // PDS's cinematic line-scroll table is authored at half the displayed
    // vertical scanline cadence used by the 352-wide presentation. The live
    // table reaches 16 entries here while the Saturn reference matte covers
    // 32 of the 224 displayed lines (and the subtitle starts at y=200).
    // Expand each table entry to its two displayed scanlines.
    const unsigned int displayedBarLines =
        std::min(224u, barLines * 2u);
    const float barTop =
        -1.0f +
        static_cast<float>(displayedBarLines) / 112.0f;

    static unsigned int lastReportedBarLines = 0xFFFFFFFFu;
    if (barLines != lastReportedBarLines) {
        logging::writef(
            "[CineBar] tableLines=%u displayLines=%u top=%.4f\n",
            barLines, displayedBarLines, barTop);
        lastReportedBarLines = barLines;
    }

    g_vdp2BarVertices[0] =
        {left,  barTop, 0.0f, 0u,0u,0u,255u};
    g_vdp2BarVertices[1] =
        {right, barTop, 0.0f, 0u,0u,0u,255u};
    g_vdp2BarVertices[2] =
        {right, -1.0f,  0.0f, 0u,0u,0u,255u};
    g_vdp2BarVertices[3] =
        {left,  -1.0f,  0.0f, 0u,0u,0u,255u};

    static const std::uint16_t kBarIndices[6] = {
        0,1,2, 0,2,3
    };
    std::memcpy(
        g_vdp2BarIndices,
        kBarIndices,
        sizeof(kBarIndices));

    sceGxmSetCullMode(
        g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetFrontPolygonMode(
        g_probeContext,
        SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(
        g_probeContext,
        SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetFrontDepthFunc(
        g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(
        g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetVertexProgram(
        g_probeContext, g_probeVertexProgram);
    sceGxmSetFragmentProgram(
        g_probeContext, g_probeFragmentProgram);

    void* uniforms = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniforms) < 0 ||
        !uniforms)
        return;
    static const float identity[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    sceGxmSetUniformDataF(
        uniforms, g_probeWvpParam,
        0, 16, identity);
    sceGxmSetVertexStream(
        g_probeContext, 0,
        g_vdp2BarVertices);
    sceGxmDraw(
        g_probeContext,
        SCE_GXM_PRIMITIVE_TRIANGLES,
        SCE_GXM_INDEX_FORMAT_U16,
        g_vdp2BarIndices,
        6u);
}


static bool decodeLiveVdp1Texture(const azel::SaturnPolygonRecord& record,
    azel::DecodedMode1Texture& out, const unsigned char* textureMemory = nullptr);

static GpuMode1Texture* findOrUploadVdp1UiTexture(
    const azel_bridge::Vdp1UiCommand& command,
    const lagi::BattleHudExtension* extension=nullptr)
{
    const unsigned paletteMode=(static_cast<unsigned>(command.cmdPmod)>>3)&7u;
    lagi::UiLutPalette palette{};
    const bool hasPalette=paletteMode==1u;
    if (hasPalette) {
        const unsigned address=static_cast<unsigned>(command.cmdColr)<<3;
        if (address+32u>0x80000u || !lagi::capture_ui_lut_palette(
                getVdp1Pointer(0x25C00000u+address),g_textBanks.front().cram,
                sizeof(g_textBanks.front().cram),palette)) return nullptr;
    }
    Vdp1UiTextureCacheEntry* refreshEntry=nullptr;
    const auto cacheKey=lagi::ui_texture_key(command.cmdPmod,command.cmdColr,
        command.cmdSrca,command.cmdSize);
    auto& textureIndex=extension?g_battleHudExtensionTextureIndex:g_vdp1UiTextureIndex;
    std::size_t cacheIndex=0;
    if (textureIndex.find(cacheKey,cacheIndex)) {
        auto& entry=g_vdp1UiTextureCache[cacheIndex];
        if (!entry.contentsDirty && (!hasPalette || (entry.hasPalette && entry.palette==palette))) {
            ++g_profileSprites.cacheHits;
            return &entry.gpu;
        }
        refreshEntry=&entry;
    }
    if (!refreshEntry) ++g_profileSprites.cacheMisses;

    const unsigned int commandType =
        static_cast<unsigned int>(command.cmdCtrl & 0x000Fu);
    const unsigned int colorMode =
        (static_cast<unsigned int>(command.cmdPmod) >> 3) & 7u;

    // Screen-space UI commands are backed by live VDP1 VRAM rather than a
    // town CGB bundle. Decode native color-bank, LUT and RGB555 sprites directly
    // from Saturn memory for normal, scaled and distorted sprite commands.
    // Geometry type does not change the texture encoding.
    if ((commandType == 0u || commandType == 1u || commandType == 2u) &&
        colorMode <= 5u) {
        const unsigned int size=extension?extension->size:command.cmdSize;
        const unsigned int width = ((size >> 8) & 0x3Fu) * 8u;
        const unsigned int height = size & 0xFFu;
        if (!width || !height)
            return nullptr;

        const unsigned int texBytes = colorMode <= 1u ? (width * height) / 2u
            : width * height * (colorMode == 5u ? 2u : 1u);
        const unsigned int texAddress =
            static_cast<unsigned int>(command.cmdSrca) << 3;
        if (extension ? (colorMode!=1u || texBytes!=extension->bytes)
                      : (texAddress + texBytes > 0x80000u))
            return nullptr;

        const unsigned char* const src = extension ? extension->pixels :
            getVdp1Pointer(0x25C00000u + texAddress);
        if (!src)
            return nullptr;

        azel::DecodedMode1Texture decoded{};
        decoded.cmdPmod = command.cmdPmod;
        decoded.cmdColr = command.cmdColr;
        decoded.cmdSrca = command.cmdSrca;
        decoded.cmdSize = static_cast<std::uint16_t>(size);
        decoded.width = width;
        decoded.height = height;
        decoded.rgba.assign(width * height, 0u);

        if (colorMode >= 2u) {
            // World particles and pickup sprites use live VRAM too. Never
            // fall back to TWN_RUIN's bundle/palette for a field command.
            azel::SaturnPolygonRecord record{};
            record.cmdCtrl = command.cmdCtrl;
            record.cmdPmod = command.cmdPmod;
            record.cmdColr = command.cmdColr;
            record.cmdSrca = command.cmdSrca;
            record.cmdSize = command.cmdSize;
            if (!decodeLiveVdp1Texture(record, decoded))
                return nullptr;
        } else {

        const bool spd = (command.cmdPmod & 0x40u) != 0u;
        const bool endDisabled = (command.cmdPmod & 0x80u) != 0u;
        const bool endMode = (command.cmdPmod & 0x20u) == 0u;
        unsigned int pixel = 0u;
        for (unsigned int y = 0; y < height; ++y) {
            unsigned int endCount = 0u;
            for (unsigned int x = 0; x < width; ++x, ++pixel) {
                const unsigned char packed =
                    src[(x + y * width) / 2u];
                const unsigned int dot =
                    (x & 1u) ? (packed & 0x0Fu) : (packed >> 4);

                if (endMode && endCount >= 2u)
                    continue;
                if (dot == 0u && !spd)
                    continue;
                if (dot == 0x0Fu && !endDisabled) {
                    ++endCount;
                    continue;
                }

                std::uint16_t color = 0u;
                unsigned spriteCode=0x8000u;
                if (colorMode == 0u) {
                    const unsigned int paletteIndex =
                        (static_cast<unsigned int>(command.cmdColr) & 0xFFF0u) |
                        dot;
                    spriteCode=paletteIndex;
                    const unsigned int cramByte = (paletteIndex & 0x7FFu) * 2u;
                    if (cramByte + 1u >= sizeof(g_textBanks.front().cram))
                        continue;
                    color = readVdp2Be16(g_textBanks.front().cram, cramByte);
                } else {
                    // VDP1 color-LUT mode: CMDCOLR is the LUT address in
                    // 8-byte units, and each 4bpp source dot selects one BE16
                    // LUT entry. Direct RGB555 entries carry bit 15; indirect
                    // entries address CRAM.
                    const unsigned int lutAddress =
                        (static_cast<unsigned int>(command.cmdColr) << 3) +
                        dot * 2u;
                    if (lutAddress + 1u >= 0x80000u)
                        continue;
                    const unsigned char* const lut =
                        getVdp1Pointer(0x25C00000u + lutAddress);
                    if (!lut)
                        continue;
                    const std::uint16_t lutValue =
                        static_cast<std::uint16_t>(
                            (static_cast<unsigned int>(lut[0]) << 8) |
                            static_cast<unsigned int>(lut[1]));
                    if (lutValue & 0x8000u) {
                        color = lutValue;
                    } else {
                        spriteCode=lutValue;
                        const unsigned int cramByte =
                            (static_cast<unsigned int>(lutValue) & 0x07FFu) * 2u;
                        if (cramByte + 1u >= sizeof(g_textBanks.front().cram))
                            continue;
                        color = readVdp2Be16(g_textBanks.front().cram, cramByte);
                    }
                }
                if (color) {
                    const auto rgba=vdp2Rgb555ToAbgr(color);
                    decoded.rgba[pixel] = (spriteCode&0x8000u)?rgba:nativeSpriteMetadata(rgba,spriteCode);
                }
            }
        }

        }
        if (lagi::vdp1_half_transparent(command.cmdPmod))
            for (auto& pixel : decoded.rgba)
                pixel=lagi::vdp1_blend_texel(command.cmdPmod,pixel);
        const unsigned int stridePixels =
            (decoded.width + 7u) & ~7u;
        const unsigned int bytes =
            stridePixels * decoded.height * sizeof(std::uint32_t);

        // Same descriptor, changed live colors: reuse storage rather than
        // allocating a texture for every native palette-fade step. The prior
        // frame is finished before this scene; all commands share its snapshot.
        if (refreshEntry) {
            lagi::refresh_ui_texture_rows(
                static_cast<std::uint32_t*>(refreshEntry->gpu.data),
                decoded.rgba.data(),decoded.width,decoded.height);
            refreshEntry->palette=palette;
            refreshEntry->hasPalette=hasPalette;
            refreshEntry->contentsDirty=false;
            ++g_profileSprites.paletteRefreshes;
            return &refreshEntry->gpu;
        }
        Vdp1UiTextureCacheEntry entry{};
        entry.palette=palette;
        entry.hasPalette=hasPalette;
        entry.cmdPmod = command.cmdPmod;
        entry.cmdColr = command.cmdColr;
        entry.cmdSrca = command.cmdSrca;
        entry.cmdSize = command.cmdSize;
        entry.gpu.data = probeGpuAlloc(
            bytes, SCE_GXM_MEMORY_ATTRIB_READ, &entry.gpu.uid);
        if (!entry.gpu.data)
            return nullptr;
        entry.gpu.width = decoded.width;
        entry.gpu.height = decoded.height;
        std::memset(entry.gpu.data, 0, bytes);
        auto* dst = static_cast<std::uint32_t*>(entry.gpu.data);
        for (unsigned int y = 0; y < decoded.height; ++y) {
            std::memcpy(
                dst + y * stridePixels,
                decoded.rgba.data() + y * decoded.width,
                decoded.width * sizeof(std::uint32_t));
        }

        if (sceGxmTextureInitLinear(
                &entry.gpu.texture,
                entry.gpu.data,
                SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
                decoded.width,
                decoded.height,
                0) < 0) {
            sceGxmUnmapMemory(entry.gpu.data);
            sceKernelFreeMemBlock(entry.gpu.uid);
            return nullptr;
        }
        sceGxmTextureSetMinFilter(
            &entry.gpu.texture, SCE_GXM_TEXTURE_FILTER_LINEAR);
        sceGxmTextureSetMagFilter(
            &entry.gpu.texture, SCE_GXM_TEXTURE_FILTER_LINEAR);

        static bool reportedLiveUiSprite = false;
        if (!reportedLiveUiSprite) {
            unsigned int sourceNonZero = 0u;
            unsigned int visiblePixels = 0u;
            std::uint32_t sourceHash = 2166136261u;
            std::uint32_t rgbaHash = 2166136261u;
            for (unsigned int i = 0; i < texBytes; ++i) {
                if (src[i] != 0u)
                    ++sourceNonZero;
                sourceHash ^= src[i];
                sourceHash *= 16777619u;
            }
            for (const auto px : decoded.rgba) {
                if ((px >> 24) != 0u)
                    ++visiblePixels;
                rgbaHash ^= px;
                rgbaHash *= 16777619u;
            }
            const unsigned int base =
                static_cast<unsigned int>(command.cmdColr) & 0x07F0u;
            logging::writef(
                "[VDP1LiveUI] type=%u mode=%u SRCA=%04X SIZE=%04X COLR=%04X %ux%u "
                "srcNZ=%u/%u vis=%u/%u srcHash=%08X rgbaHash=%08X "
                "pal=%04X:%04X,%04X,%04X,%04X\n",
                commandType,
                colorMode,
                static_cast<unsigned int>(command.cmdSrca),
                static_cast<unsigned int>(command.cmdSize),
                static_cast<unsigned int>(command.cmdColr),
                width, height,
                sourceNonZero, texBytes,
                visiblePixels,
                static_cast<unsigned int>(decoded.rgba.size()),
                sourceHash, rgbaHash,
                static_cast<unsigned int>(
                    readVdp2Be16(g_textBanks.front().cram, ((base | 1u) * 2u) & 0x0FFFu)),
                static_cast<unsigned int>(
                    readVdp2Be16(g_textBanks.front().cram, ((base | 2u) * 2u) & 0x0FFFu)),
                static_cast<unsigned int>(
                    readVdp2Be16(g_textBanks.front().cram, ((base | 3u) * 2u) & 0x0FFFu)),
                static_cast<unsigned int>(
                    readVdp2Be16(g_textBanks.front().cram, ((base | 4u) * 2u) & 0x0FFFu)));
            reportedLiveUiSprite = true;
        }

        g_vdp1UiTextureCache.push_back(std::move(entry));
        textureIndex.insert(cacheKey,g_vdp1UiTextureCache.size()-1u);
        return &g_vdp1UiTextureCache.back().gpu;
    }

    azel::SaturnPolygonRecord record{};
    record.cmdCtrl = command.cmdCtrl;
    record.cmdPmod = command.cmdPmod;
    record.cmdColr = command.cmdColr;
    record.cmdSrca = command.cmdSrca;
    record.cmdSize = command.cmdSize;

    azel::DecodedMode1Texture decoded{};
    if (!azel::decode_town_texture_descriptor(record, decoded) ||
        !decoded.width || !decoded.height ||
        decoded.rgba.size() != decoded.width * decoded.height)
        return nullptr;

    if (lagi::vdp1_half_transparent(command.cmdPmod))
        for (auto& pixel : decoded.rgba)
            pixel=lagi::vdp1_blend_texel(command.cmdPmod,pixel);

    const unsigned int stridePixels = (decoded.width + 7u) & ~7u;
    const unsigned int bytes =
        stridePixels * decoded.height * sizeof(std::uint32_t);

    Vdp1UiTextureCacheEntry entry{};
    entry.cmdPmod = command.cmdPmod;
    entry.cmdColr = command.cmdColr;
    entry.cmdSrca = command.cmdSrca;
    entry.cmdSize = command.cmdSize;
    entry.gpu.data = probeGpuAlloc(
        bytes, SCE_GXM_MEMORY_ATTRIB_READ, &entry.gpu.uid);
    if (!entry.gpu.data)
        return nullptr;

    entry.gpu.width = decoded.width;
    entry.gpu.height = decoded.height;
    std::memset(entry.gpu.data, 0, bytes);
    auto* dst = static_cast<std::uint32_t*>(entry.gpu.data);
    for (unsigned int y = 0; y < decoded.height; ++y) {
        std::memcpy(
            dst + y * stridePixels,
            decoded.rgba.data() + y * decoded.width,
            decoded.width * sizeof(std::uint32_t));
    }

    if (sceGxmTextureInitLinear(
            &entry.gpu.texture,
            entry.gpu.data,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
            decoded.width,
            decoded.height,
            0) < 0) {
        sceGxmUnmapMemory(entry.gpu.data);
        sceKernelFreeMemBlock(entry.gpu.uid);
        return nullptr;
    }
    sceGxmTextureSetMinFilter(
        &entry.gpu.texture, SCE_GXM_TEXTURE_FILTER_LINEAR);
    sceGxmTextureSetMagFilter(
        &entry.gpu.texture, SCE_GXM_TEXTURE_FILTER_LINEAR);

    g_vdp1UiTextureCache.push_back(std::move(entry));
    textureIndex.insert(cacheKey,g_vdp1UiTextureCache.size()-1u);
    return &g_vdp1UiTextureCache.back().gpu;
}

enum class Vdp1UiPass {
    All,
    Background,
    WorldEffects,
    Foreground,
    FrontendProjected,
    FrontendOverlay
};

static bool vdp1UiPassAccepts(Vdp1UiPass pass, bool background, bool worldDepth)
{
    switch (pass) {
    case Vdp1UiPass::All: return true;
    case Vdp1UiPass::Background: return background;
    case Vdp1UiPass::WorldEffects: return !background && worldDepth;
    case Vdp1UiPass::Foreground: return !background && !worldDepth;
    case Vdp1UiPass::FrontendProjected:
    case Vdp1UiPass::FrontendOverlay: return true; // producer depth tag below
    }
    return false;
}

static bool isVdp1BackgroundCommand(
    const azel_bridge::Vdp1UiCommand& command)
{
    // Native scene background sprites are authored at farClip - 1 and carry
    // that normalized depth in s_vd1ExtendedCommand. Keep a small tolerance
    // for the fixed-point division without relying on FLD_A3 texture IDs.
    return command.hasDepth && command.depth >= 0.999f;
}

static float menuCanvasHalfWidth()
{
    const float aspect=float(viewerRenderWidth())/float(viewerRenderHeight());
    return std::min(1.0f,(4.0f/3.0f)/aspect);
}

static void drawMenuCanvasMask()
{
    if((g_vdp2MenuId==0u && !g_vdp2SaveLayout) || !g_probeVertexProgram ||
        !g_probeFragmentProgram || !g_probeWvpParam) return;
    const float edge=menuCanvasHalfWidth();
    if(edge>=1.0f) return;
    // Dedicated storage: never overwrite queued glyph, sprite or bar vertices.
    if(!g_menuCanvasMaskVertices)
        g_menuCanvasMaskVertices=static_cast<azel::DebugColorVertex*>(probeGpuAlloc(
            8u*sizeof(azel::DebugColorVertex),SCE_GXM_MEMORY_ATTRIB_READ,&g_menuCanvasMaskVertexUid));
    if(!g_menuCanvasMaskIndices)
        g_menuCanvasMaskIndices=static_cast<std::uint16_t*>(probeGpuAlloc(
            12u*sizeof(std::uint16_t),SCE_GXM_MEMORY_ATTRIB_READ,&g_menuCanvasMaskIndexUid));
    if(!g_menuCanvasMaskVertices || !g_menuCanvasMaskIndices) return;
    const float bounds[2][2]={{-1.0f,-edge},{edge,1.0f}};
    for(unsigned side=0;side<2;++side) {
        auto* v=g_menuCanvasMaskVertices+side*4;
        const float left=bounds[side][0],right=bounds[side][1];
        v[0]={left,1,0,0,0,0,255};v[1]={right,1,0,0,0,0,255};
        v[2]={right,-1,0,0,0,0,255};v[3]={left,-1,0,0,0,0,255};
        const std::uint16_t indices[6]={0,1,2,0,2,3};
        for(unsigned i=0;i<6;++i) g_menuCanvasMaskIndices[side*6+i]=indices[i]+side*4;
    }
    sceGxmSetCullMode(g_probeContext,SCE_GXM_CULL_NONE);
    sceGxmSetFrontPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetFrontDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetVertexProgram(g_probeContext,g_probeVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext,g_probeFragmentProgram);
    void* uniforms=nullptr;
    if(sceGxmReserveVertexDefaultUniformBuffer(g_probeContext,&uniforms)<0 || !uniforms) return;
    static const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    sceGxmSetUniformDataF(uniforms,g_probeWvpParam,0,16,identity);
    sceGxmSetVertexStream(g_probeContext,0,g_menuCanvasMaskVertices);
    sceGxmDraw(g_probeContext,SCE_GXM_PRIMITIVE_TRIANGLES,SCE_GXM_INDEX_FORMAT_U16,g_menuCanvasMaskIndices,12);
}

static void drawPublishedVdp1Ui(
    Vdp1UiPass pass = Vdp1UiPass::All,
    unsigned int* sharedSpriteSlot = nullptr,
    bool nativeCanvas = false)
{
    const auto& commands = azel_bridge::published_vdp1_ui_commands();
    if(g_sceneGameMode==3u && pass==Vdp1UiPass::Background) {
        static unsigned fieldSpriteTraceFrame=0u;
        ++fieldSpriteTraceFrame;
        if(fieldSpriteTraceFrame==30u || fieldSpriteTraceFrame==90u) {
            unsigned backgrounds=0u,world=0u,other=0u;
            for(const auto& command:commands) {
                if(isVdp1BackgroundCommand(command))++backgrounds;
                else if(command.hasWorldDepth)++world;
                else ++other;
            }
            logging::writef("[FieldVdp1Sprites] sample=%u total=%u background=%u world=%u other=%u\n",
                fieldSpriteTraceFrame,unsigned(commands.size()),backgrounds,world,other);
            unsigned reported=0u;
            for(const auto& command:commands) {
                if(reported++>=24u)break;
                logging::writef("[FieldVdp1Sprite] type=%u SRCA=%04X SIZE=%04X PMOD=%04X COLR=%04X "
                    "A=(%d,%d) B=(%d,%d) hasDepth=%u depth=%.6f world=%u sort=%04X background=%u\n",
                    unsigned(command.cmdCtrl&15u),unsigned(command.cmdSrca),
                    unsigned(command.cmdSize),unsigned(command.cmdPmod),unsigned(command.cmdColr),
                    int(command.xa),int(command.ya),int(command.xb),int(command.yb),
                    unsigned(command.hasDepth),double(command.depth),unsigned(command.hasWorldDepth),
                    unsigned(command.nativeSortKey),unsigned(isVdp1BackgroundCommand(command)));
            }
        }
    }
    if (commands.empty() || !g_textureVertexProgram ||
        !g_textureFragmentProgram || !g_textureWvpParam ||
        !ensureVdp1UiBuffers())
        return;

    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
    // Screen-space VDP1 UI must not inherit polygon rasterization state from
    // the preceding 3D diagnostic mode.
    sceGxmSetFrontPolygonMode(
        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(
        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetFrontDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);

    sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext, g_textureFragmentProgram);

    void* uniforms = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniforms) < 0 || !uniforms)
        return;
    static const float identity[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    sceGxmSetUniformDataF(
        uniforms, g_textureWvpParam, 0, 16, identity);

    static unsigned int uiTraceBudget = 48u;
    if (uiTraceBudget != 0u) {
        logging::writef(
            "[PresentationTrace][NeptuneUI] commands=%u render=%dx%d\n",
            static_cast<unsigned int>(commands.size()),
            viewerRenderWidth(),
            viewerRenderHeight());
    }

    unsigned int localSpriteSlot = 0u;
    unsigned int& spriteSlot = sharedSpriteSlot
        ? *sharedSpriteSlot
        : localSpriteSlot;
    for (const auto& publishedCommand : commands) {
        auto command=publishedCommand; // presentation-only copy; native command remains unchanged
        if(pass==Vdp1UiPass::FrontendProjected && !command.hasWorldDepth)continue;
        if(pass==Vdp1UiPass::FrontendOverlay && command.hasWorldDepth)continue;
        const bool background = isVdp1BackgroundCommand(command);
        const unsigned int commandType = command.cmdCtrl & 0x000Fu;
        // Projected scene sprites retain their producer's real endpoint Z.
        // Saturn packet buckets are priority keys, not GXM depth values.
        const bool worldDepth = !nativeCanvas && pass!=Vdp1UiPass::FrontendOverlay && command.hasWorldDepth && !command.fieldRadar &&
            lagi::native_scene_depth_mode(g_sceneGameMode) && !g_vdp2MenuId && !g_vdp2SaveLayout &&
            g_nativeSceneNearPlane > 0.0f && g_nativeSceneFarPlane > g_nativeSceneNearPlane;
        if (!vdp1UiPassAccepts(pass, background, worldDepth))
            continue;
        const auto commandZ = [&](unsigned i) {
            return worldDepth ? lagi::native_screen_depth(command.viewZ[i],
                g_nativeSceneNearPlane, g_nativeSceneFarPlane) : 0.0f;
        };
        const auto commandDepthFunc = worldDepth ? SCE_GXM_DEPTH_FUNC_LESS_EQUAL : SCE_GXM_DEPTH_FUNC_ALWAYS;
        sceGxmSetFrontDepthFunc(g_probeContext, commandDepthFunc);
        sceGxmSetBackDepthFunc(g_probeContext, commandDepthFunc);
        const auto commandDepthWrite = worldDepth && !lagi::vdp1_half_transparent(command.cmdPmod) ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED;
        sceGxmSetFrontDepthWriteEnable(g_probeContext, commandDepthWrite);
        sceGxmSetBackDepthWriteEnable(g_probeContext, commandDepthWrite);

        if (g_sceneGameMode == 3u && !g_vdp2MenuId && !g_vdp2SaveLayout &&
            command.hasNativeSortKey && command.nativeSortKey != 0) {
            static std::uint16_t depthSources[16]{};
            static unsigned depthReports = 0;
            bool reported = false;
            for (unsigned i = 0; i < depthReports; ++i)
                reported |= depthSources[i] == command.cmdSrca;
            if (!reported && depthReports < 16) {
                depthSources[depthReports++] = command.cmdSrca;
                logging::writef("[NativeSpriteDepth] src=%04X type=%u key=%04X extended=%u depth=%.6f\n",
                    unsigned(command.cmdSrca), commandType, unsigned(command.nativeSortKey),
                    command.hasDepth ? 1u : 0u, double(command.depth));
            }
        }

        const float renderAspect =
            static_cast<float>(viewerRenderWidth()) /
            static_cast<float>(viewerRenderHeight());
        const float saturnAspectCorrection =
            nativeCanvas ? 1.0f : (4.0f / 3.0f) / renderAspect;
        // Only native radar-owned commands use this right-anchored, square
        // integer pixel grid. Keep animation offsets and all authored geometry.
        const float radarScale = std::max(1, viewerRenderHeight() / 224);
        // The settled native frame starts at YA=-96 (16 pixels below
        // the logical top at -112). Screen Y increases downwards: subtract
        // that inset, not add it. All radar-owned sprites, markers, direction
        // lines and altitude polygons share this transform.
        // Settled top = -96 + 112 - 16 = 0 at either render resolution.
        constexpr float kRadarTopShiftNative = -16.0f;
        const auto radarX = [&](float x) {
            return 1.0f + 2.0f * (x - 176.0f) * radarScale / viewerRenderWidth();
        };
        const auto radarY = [&](float y) {
            return 1.0f - 2.0f * (y + 112.0f + kRadarTopShiftNative) * radarScale / viewerRenderHeight();
        };

        // Native solid polygons (4) include battle HP/BP/power/enemy gauges,
        // not just the radar altitude fill. Only radar ownership changes the
        // coordinate transform; it must not gate primitive support.
        if (commandType == 4u || commandType == 6u) {
            if (!g_probeVertexProgram ||
                !g_probeFragmentProgram || !g_probeWvpParam) continue;
            unsigned slot=0;
            if (!lagi::reserveNativeVdp1SpriteSlot(spriteSlot,slot)) {
                ++g_profileSprites.slotSkips;
                continue;
            }
            auto* vertices = g_vdp1UiLineVertices + slot * 4u;
            const auto c = command.cmdColr;
            const auto expand = [](unsigned v) { return static_cast<std::uint8_t>((v << 3) | (v >> 2)); };
            const std::int16_t xs[4] = {command.xa,command.xb,command.xc,command.xd};
            const std::int16_t ys[4] = {command.ya,command.yb,command.yc,command.yd};
            for (unsigned i = 0; i < 4; ++i)
                vertices[i] = {command.fieldRadar ? radarX(xs[i]) : xs[i] / 176.0f * saturnAspectCorrection,
                    command.fieldRadar ? radarY(ys[i]) : -ys[i] / 112.0f, commandZ(i),
                    expand(c & 31u), expand((c >> 5) & 31u), expand((c >> 10) & 31u),
                    static_cast<std::uint8_t>(lagi::vdp1_half_transparent(command.cmdPmod) ? 128u : 255u)};
            sceGxmSetVertexProgram(g_probeContext, g_probeVertexProgram);
            sceGxmSetFragmentProgram(g_probeContext,nativeSolidFragmentProgram(command.cmdPmod));
            const auto solidPolygonMode = commandType == 6u
                ? SCE_GXM_POLYGON_MODE_LINE : SCE_GXM_POLYGON_MODE_TRIANGLE_FILL;
            sceGxmSetFrontPolygonMode(g_probeContext, solidPolygonMode);
            sceGxmSetBackPolygonMode(g_probeContext, solidPolygonMode);
            void* colorUniforms = nullptr;
            if (sceGxmReserveVertexDefaultUniformBuffer(g_probeContext, &colorUniforms) >= 0 && colorUniforms) {
                sceGxmSetUniformDataF(colorUniforms, g_probeWvpParam, 0, 16, identity);
                sceGxmSetVertexStream(g_probeContext, 0, vertices);
                sceGxmDraw(g_probeContext, commandType == 4u ? SCE_GXM_PRIMITIVE_TRIANGLES : SCE_GXM_PRIMITIVE_LINES,
                    SCE_GXM_INDEX_FORMAT_U16, commandType == 4u ? g_vdp1UiIndices : g_vdp1UiLineIndices,
                    commandType == 4u ? 6u : 2u);
            }
            // A normal radar frame follows the solid direction-line command.
            // Restore both stages and its vertex uniforms, not just the
            // fragment program: color and textured vertex layouts differ.
            sceGxmSetFrontPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
            sceGxmSetBackPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
            sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
            sceGxmSetFragmentProgram(g_probeContext, g_textureFragmentProgram);
            void* radarTextureUniforms = nullptr;
            if (sceGxmReserveVertexDefaultUniformBuffer(g_probeContext, &radarTextureUniforms) >= 0 && radarTextureUniforms)
                sceGxmSetUniformDataF(radarTextureUniforms, g_textureWvpParam, 0, 16, identity);
            continue;
        }

        // VDP1 polyline. Town LCS uses this for the shrinking white
        // selection rectangle before the steady-state cursor/target sprites.
        if (commandType == 0x0005u) {
            if (!g_probeVertexProgram || !g_probeFragmentProgram ||
                !g_probeWvpParam)
                continue;
            unsigned slot=0;
            if (!lagi::reserveNativeVdp1SpriteSlot(spriteSlot,slot)) {
                ++g_profileSprites.slotSkips;
                continue;
            }
            auto* lineVertices = g_vdp1UiLineVertices + slot * 4u;

            const std::uint16_t c = command.cmdColr;
            const std::uint8_t r = static_cast<std::uint8_t>(
                (((c >> 0) & 31u) << 3) | (((c >> 0) & 31u) >> 2));
            const std::uint8_t g = static_cast<std::uint8_t>(
                (((c >> 5) & 31u) << 3) | (((c >> 5) & 31u) >> 2));
            const std::uint8_t b = static_cast<std::uint8_t>(
                (((c >> 10) & 31u) << 3) | (((c >> 10) & 31u) >> 2));

            const float x[4] = {
                (static_cast<float>(command.xa) / 176.0f) *
                    saturnAspectCorrection,
                (static_cast<float>(command.xb) / 176.0f) *
                    saturnAspectCorrection,
                (static_cast<float>(command.xc) / 176.0f) *
                    saturnAspectCorrection,
                (static_cast<float>(command.xd) / 176.0f) *
                    saturnAspectCorrection
            };
            const float y[4] = {
                -static_cast<float>(command.ya) / 112.0f,
                -static_cast<float>(command.yb) / 112.0f,
                -static_cast<float>(command.yc) / 112.0f,
                -static_cast<float>(command.yd) / 112.0f
            };
            for (unsigned int i = 0; i < 4u; ++i)
                lineVertices[i] = {
                    x[i], y[i], 0.0f, r, g, b, 255u
                };

            sceGxmSetVertexProgram(g_probeContext, g_probeVertexProgram);
            sceGxmSetFragmentProgram(
                g_probeContext, g_probeFragmentProgram);
            sceGxmSetFrontPolygonMode(
                g_probeContext, SCE_GXM_POLYGON_MODE_LINE);
            sceGxmSetBackPolygonMode(
                g_probeContext, SCE_GXM_POLYGON_MODE_LINE);
            void* lineUniforms = nullptr;
            if (sceGxmReserveVertexDefaultUniformBuffer(
                    g_probeContext, &lineUniforms) >= 0 && lineUniforms) {
                sceGxmSetUniformDataF(
                    lineUniforms, g_probeWvpParam, 0, 16, identity);
                sceGxmSetVertexStream(
                    g_probeContext, 0, lineVertices);
                sceGxmDraw(
                    g_probeContext,
                    SCE_GXM_PRIMITIVE_LINES,
                    SCE_GXM_INDEX_FORMAT_U16,
                    g_vdp1UiLineIndices,
                    8);
            }

            // Restore the textured UI pipeline for subsequent sprite commands.
            sceGxmSetFrontPolygonMode(
                g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
            sceGxmSetBackPolygonMode(
                g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
            sceGxmSetVertexProgram(
                g_probeContext, g_textureVertexProgram);
            sceGxmSetFragmentProgram(
                g_probeContext, g_textureFragmentProgram);
            void* textureUniforms = nullptr;
            if (sceGxmReserveVertexDefaultUniformBuffer(
                    g_probeContext, &textureUniforms) >= 0 &&
                textureUniforms) {
                sceGxmSetUniformDataF(
                    textureUniforms,
                    g_textureWvpParam,
                    0, 16, identity);
            }
            continue;
        }

        // Town Lock-On uses scaled sprites (type 1), while Azel's
        // multi-choice cursor uses a normal VDP1 sprite (type 0). Both are
        // authentic Azel commands and share the same decoded texture path.
        if ((commandType != 0x0000u &&
             commandType != 0x0001u &&
             commandType != 0x0002u) ||
            ((command.cmdCtrl >> 8) & 0xFu) != 0u ||
            command.cmdSrca == 0u)
            continue;

        GpuMode1Texture* texture=nullptr;
#if LAGI_BATTLE_HUD_EXTENSIONS
        // Only two explicitly tagged native draw sites can substitute art.
        // Retain the centered 4:3 layout; add coverage into the side margin.
        if (!nativeCanvas && renderAspect>4.0f/3.0f &&
            !worldDepth && !command.hasWorldDepth && !command.fieldRadar &&
            !command.leftEdgeAnchored && !command.hasGouraud) {
            const auto* extension=lagi::battle_hud_art::select(command.battleHudExtension);
            if(extension && extension->accepts(command)) {
                const unsigned address=unsigned(command.cmdSrca)*8u;
                const unsigned originalBytes=extension->originalBytes();
                if(address+originalBytes<=0x80000u &&
                    extension->matchesOriginal(getVdp1Pointer(0x25C00000u+address))) {
                    // Decode replacement with the actual relocated native LUT,
                    // same PMOD, priority, stochastic filter and texture path.
                    texture=findOrUploadVdp1UiTexture(command,extension);
                    if(texture) {
                        extension->place(command);
                        static bool reported[2]{};
                        const unsigned slot=command.battleHudExtension-1u;
                        if(!reported[slot]) {
                            reported[slot]=true;
                            logging::writef("[BattleHudExtension] kind=%u src=%04X size=%04X A=(%d,%d) nativeLut=%04X\n",
                                unsigned(command.battleHudExtension),unsigned(command.cmdSrca),
                                unsigned(command.cmdSize),int(command.xa),int(command.ya),unsigned(command.cmdColr));
                        }
                    }
                }
            }
            if(command.battleHudExtension && !texture) {
                static unsigned rejected=0;
                if(rejected<4u) {
                    ++rejected;
                    logging::writef("[BattleHudExtension] fallback kind=%u src=%04X size=%04X reason=descriptor-source-or-upload\n",
                        unsigned(command.battleHudExtension),unsigned(command.cmdSrca),unsigned(command.cmdSize));
                }
            }
        }
#endif
        if(!texture)texture=findOrUploadVdp1UiTexture(command);
        if (!texture) {
            if (uiTraceBudget != 0u) {
                logging::writef(
                    "[PresentationTrace][NeptuneUI] DROP type=%u CTRL=%04X "
                    "PMOD=%04X COLR=%04X SRCA=%04X SIZE=%04X "
                    "pass=%u depth=%.6f reason=texture\n",
                    commandType,
                    command.cmdCtrl,
                    command.cmdPmod,
                    command.cmdColr,
                    command.cmdSrca,
                    command.cmdSize,
                    static_cast<unsigned int>(pass),
                    static_cast<double>(command.depth));
                --uiTraceBudget;
            }
            continue;
        }

        if (uiTraceBudget != 0u) {
            logging::writef(
                "[PresentationTrace][NeptuneUI] DRAW type=%u CTRL=%04X "
                "PMOD=%04X COLR=%04X SRCA=%04X SIZE=%04X "
                "A=(%d,%d) B=(%d,%d) pass=%u depth=%.6f\n",
                commandType,
                command.cmdCtrl,
                command.cmdPmod,
                command.cmdColr,
                command.cmdSrca,
                command.cmdSize,
                command.xa, command.ya,
                command.xb, command.yb,
                static_cast<unsigned int>(pass),
                static_cast<double>(command.depth));
            --uiTraceBudget;
        }

        // FLD_A3's 48x48 radar sphere deliberately uses alternating
        // transparent texels (Saturn mesh-style translucency). Preserve that
        // pattern with point sampling. Its 48x48 reference size belongs to
        // the 480x272 layout, not to the selected output resolution.
        const bool fieldRadarMap =
            command.fieldRadar &&
            commandType == 0x0000u &&
            command.cmdPmod == 0x0088u &&
            command.cmdSize == 0x0630u;

        // Match the horizontal presentation transform used by
        // buildAzelProjection(). Azel emits centered 352x224 VDP1
        // coordinates, while Neptune presents that Saturn-authored image in
        // a centered 4:3 region of the Vita framebuffer.
        const float x0 =
            (static_cast<float>(command.xa) / 176.0f) *
            saturnAspectCorrection;
        const float y0 =
            -static_cast<float>(command.ya) / 112.0f;

        float x1 = x0;
        float y1 = y0;
        if (commandType == 0x0001u) {
            // Scaled sprite: Azel supplies the opposite corner directly.
            x1 =
                (static_cast<float>(command.xc + 1) / 176.0f) *
                saturnAspectCorrection;
            y1 =
                -static_cast<float>(command.yc + 1) / 112.0f;
        } else {
            // Normal sprite: CMDSIZE stores width in 8-pixel units in the
            // upper byte and height in pixels in the lower byte. XA/YA is
            // the sprite origin; XB..YD are not geometry for this command.
            const unsigned int spriteWidth =
                ((static_cast<unsigned int>(command.cmdSize) >> 8) &
                 0x3Fu) * 8u;
            const unsigned int spriteHeight =
                static_cast<unsigned int>(command.cmdSize) & 0xFFu;
            if (!spriteWidth || !spriteHeight)
                continue;

            if (fieldRadarMap) {
                // Keep the established layout size: 48x48 at 480x272,
                // 96x96 at 960x544. The origin follows the same native UI
                // transform as the radar frame and other decorations.
                constexpr float radarReferenceWidth = 480.0f;
                constexpr float radarReferenceHeight = 272.0f;
                x1 = x0 +
                    (2.0f * static_cast<float>(spriteWidth)) /
                    radarReferenceWidth;
                y1 = y0 -
                    (2.0f * static_cast<float>(spriteHeight)) /
                    radarReferenceHeight;
            } else {
                x1 =
                    (static_cast<float>(
                        command.xa +
                        static_cast<std::int16_t>(spriteWidth)) /
                     176.0f) *
                    saturnAspectCorrection;
                y1 =
                    -static_cast<float>(
                        command.ya +
                        static_cast<std::int16_t>(spriteHeight)) /
                    112.0f;
            }
        }

        const float u0 = fieldRadarMap ? 0.0f : 0.5f / static_cast<float>(texture->width);
        const float v0 = fieldRadarMap ? 0.0f : 0.5f / static_cast<float>(texture->height);
        const float u1 =
            fieldRadarMap ? 1.0f : (static_cast<float>(texture->width) - 0.5f) /
            static_cast<float>(texture->width);
        const float v1 =
            fieldRadarMap ? 1.0f : (static_cast<float>(texture->height) - 0.5f) /
            static_cast<float>(texture->height);
        const float uv[4][2] = {
            {u0,v0}, {u1,v0}, {u1,v1}, {u0,v1}
        };

        if (commandType == 0x0000u) {
            static bool reportedNormalGeometry = false;
            if (!reportedNormalGeometry) {
                logging::writef(
                    "[VDP1NormalGeom] A=(%d,%d) ndc=(%.4f,%.4f)-(%.4f,%.4f) CTRL=%04X\n",
                    static_cast<int>(command.xa),
                    static_cast<int>(command.ya),
                    x0, y0, x1, y1,
                    static_cast<unsigned int>(command.cmdCtrl));
                reportedNormalGeometry = true;
            }
        }
        int order[4] = {0,1,2,3};
        switch ((command.cmdCtrl >> 4) & 3u) {
        case 1:
            order[0]=1; order[1]=0; order[2]=3; order[3]=2;
            break;
        case 2:
            order[0]=3; order[1]=2; order[2]=1; order[3]=0;
            break;
        case 3:
            order[0]=2; order[1]=3; order[2]=0; order[3]=1;
            break;
        default:
            break;
        }

        unsigned slot=0;
        if (!lagi::reserveNativeVdp1SpriteSlot(spriteSlot,slot)) {
            ++g_profileSprites.slotSkips;
            continue;
        }

        azel::DebugTextureVertex* const spriteVertices =
            g_vdp1UiVertices + slot * 4u;
        SubdivGouraudVertex* const gouraudVertices =
            g_vdp1UiGouraudVertices + slot * 4u;

        float pos[4][2] = {
            {x0,y0}, {x1,y0}, {x1,y1}, {x0,y1}
        };
        if (command.fieldRadar && commandType == 0u) {
            const float width = ((command.cmdSize >> 8) & 0x3Fu) * 8u;
            const float height = command.cmdSize & 0xFFu;
            pos[0][0] = pos[3][0] = radarX(command.xa);
            pos[1][0] = pos[2][0] = radarX(command.xa + width);
            pos[0][1] = pos[1][1] = radarY(command.ya);
            pos[2][1] = pos[3][1] = radarY(command.ya + height);
        }
        if(command.leftEdgeAnchored && !nativeCanvas && commandType==0u) {
            const float shift=lagi::uiLeftEdgeShift(command.leftEdgeOrigin,saturnAspectCorrection);
            for(auto& point:pos)point[0]+=shift;
        }
        if (commandType == 0x0002u) {
            // Distorted sprite: Azel supplies all four projected corners.
            // D5's native particles and name-entry exit sprite use this path.
            pos[0][0] = (static_cast<float>(command.xa) / 176.0f) *
                saturnAspectCorrection;
            pos[0][1] = -static_cast<float>(command.ya) / 112.0f;
            pos[1][0] = (static_cast<float>(command.xb) / 176.0f) *
                saturnAspectCorrection;
            pos[1][1] = -static_cast<float>(command.yb) / 112.0f;
            pos[2][0] = (static_cast<float>(command.xc) / 176.0f) *
                saturnAspectCorrection;
            pos[2][1] = -static_cast<float>(command.yc) / 112.0f;
            pos[3][0] = (static_cast<float>(command.xd) / 176.0f) *
                saturnAspectCorrection;
            pos[3][1] = -static_cast<float>(command.yd) / 112.0f;
            if (worldDepth) {
                lagi::NativeScreenQuad nativeQuad = {{{float(command.xa),float(command.ya)},
                    {float(command.xb),float(command.yb)}, {float(command.xc),float(command.yc)},
                    {float(command.xd),float(command.yd)}}};
                if (lagi::expand_native_collapsed_quad(nativeQuad)) {
                    for (unsigned i=0;i<4;++i) {
                        pos[i][0]=nativeQuad[i][0]/176.0f*saturnAspectCorrection;
                        pos[i][1]=-nativeQuad[i][1]/112.0f;
                    }
                    static unsigned collapsedRayBudget=8;
                    if (collapsedRayBudget) {
                        --collapsedRayBudget;
                        logging::writef("[NativeRayCoverage] src=%04X A=%d,%d B=%d,%d C=%d,%d D=%d,%d z=%.4f,%.4f\n",
                            command.cmdSrca,command.xa,command.ya,command.xb,command.yb,
                            command.xc,command.yc,command.xd,command.yd,
                            double(command.viewZ[0]),double(command.viewZ[1]));
                    }
                }
            }
        }
        // Identify oversized late-composed sprites without suppressing or
        // reordering native commands. Limit to eight unique field rectangles.
        if (g_sceneGameMode == 3u && commandType != 0u) {
            static unsigned rectangleBudget = 8u;
            static std::uint64_t lastRectangle = 0u;
            const float width = std::abs(pos[2][0] - pos[0][0]) *
                176.0f / saturnAspectCorrection;
            const float height = std::abs(pos[2][1] - pos[0][1]) * 112.0f;
            const std::uint64_t key =
                (static_cast<std::uint64_t>(command.cmdSrca) << 32) |
                (static_cast<std::uint64_t>(command.cmdSize) << 16) |
                command.cmdPmod;
            if (rectangleBudget && width * height >= 8192.0f &&
                key != lastRectangle) {
                lastRectangle = key;
                --rectangleBudget;
                logging::writef(
                    "[SceneOverlay] type=%u CTRL=%04X PMOD=%04X "
                    "COLR=%04X SRCA=%04X SIZE=%04X "
                    "A=%d,%d B=%d,%d C=%d,%d D=%d,%d\n",
                    commandType, command.cmdCtrl, command.cmdPmod,
                    command.cmdColr, command.cmdSrca, command.cmdSize,
                    command.xa, command.ya, command.xb, command.yb,
                    command.xc, command.yc, command.xd, command.yd);
            }
        }
        for (unsigned int i = 0; i < 4u; ++i) {
            spriteVertices[i] = {
                pos[i][0], pos[i][1], commandZ(i),
                uv[order[i]][0], uv[order[i]][1]
            };
        }

        // GXM consumes vertex streams asynchronously. Never overwrite a
        // vertex slice after issuing its draw within the same scene; the next
        // VDP1 sprite gets a separate 4-vertex region.
        sceGxmSetVertexStream(g_probeContext, 0, spriteVertices);
        const bool shaded = command.hasGouraud &&
            g_gouraudSubdivVertexProgram && g_texturedGouraudSubdivFragmentProgram;
        const bool blended = lagi::vdp1_half_transparent(command.cmdPmod);
        const bool mesh = (command.cmdPmod & 0x100u)!=0;
        // Reconstruct presentation/UI sprites stochastically only when
        // they are neither scene effects nor VDP1 mesh sprites. Both scene
        // sprites and mesh sprites retain native point-sampled texels,
        // while mesh shaders and half-transparency behavior remain intact.
        // Classify scene effects by command provenance and pass, not IDs.
        const bool sceneSprite = !nativeCanvas &&
            (background || command.hasWorldDepth ||
             pass == Vdp1UiPass::Background ||
             pass == Vdp1UiPass::WorldEffects);
        const bool stochasticSprite = kStochastic && !sceneSprite && !mesh;
        const bool pointSampleSprite = sceneSprite || mesh;
        if (g_sceneGameMode==4u && worldDepth) {
            static std::uint64_t seen[64]{};
            static unsigned count=0;
            const auto key=lagi::ui_texture_key(command.cmdPmod,command.cmdColr,command.cmdSrca,command.cmdSize);
            bool found=false;
            for(unsigned i=0;i<count;++i) found|=seen[i]==key;
            if (!found && count<64) {
                seen[count++]=key;
                logging::writef("[NativeEffectMaterial] PMOD=%04X SRCA=%04X SIZE=%04X mesh=%u shaded=%u\n",
                    command.cmdPmod,command.cmdSrca,command.cmdSize,mesh?1u:0u,shaded?1u:0u);
            }
        }
        sceGxmSetFragmentProgram(g_probeContext, mesh
            ? (blended ? g_nativeBlendPrograms[BlendMesh] : g_meshTextureFragmentProgram)
            : (blended ? g_nativeBlendPrograms[BlendTexture] : g_textureFragmentProgram));
        if (g_sceneGameMode == 3u && command.hasGouraud) {
            // Sample distinct texture sources, not the first eight draws:
            // recurring early effects otherwise consume every report before
            // collection orbs and their trails ever reach this path.
            static std::uint16_t reportedSources[64]{};
            static unsigned colorReports = 0u;
            bool reported = false;
            for (unsigned i = 0; i < colorReports; ++i)
                reported |= reportedSources[i] == command.cmdSrca;
            if (!reported && colorReports < 64u) {
                reportedSources[colorReports++] = command.cmdSrca;
                logging::writef(
                    "[NativeSpriteColor] src=%04X pmod=%04X shaded=%u "
                    "colors=%04X,%04X,%04X,%04X\n",
                    static_cast<unsigned>(command.cmdSrca),
                    static_cast<unsigned>(command.cmdPmod), shaded ? 1u : 0u,
                    static_cast<unsigned>(command.gouraud[0]),
                    static_cast<unsigned>(command.gouraud[1]),
                    static_cast<unsigned>(command.gouraud[2]),
                    static_cast<unsigned>(command.gouraud[3]));
            }
        }
        if (shaded) {
            for (unsigned i = 0; i < 4u; ++i) {
                const unsigned c = command.gouraud[i];
                gouraudVertices[i] = {pos[i][0], pos[i][1], commandZ(i),
                    uv[order[i]][0], uv[order[i]][1],
                    (static_cast<int>(c & 31u) - 16) / 31.0f,
                    (static_cast<int>((c >> 5) & 31u) - 16) / 31.0f,
                    (static_cast<int>((c >> 10) & 31u) - 16) / 31.0f};
            }
            sceGxmSetVertexProgram(g_probeContext, g_gouraudSubdivVertexProgram);
            sceGxmSetFragmentProgram(g_probeContext, mesh ? g_gouraudMeshPrograms[blended?1:0] :
                (blended ? g_nativeBlendPrograms[BlendSubdiv] : g_texturedGouraudSubdivFragmentProgram));
            void* shadeUniforms = nullptr;
            if (sceGxmReserveVertexDefaultUniformBuffer(g_probeContext, &shadeUniforms) >= 0 && shadeUniforms)
                sceGxmSetUniformDataF(shadeUniforms, g_gouraudSubdivWvpParam, 0, 16, identity);
            sceGxmSetVertexStream(g_probeContext, 0, gouraudVertices);
        }
        if (shaded && !fieldRadarMap && stochasticSprite) {
            setStochasticGouraud(texture->width, texture->height, blended, mesh);
            sceGxmTextureSetMinFilter(
                &texture->texture, SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetMagFilter(
                &texture->texture, SCE_GXM_TEXTURE_FILTER_POINT);
        }
        if (!shaded && !fieldRadarMap && stochasticSprite && !mesh) {
            setStochastic(texture->width, texture->height, blended);
            sceGxmTextureSetMinFilter(&texture->texture,SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetMagFilter(&texture->texture,SCE_GXM_TEXTURE_FILTER_POINT);
        }
        if (fieldRadarMap || pointSampleSprite) {
            sceGxmTextureSetMinFilter(
                &texture->texture, SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetMagFilter(
                &texture->texture, SCE_GXM_TEXTURE_FILTER_POINT);
        }
        sceGxmSetFragmentTexture(
            g_probeContext, 0, &texture->texture);
        ++g_profileSprites.draws;
        if (worldDepth) ++g_profileSprites.worldTagged;
        if (shaded) ++g_profileSprites.shaded;
        const auto bboxPixels=lagi::sprite_bbox_pixels(
            pos,viewerRenderWidth(),viewerRenderHeight());
        g_profileSprites.bboxPixels+=bboxPixels;
        const int spriteResult=sceGxmDraw(
            g_probeContext,
            SCE_GXM_PRIMITIVE_TRIANGLES,
            SCE_GXM_INDEX_FORMAT_U16,
            g_vdp1UiIndices,
            6);
        (void)spriteResult;
#if LAGI_WORLD_SPRITE_TRACE
        if(g_gpuPassSample && g_viewMode==7 && pass==Vdp1UiPass::WorldEffects && worldDepth) {
            // The actual submitted position, after any native collapsed
            // quad expansion, is the authority. No primitive is changed.
            const double area=lagi::worldSpriteCoveragePixels(pos,
                viewerRenderWidth(),viewerRenderHeight());
            auto& stats=g_worldSpriteTrace;
            ++stats.draws;stats.failed+=unsigned(spriteResult<0);
            stats.half+=unsigned(blended);stats.mesh+=unsigned(mesh);
            stats.shaded+=unsigned(shaded);
            stats.area+=area;stats.bbox+=bboxPixels;
            if(blended)stats.halfArea+=area;
            if(mesh)stats.meshArea+=area;
            if(stats.draws<=16u) {
                logging::writef("[WorldSpriteDraw] publication=%llu slot=%u PMOD=%04X CTRL=%04X COLR=%04X SRCA=%04X SIZE=%04X texture=%ux%u area=%.1f bbox=%llu half=%u mesh=%u shaded=%u point=%u writes=%u viewZ=%.5f,%.5f,%.5f,%.5f result=%08X\n",
                    static_cast<unsigned long long>(azel_bridge::published_frame_number()),slot,
                    unsigned(command.cmdPmod),unsigned(command.cmdCtrl),unsigned(command.cmdColr),
                    unsigned(command.cmdSrca),unsigned(command.cmdSize),
                    unsigned(texture->width),unsigned(texture->height),area,
                    static_cast<unsigned long long>(bboxPixels),unsigned(blended),unsigned(mesh),
                    unsigned(shaded),unsigned(pointSampleSprite),
                    unsigned(commandDepthWrite==SCE_GXM_DEPTH_WRITE_ENABLED),
                    double(command.viewZ[0]),double(command.viewZ[1]),
                    double(command.viewZ[2]),double(command.viewZ[3]),unsigned(spriteResult));
            }
        }
#endif
        if (!shaded && !fieldRadarMap && stochasticSprite) {
            sceGxmTextureSetMinFilter(&texture->texture,SCE_GXM_TEXTURE_FILTER_LINEAR);
            sceGxmTextureSetMagFilter(&texture->texture,SCE_GXM_TEXTURE_FILTER_LINEAR);
            sceGxmSetFragmentProgram(g_probeContext,g_textureFragmentProgram);
        }
        if (shaded) {
            if (stochasticSprite) {
                sceGxmTextureSetMinFilter(
                    &texture->texture, SCE_GXM_TEXTURE_FILTER_LINEAR);
                sceGxmTextureSetMagFilter(
                    &texture->texture, SCE_GXM_TEXTURE_FILTER_LINEAR);
            }
            sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
            sceGxmSetFragmentProgram(g_probeContext, g_textureFragmentProgram);
            void* textureUniforms = nullptr;
            if (sceGxmReserveVertexDefaultUniformBuffer(g_probeContext, &textureUniforms) >= 0 && textureUniforms)
                sceGxmSetUniformDataF(textureUniforms, g_textureWvpParam, 0, 16, identity);
        }
        if (fieldRadarMap || pointSampleSprite) {
            sceGxmTextureSetMinFilter(
                &texture->texture, SCE_GXM_TEXTURE_FILTER_LINEAR);
            sceGxmTextureSetMagFilter(
                &texture->texture, SCE_GXM_TEXTURE_FILTER_LINEAR);
        }
    }

}

static bool uploadVdp1Textures(const Vdp1ModelSource& model,
    bool preservePrefix = false, bool refreshPrefix = false)
{
    if (!preservePrefix)
        freeVdp1Textures();

    g_nativeTextureUploadCount = 0u;
    const std::uint64_t uploadStartUs = sceKernelGetProcessTimeWide();
    std::uint64_t allocationUs = 0u;
    std::uint64_t opacityUs = 0u;
    std::uint64_t copyUs = 0u;
    std::uint64_t setupUs = 0u;
    std::size_t copiedBytes = 0u;

    if (!model.valid())
        return false;

    g_vdp1GpuTextures.reserve(model.textureCount);

    const std::size_t firstTexture = g_vdp1GpuTextures.size();
    const bool pooled = lagi::native_scene_mode(g_sceneGameMode);
    g_nativeGpuTextureGenerations.resize(model.textureCount, 0u);
    std::size_t remainingNewTextureBytes = 0u;
    if (pooled && firstTexture < model.textureCount) {
        for (std::size_t i = firstTexture; i < model.textureCount; ++i) {
            const auto& texture = model.textures[i];
            const std::size_t bytes = ((texture.width + 7u) & ~7u) *
                static_cast<std::size_t>(texture.height) * sizeof(std::uint32_t);
            remainingNewTextureBytes += (bytes + 63u) & ~std::size_t(63u);
        }
    }
    for (std::size_t textureIndex = refreshPrefix ? 0u : firstTexture;
         textureIndex < model.textureCount; ++textureIndex) {
        const auto& source = model.textures[textureIndex];
        if (!source.width || !source.height ||
            source.rgba.size() != source.width * source.height)
            return false;

        const unsigned int stridePixels = (source.width + 7u) & ~7u;
        const unsigned int bytes =
            stridePixels * source.height * sizeof(std::uint32_t);

        const bool retained = textureIndex < firstTexture;
        if (pooled && retained &&
            textureIndex < g_nativeDecodedTextureGenerations.size() &&
            g_nativeGpuTextureGenerations[textureIndex] ==
                g_nativeDecodedTextureGenerations[textureIndex])
            continue;
        GpuMode1Texture gpu{};
        if (retained) {
            gpu = g_vdp1GpuTextures[textureIndex];
        } else if (pooled) {
            const std::size_t alignedBytes = (bytes + 63u) & ~std::size_t(63u);
            std::size_t slabIndex = findTextureSlabWithSpace(
                g_fieldTextureSlabs, alignedBytes);
            if (slabIndex == g_fieldTextureSlabs.size()) {
                FieldTextureSlab newSlab{};
                newSlab.bytes = std::max(remainingNewTextureBytes,
                    std::size_t(1024u * 1024u));
                const auto allocationStartUs = sceKernelGetProcessTimeWide();
                newSlab.data = probeGpuAlloc(newSlab.bytes,
                    SCE_GXM_MEMORY_ATTRIB_READ, &newSlab.uid);
                allocationUs += sceKernelGetProcessTimeWide() - allocationStartUs;
                if (!newSlab.data)
                    return false;
                g_fieldTextureSlabs.push_back(newSlab);
                logging::writef("[FieldTexturePool] bytes=%u textures=%u slabs=%u\n",
                    static_cast<unsigned>(newSlab.bytes),
                    static_cast<unsigned>(model.textureCount - textureIndex),
                    static_cast<unsigned>(g_fieldTextureSlabs.size()));
            }
            auto& slab = g_fieldTextureSlabs[slabIndex];
            gpu.data = static_cast<unsigned char*>(slab.data) + slab.used;
            slab.used += alignedBytes;
            remainingNewTextureBytes -= alignedBytes;
        } else {
            const auto allocationStartUs = sceKernelGetProcessTimeWide();
            gpu.data = probeGpuAlloc(bytes, SCE_GXM_MEMORY_ATTRIB_READ, &gpu.uid);
            allocationUs += sceKernelGetProcessTimeWide() - allocationStartUs;
        }
        if (!gpu.data)
            return false;

        gpu.width = source.width;
        gpu.height = source.height;
        const auto opacityStartUs = sceKernelGetProcessTimeWide();
        gpu.opaque = source.opacityKnown ? source.opaque
            : texturePixelsOpaque(source.rgba.data(), source.rgba.size());
        gpu.nativeSelectorMask = lagi::vdp1PrioritySelectorCoverage(
            source.rgba.data(),source.rgba.size());
        opacityUs += sceKernelGetProcessTimeWide() - opacityStartUs;
        gpu.mesh = (source.cmdPmod & 0x0100u) != 0u;
        gpu.cmdPmod = source.cmdPmod;
        gpu.cmdColr = source.cmdColr;
        gpu.cmdSrca = source.cmdSrca;
        gpu.cmdSize = source.cmdSize;
        auto* dst = static_cast<std::uint32_t*>(gpu.data);
        const auto copyStartUs = sceKernelGetProcessTimeWide();
        if (stridePixels == source.width) {
            std::memcpy(dst, source.rgba.data(), bytes);
        } else {
            // Preserve zeroed padding without clearing texels that the upload
            // immediately overwrites. The resulting GPU bytes are identical.
            for (unsigned int y = 0; y < source.height; ++y) {
                auto* row = dst + y * stridePixels;
                std::memcpy(row,
                    source.rgba.data() + y * source.width,
                    source.width * sizeof(std::uint32_t));
                std::memset(row + source.width, 0,
                    (stridePixels - source.width) * sizeof(std::uint32_t));
            }
        }

        copyUs += sceKernelGetProcessTimeWide() - copyStartUs;
        copiedBytes += bytes;
        const auto setupStartUs = sceKernelGetProcessTimeWide();
        if (!retained && sceGxmTextureInitLinear(
                &gpu.texture,
                gpu.data,
                SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
                source.width,
                source.height,
                0) < 0) {
            if (gpu.uid >= 0) {
                sceGxmUnmapMemory(gpu.data);
                sceKernelFreeMemBlock(gpu.uid);
            }
            return false;
        }

        if (!retained) {
            sceGxmTextureSetMinFilter(
                &gpu.texture, SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetMagFilter(
                &gpu.texture, SCE_GXM_TEXTURE_FILTER_POINT);
        }

        if (retained)
            g_vdp1GpuTextures[textureIndex] = gpu;
        else
            g_vdp1GpuTextures.push_back(gpu);
        ++g_nativeTextureUploadCount;
        if (pooled && textureIndex < g_nativeDecodedTextureGenerations.size())
            g_nativeGpuTextureGenerations[textureIndex] =
                g_nativeDecodedTextureGenerations[textureIndex];
        setupUs += sceKernelGetProcessTimeWide() - setupStartUs;
    }

    if (pooled && g_nativeTextureUploadCount != 0u) {
        logging::writef("[NativeTextureUploadStages] uploaded=%u bytes=%u alloc=%uus opacity=%uus copy=%uus setup=%uus total=%uus\n",
            g_nativeTextureUploadCount, static_cast<unsigned>(copiedBytes),
            static_cast<unsigned>(allocationUs), static_cast<unsigned>(opacityUs),
            static_cast<unsigned>(copyUs), static_cast<unsigned>(setupUs),
            static_cast<unsigned>(sceKernelGetProcessTimeWide() - uploadStartUs));
    }
    return g_vdp1GpuTextures.size() == model.textureCount;
}

static bool buildVdp1TexturedBuffers(
    const Vdp1ModelSource& model,
    bool reuseMappedBuffers,
    bool buildPayload,
    unsigned int allocationVertexCount = 0u)
{
    if (!model.valid() || model.vertexCount > 65535u ||
        g_vdp1GpuTextures.empty())
        return false;

    const unsigned int vertexCount =
        static_cast<unsigned int>(model.vertexCount);

    allocationVertexCount = std::max(allocationVertexCount, vertexCount);

    const unsigned int textureVertexBytes =
        allocationVertexCount * sizeof(azel::DebugTextureVertex);
    const unsigned int gouraudVertexBytes =
        allocationVertexCount * sizeof(azel::DebugGouraudPayloadVertex);
    const unsigned int indexBytes =
        allocationVertexCount * sizeof(std::uint16_t);

    if (!reuseMappedBuffers) {
        const std::uint64_t allocStartUs = sceKernelGetProcessTimeWide();
        g_vdp1TextureVertices =
            static_cast<azel::DebugTextureVertex*>(
                probeGpuAlloc(
                    textureVertexBytes,
                    SCE_GXM_MEMORY_ATTRIB_READ,
                    &g_vdp1TextureVertexUid));
        g_vdp1GouraudVertices =
            static_cast<azel::DebugGouraudPayloadVertex*>(
                probeGpuAlloc(
                    gouraudVertexBytes,
                    SCE_GXM_MEMORY_ATTRIB_READ,
                    &g_vdp1GouraudVertexUid));
        g_vdp1TextureIndices =
            static_cast<std::uint16_t*>(
                probeGpuAlloc(
                    indexBytes,
                    SCE_GXM_MEMORY_ATTRIB_READ,
                    &g_vdp1TextureIndexUid));
        g_profilePrepareTexturedAllocUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - allocStartUs);
        g_vdp1TextureVertexCapacity = allocationVertexCount;
        g_vdp1TextureIndexCapacity = allocationVertexCount;
    }

    if (!g_vdp1TextureVertices ||
        !g_vdp1GouraudVertices ||
        !g_vdp1TextureIndices)
        return false;

    // Full mode consumes only the 3x3 subdivision vertex/index buffers. When
    // all mapped buffers are already resident, a visibility-set change does
    // not need to regenerate this separate six-vertex UV/index payload. Keep
    // the allocations so another mode can rebuild lazily without reallocating.
    if (!buildPayload) {
        g_vdp1BaseTexturedPayloadValid = false;
        return true;
    }

    static const int triCorners[6] = {0, 1, 2, 0, 2, 3};
    const std::uint64_t buildStartUs = sceKernelGetProcessTimeWide();

    for (unsigned int p = 0; p < model.polygonCount; ++p) {
        const auto& record = model.polygons[p];
        const std::uint16_t textureIndex =
            model.polygonTextureIndices[p];
        if (textureIndex >= model.textureCount)
            return false;

        const auto& texture =
            model.textures[textureIndex];

        const float u0 = 0.5f / static_cast<float>(texture.width);
        const float v0 = 0.5f / static_cast<float>(texture.height);
        const float u1 =
            (static_cast<float>(texture.width) - 0.5f) /
            static_cast<float>(texture.width);
        const float v1 =
            (static_cast<float>(texture.height) - 0.5f) /
            static_cast<float>(texture.height);

        const float uv[4][2] = {
            {u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}
        };

        int order[4] = {0, 1, 2, 3};
        switch (record.textureFlip() & 3u) {
            case 1:
                order[0] = 1; order[1] = 0;
                order[2] = 3; order[3] = 2;
                break;
            case 2:
                order[0] = 3; order[1] = 2;
                order[2] = 1; order[3] = 0;
                break;
            case 3:
                order[0] = 2; order[1] = 3;
                order[2] = 0; order[3] = 1;
                break;
            default:
                break;
        }

        for (unsigned int k = 0; k < 6; ++k) {
            const unsigned int vertexIndex = p * 6u + k;
            const auto& source =
                model.vertices[vertexIndex];
            const int corner = order[triCorners[k]];

            g_vdp1TextureVertices[vertexIndex] = {
                source.x, source.y, source.z,
                uv[corner][0], uv[corner][1]
            };

            auto& gouraudVertex =
                g_vdp1GouraudVertices[vertexIndex];
            gouraudVertex = {};
            gouraudVertex.x = source.x;
            gouraudVertex.y = source.y;
            gouraudVertex.z = source.z;
            gouraudVertex.u = uv[corner][0];
            gouraudVertex.v = uv[corner][1];
        }
    }

    // Build identical per-texture batches in O(polygons + textures). The old
    // implementation rescanned every polygon once for every resident texture,
    // which made a field visibility change roughly 900 x 1,000 comparisons
    // before writing the same indices. Counting and prefixing retain original
    // polygon order within each texture batch without the quadratic scan.
    g_vdp1TextureBatches.assign(
        g_vdp1GpuTextures.size(), TextureBatch{});
    for (unsigned int p = 0; p < model.polygonCount; ++p) {
        const std::uint16_t textureIndex = model.polygonTextureIndices[p];
        if (textureIndex >= g_vdp1TextureBatches.size())
            return false;
        g_vdp1TextureBatches[textureIndex].indexCount += 6u;
    }

    unsigned int outIndex = 0u;
    std::vector<unsigned int> writeOffsets(g_vdp1TextureBatches.size());
    for (unsigned int t = 0; t < g_vdp1TextureBatches.size(); ++t) {
        TextureBatch& batch = g_vdp1TextureBatches[t];
        batch.firstIndex = outIndex;
        writeOffsets[t] = outIndex;
        outIndex += batch.indexCount;
    }

    if (outIndex != vertexCount)
        return false;

    for (unsigned int p = 0; p < model.polygonCount; ++p) {
        const std::uint16_t textureIndex = model.polygonTextureIndices[p];
        unsigned int& write = writeOffsets[textureIndex];
        for (unsigned int k = 0; k < 6; ++k)
            g_vdp1TextureIndices[write++] =
                static_cast<std::uint16_t>(p * 6u + k);
    }


    g_profilePrepareTexturedBuildUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - buildStartUs);
    g_vdp1BaseTexturedPayloadValid = true;
    return true;
}

static void releaseResidentVdp1Model(bool preserveTextures = false)
{
    g_liveTownCanonicalSubdivFull = false;
    g_liveTownRetainedSubdivPolygons = 0;
    auto freeMapped = [](SceUID& uid, void*& ptr) {
        if (uid >= 0) {
            void* mem = nullptr;
            if (sceKernelGetMemBlockBase(uid, &mem) >= 0 && mem)
                sceGxmUnmapMemory(mem);
            sceKernelFreeMemBlock(uid);
        }
        uid = -1;
        ptr = nullptr;
    };

    void* p = g_vdp1Vertices;
    freeMapped(g_vdp1VertexUid, p);
    g_vdp1Vertices = nullptr;

    p = g_vdp1LightingVertices;
    freeMapped(g_vdp1LightingVertexUid, p);
    g_vdp1LightingVertices = nullptr;

    p = g_vdp1Indices;
    freeMapped(g_vdp1IndexUid, p);
    g_vdp1Indices = nullptr;
    g_vdp1VertexCapacity = 0u;
    g_vdp1IndexCapacity = 0u;

    p = g_vdp1TextureVertices;
    freeMapped(g_vdp1TextureVertexUid, p);
    g_vdp1TextureVertices = nullptr;

    p = g_vdp1GouraudVertices;
    freeMapped(g_vdp1GouraudVertexUid, p);
    g_vdp1GouraudVertices = nullptr;

    p = g_vdp1TextureIndices;
    freeMapped(g_vdp1TextureIndexUid, p);
    g_vdp1TextureIndices = nullptr;
    g_vdp1TextureVertexCapacity = 0u;
    g_vdp1TextureIndexCapacity = 0u;

    p = g_vdp1SubdivVertices;
    freeMapped(g_vdp1SubdivVertexUid, p);
    g_vdp1SubdivVertices = nullptr;

    p = g_vdp1SubdivIndices;
    freeMapped(g_vdp1SubdivIndexUid, p);
    g_vdp1SubdivIndices = nullptr;
    g_vdp1SubdivVertexCapacity = 0u;
    g_vdp1SubdivIndexCapacity = 0u;
    g_vdp1SubdivQuadIndices.clear();
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
    g_splitMirrorsReady=false;
#endif
    g_sceneSubdivShadeStates.clear();
#if LAGI_FIELD_SUBDIV_CACHE
    g_fieldSubdivPositionSlots.clear();
#if LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
    g_nativeDynamicSubdivSlots.clear();
#endif
#endif

    p = g_vdp1SubdivWireVertices;
    freeMapped(g_vdp1SubdivWireVertexUid, p);
    g_vdp1SubdivWireVertices = nullptr;

    p = g_vdp1SubdivWireIndices;
    freeMapped(g_vdp1SubdivWireIndexUid, p);
    g_vdp1SubdivWireIndices = nullptr;
    g_vdp1SubdivWireVertexCapacity = 0u;
    g_vdp1SubdivWireIndexCapacity = 0u;

    if (!preserveTextures)
        freeVdp1Textures();
    g_vdp1TextureBatches.clear();
    g_vdp1TexturedReady = false;
    g_vdp1BaseTexturedPayloadValid = false;
    g_residentVdp1Model = ResidentVdp1Model::None;
}

bool prepare_vdp1_model(
    const Vdp1ModelSource& model,
    bool preserveResidentTextures,
    bool deferBaseTexturedPayload)
{
#if LAGI_FIELD_SUBDIV_CACHE
    g_liveTownPreparedUvPolygons = 0;
#endif
    if (!g_gxmInitialized || !g_probeContext || !model.valid())
        return false;

    // Field visibility changes alter the flattened geometry frequently.
    // Reuse the already-uploaded texture set when it is still byte-for-byte
    // valid; only geometry buffers/topology need to be rebuilt in that case.
    const bool reuseTextures =
        preserveResidentTextures &&
        !g_vdp1TextureDataDirty &&
        model.texturesValid() &&
        !g_vdp1GpuTextures.empty() &&
        g_vdp1GpuTextures.size() == model.textureCount;

    // Live field material discovery appends to the decoded texture table.
    // Growth must upload only the suffix, rather than freeing/reuploading
    // hundreds of unchanged textures. Invalidations refresh retained content;
    // compatible mappings can survive even when their pixels are dirty.
    bool preserveTexturePrefix = preserveResidentTextures &&
        g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
        model.texturesValid() &&
        !g_vdp1GpuTextures.empty() &&
        g_vdp1GpuTextures.size() <= model.textureCount;
#if LAGI_FIELD_TEXTURE_DECOUPLE
    if(preserveTexturePrefix && reuseTextures && g_sceneGameMode==3u) {
#if LAGI_FIELD_CACHE_TRACE
        ++g_fieldPrepareFrame.prefixSkipped;
#endif
    } else
#endif
    if (preserveTexturePrefix) {
        for (std::size_t t = 0; t < g_vdp1GpuTextures.size(); ++t) {
            const auto& gpu = g_vdp1GpuTextures[t];
            const auto& source = model.textures[t];
            if (gpu.width != source.width || gpu.height != source.height ||
                gpu.cmdPmod != source.cmdPmod || gpu.cmdColr != source.cmdColr ||
                gpu.cmdSrca != source.cmdSrca || gpu.cmdSize != source.cmdSize) {
                preserveTexturePrefix = false;
                break;
            }
        }
    }

    if (model.vertexCount > 65535u)
        return false;

    const unsigned int vertexCount =
        static_cast<unsigned int>(model.vertexCount);
    const unsigned int vertexBytes =
        vertexCount * sizeof(azel::DebugColorVertex);
    // Filled geometry needs six indices per source quad. The Wires diagnostic
    // follows the original Saturn quad perimeter directly, which needs four
    // independent line segments (eight indices) per quad.
    const std::size_t wireIndexCount = model.polygonCount * 8u;
    const std::size_t genericIndexCount =
        std::max<std::size_t>(model.vertexCount, wireIndexCount);
    const std::size_t subdivWireVertexCount = model.polygonCount * 4u;
    const std::size_t subdivVertexCount = model.polygonCount * 9u;
    const std::size_t subdivIndexCount = model.polygonCount * 24u;
    const bool wireBuffersRequired =
        subdivWireVertexCount && subdivWireVertexCount <= 65535u;
    const bool subdivBuffersRequired =
        model.texturesValid() && subdivVertexCount &&
        subdivVertexCount <= 65535u && subdivIndexCount <= 65535u;

    // Reserve the bounded native-scene subdivision capacity at first use.
    // A flight-only 2048-quad reservation forced every mapped geometry stream
    // to be released/reallocated as soon as a larger combat formation arrived.
    // The existing 16-bit index-count ceiling is only 2730 quads. Reserve that
    // same ceiling for every native scene; retain exact active counts below.
    const bool reserveSceneCapacity = preserveResidentTextures &&
        lagi::native_scene_mode(g_sceneGameMode) && subdivBuffersRequired;
    const std::size_t allocationPolygons = reserveSceneCapacity
        ? 65535u / 24u
        : model.polygonCount;
    const unsigned int allocationVertices = reserveSceneCapacity
        ? std::max(vertexCount, static_cast<unsigned int>(allocationPolygons * 6u))
        : vertexCount;
    const std::size_t allocationIndices = reserveSceneCapacity
        ? std::max(genericIndexCount, allocationPolygons * 8u)
        : genericIndexCount;

    // The live field mesh remains a temporary flattened resource, but a
    // visibility change should not churn mapped GXM buffers when the new set
    // fits the capacity already resident. This is independent of texture
    // residency: a CRAM/VDP1 texture invalidation can refresh textures while
    // retaining compatible geometry allocations.
    // Require the reservation itself at flight entry, not just today's active
    // count. Otherwise smaller inherited town buffers postpone this allocation
    // until a growing field cell first exceeds their capacity mid-traversal.
    const bool reuseGeometry =
        preserveResidentTextures &&
        g_vdp1Vertices && g_vdp1LightingVertices && g_vdp1Indices &&
        g_vdp1VertexCapacity >= allocationVertices &&
        g_vdp1IndexCapacity >= allocationIndices &&
        (!model.texturesValid() ||
            (g_vdp1TextureVertices && g_vdp1GouraudVertices &&
             g_vdp1TextureIndices &&
             g_vdp1TextureVertexCapacity >= allocationVertices &&
             g_vdp1TextureIndexCapacity >= allocationVertices)) &&
        (!wireBuffersRequired ||
            (g_vdp1SubdivWireVertices && g_vdp1SubdivWireIndices &&
             g_vdp1SubdivWireVertexCapacity >= allocationPolygons * 4u &&
             g_vdp1SubdivWireIndexCapacity >= allocationPolygons * 4u)) &&
        (!subdivBuffersRequired ||
            (g_vdp1SubdivVertices && g_vdp1SubdivIndices &&
             g_vdp1SubdivVertexCapacity >= allocationPolygons * 9u &&
             g_vdp1SubdivIndexCapacity >= allocationPolygons * 24u));

    g_profilePrepareReleaseUs = 0u;
    g_profilePrepareBaseAllocUs = 0u;
    g_profilePrepareWireUs = 0u;
    g_profilePrepareTextureUploadUs = 0u;
    g_profilePrepareTexturedAllocUs = 0u;
    g_profilePrepareTexturedBuildUs = 0u;
    g_profilePrepareSubdivAllocUs = 0u;
    g_profilePrepareSubdivBuildUs = 0u;
    g_profilePrepareCopyUs = 0u;
    g_profilePrepareReusedTextures = reuseTextures;
    g_profilePrepareReusedGeometry = reuseGeometry;
    const bool skipBaseTexturedPayload =
        deferBaseTexturedPayload && reuseGeometry && subdivBuffersRequired;
    g_profilePrepareSkippedBasePayload = skipBaseTexturedPayload;

    // The viewer still keeps one resident geometry set at a time. Geometry
    // and textures can be retained independently for the field streaming path.
    const std::uint64_t releaseStartUs = sceKernelGetProcessTimeWide();
    if (!reuseGeometry &&
        (g_vdp1Vertices || g_vdp1LightingVertices || g_vdp1Indices ||
        g_vdp1TextureVertices || g_vdp1GouraudVertices ||
        g_vdp1TextureIndices || g_vdp1SubdivVertices ||
        g_vdp1SubdivIndices || g_vdp1SubdivWireVertices ||
        g_vdp1SubdivWireIndices || (!reuseTextures && !g_vdp1GpuTextures.empty())))
        releaseResidentVdp1Model(reuseTextures || preserveTexturePrefix);
    g_profilePrepareReleaseUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - releaseStartUs);

    if (!reuseGeometry) {
        const std::uint64_t baseAllocStartUs = sceKernelGetProcessTimeWide();
        g_vdp1Vertices = static_cast<azel::DebugColorVertex*>(
            probeGpuAlloc(
                allocationVertices * sizeof(azel::DebugColorVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp1VertexUid));
        g_vdp1LightingVertices = static_cast<azel::DebugColorVertex*>(
            probeGpuAlloc(
                allocationVertices * sizeof(azel::DebugColorVertex),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp1LightingVertexUid));
        g_vdp1Indices = static_cast<std::uint16_t*>(
            probeGpuAlloc(
                allocationIndices * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ,
                &g_vdp1IndexUid));
        g_profilePrepareBaseAllocUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - baseAllocStartUs);
        g_vdp1VertexCapacity = allocationVertices;
        g_vdp1IndexCapacity = static_cast<unsigned int>(allocationIndices);
    }

    if (!g_vdp1Vertices ||
        !g_vdp1LightingVertices ||
        !g_vdp1Indices)
        return false;

    // Wires mode overlays the same 2x2 subdivision used by Full mode.
    // Keep this geometry in separate mapped buffers: the perimeter draw may
    // still be in flight when the subdivision overlay is submitted.
    const std::uint64_t wireStartUs = sceKernelGetProcessTimeWide();
    if (wireBuffersRequired && !reuseGeometry) {
        g_vdp1SubdivWireVertexCapacity =
            static_cast<unsigned int>(allocationPolygons * 4u);
        g_vdp1SubdivWireIndexCapacity =
            static_cast<unsigned int>(allocationPolygons * 4u);
        g_vdp1SubdivWireVertices =
            static_cast<azel::DebugColorVertex*>(
                probeGpuAlloc(
                    g_vdp1SubdivWireVertexCapacity *
                        sizeof(azel::DebugColorVertex),
                    SCE_GXM_MEMORY_ATTRIB_READ,
                    &g_vdp1SubdivWireVertexUid));
        g_vdp1SubdivWireIndices =
            static_cast<std::uint16_t*>(
                probeGpuAlloc(
                    g_vdp1SubdivWireIndexCapacity *
                        sizeof(std::uint16_t),
                    SCE_GXM_MEMORY_ATTRIB_READ,
                    &g_vdp1SubdivWireIndexUid));
        if (!g_vdp1SubdivWireVertices || !g_vdp1SubdivWireIndices) {
            g_vdp1SubdivWireVertexCapacity = 0u;
            g_vdp1SubdivWireIndexCapacity = 0u;
        } else {
            for (unsigned int i = 0;
                 i < g_vdp1SubdivWireIndexCapacity; ++i)
                g_vdp1SubdivWireIndices[i] =
                    static_cast<std::uint16_t>(i);
        }
    }
    g_profilePrepareWireUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - wireStartUs);

    if (model.texturesValid()) {
        if (!reuseTextures) {
            const std::uint64_t textureUploadStartUs =
                sceKernelGetProcessTimeWide();
            const unsigned int retainedTextures = preserveTexturePrefix
                ? static_cast<unsigned int>(g_vdp1GpuTextures.size()) : 0u;
            const bool uploaded = uploadVdp1Textures(model, preserveTexturePrefix,
                preserveTexturePrefix && g_vdp1TextureDataDirty);
            g_profilePrepareTextureUploadUs = static_cast<unsigned int>(
                sceKernelGetProcessTimeWide() - textureUploadStartUs);
#if LAGI_FIELD_CACHE_TRACE
            if(g_sceneGameMode==3u) {
                ++g_fieldPrepareFrame.uploadCalls;
                g_fieldPrepareFrame.zeroUploads+=g_nativeTextureUploadCount==0u;
                g_fieldPrepareFrame.uploaded+=g_nativeTextureUploadCount;
                g_fieldPrepareFrame.uploadUs+=g_profilePrepareTextureUploadUs;
            }
#endif
            if (g_sceneGameMode == 3u) {
                logging::writef(
                    "[FieldTextureUpload] retained=%u total=%u uploaded=%u time=%uus ok=%u\n",
                    retainedTextures, static_cast<unsigned int>(g_vdp1GpuTextures.size()),
                    g_nativeTextureUploadCount,
                    g_profilePrepareTextureUploadUs, uploaded);
            }
            if (!uploaded)
                return false;
        }
        if (!buildVdp1TexturedBuffers(
                model,
                reuseGeometry,
                !skipBaseTexturedPayload,
                allocationVertices))
            return false;
        if (!reuseTextures)
            g_vdp1TextureDataDirty = false;
        g_vdp1TexturedReady = true;

        if (subdivBuffersRequired) {
            // Prepare can reuse storage with a different polygon association.
            // Only the previously proven FULL prefix keeps its association.
            const bool retainPositions = reuseGeometry && g_viewMode == 7 &&
                g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
                model.vertices == g_sceneCpuMesh.vertices.data();
            if (!retainPositions)
                g_liveTownRetainedSubdivPolygons = 0;
            g_sceneSubdivPositionValid.resize(g_liveTownRetainedSubdivPolygons);
#if LAGI_FIELD_SUBDIV_CACHE
            if(!reuseGeometry) {
                g_fieldSubdivPositionSlots.clear();
#if LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
                g_nativeDynamicSubdivSlots.clear();
#endif
            }
#endif
            prepareSubdivShadeStorage(reuseGeometry);
            if (reuseGeometry) {
                // Positions, UVs, and topology are rewritten below into the
                // already-mapped capacity. No allocation is required.
            } else {
                g_vdp1SubdivVertexCapacity =
                    static_cast<unsigned int>(allocationPolygons * 9u);
                g_vdp1SubdivIndexCapacity =
                    static_cast<unsigned int>(allocationPolygons * 24u);
                const std::uint64_t subdivAllocStartUs =
                    sceKernelGetProcessTimeWide();
                g_vdp1SubdivVertices = static_cast<SubdivGouraudVertex*>(
                    probeGpuAlloc(
                        g_vdp1SubdivVertexCapacity *
                            sizeof(SubdivGouraudVertex),
                        SCE_GXM_MEMORY_ATTRIB_READ,
                        &g_vdp1SubdivVertexUid));
                g_vdp1SubdivIndices = static_cast<std::uint16_t*>(
                    probeGpuAlloc(
                        g_vdp1SubdivIndexCapacity * sizeof(std::uint16_t),
                        SCE_GXM_MEMORY_ATTRIB_READ,
                        &g_vdp1SubdivIndexUid));
                g_profilePrepareSubdivAllocUs = static_cast<unsigned int>(
                    sceKernelGetProcessTimeWide() - subdivAllocStartUs);
            }

            if (!g_vdp1SubdivVertices || !g_vdp1SubdivIndices) {
                g_vdp1SubdivVertexCapacity = 0u;
                g_vdp1SubdivIndexCapacity = 0u;
            } else {
                // Cache subdivision UVs, topology and initial positions. On
                // the field capacity-reuse path, Full mode rewrites every
                // dynamic position during submission in this same frame, so
                // prepare only needs to refresh material-dependent UVs and
                // initialize a newly grown topology suffix.
                const std::uint64_t subdivBuildStartUs =
                    sceKernelGetProcessTimeWide();
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
#if NEPTUNE_RESIDENT_GEOMETRY_PROOFS
                // Fresh subdivision storage/association: fail back to exact
                // comparisons until every slot in the interval is stamped.
                if(!reuseGeometry) g_modelGeometryRevisions.invalidate();
#endif
                if (!reuseGeometry) g_splitMirrorsReady=g_splitGeometry && g_splitShade &&
                    g_vdp1SubdivVertexCapacity<=kSplitVertexCount;
                else if(g_vdp1SubdivVertexCapacity>kSplitVertexCount) g_splitMirrorsReady=false;
#endif
                static const unsigned int cornerVertex[4] = {0u, 1u, 2u, 5u};
                constexpr auto& gridTris = neptune::kSubdivisionGridTriangles;
                const std::size_t previousSubdivIndexCount =
                    g_vdp1SubdivQuadIndices.size();
                std::size_t firstUvPolygon = 0;
#if LAGI_FIELD_SUBDIV_CACHE
                // Absolute indices for slot p always use p*9. Keep the
                // initialized suffix through a field shrink/regrow.
                const bool fieldTemplates=g_sceneGameMode==3u && g_viewMode==7;
                const bool liveFullMesh = g_viewMode == 7 &&
                    model.vertices == g_sceneCpuMesh.vertices.data();
                static bool uvPrefixFaulted = false;
                if (!uvPrefixFaulted && liveFullMesh && reuseGeometry && reuseTextures &&
                    preserveTexturePrefix &&
                    g_residentVdp1Model == ResidentVdp1Model::LiveTown) {
                    // The retained CPU prefix has the same commands and
                    // material indices. Reused textures keep their dimensions.
                    // Preserve both initialized and pending UV tags.
                    firstUvPolygon = std::min({g_liveTownRetainedUvPolygons,
                        model.polygonCount, g_sceneSubdivUvStates.size(),
                        previousSubdivIndexCount / neptune::kSubdivisionIndicesPerQuad});
                }
                if (firstUvPolygon && g_profileAppendSample) {
                    LAGI_SUBDIV_COUNT(uvPrefixAudits);
                    for (std::size_t p = 0; p < firstUvPolygon; ++p) {
                        const auto index = model.polygonTextureIndices[p];
                        const auto& tag = g_sceneSubdivUvStates[p];
                        if (index < model.textureCount && tag.width && tag.height &&
                            tag.width == model.textures[index].width &&
                            tag.height == model.textures[index].height &&
                            tag.flip == (model.polygons[p].textureFlip() & 3u))
                            continue;
                        uvPrefixFaulted = true;
                        firstUvPolygon = 0;
                        LAGI_SUBDIV_COUNT(uvPrefixFaults);
                        logging::writef("[NativeStaticUvPrefixFault] frame=%llu polygon=%u\n",
                            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                            static_cast<unsigned>(p));
                        break;
                    }
                }
#if LAGI_FIELD_CACHE_TRACE
                g_fieldSubdivCounters.uvPrefixSkipped += static_cast<unsigned>(firstUvPolygon);
#endif
                if(!fieldTemplates || subdivIndexCount>previousSubdivIndexCount)
                    g_vdp1SubdivQuadIndices.resize(subdivIndexCount);
#else
                g_vdp1SubdivQuadIndices.resize(subdivIndexCount);
#endif
                if (!reuseGeometry)
                    g_sceneSubdivUvStates.clear();
#if LAGI_FIELD_SUBDIV_CACHE
                // Field FULL retains initialized topology through a shrink.
                // The mapped UV bytes in those inactive slots survive too.
                // Keep their exact tags until the storage is replaced.
                if(!fieldTemplates || model.polygonCount>g_sceneSubdivUvStates.size())
#endif
                g_sceneSubdivUvStates.resize(model.polygonCount);

                for (unsigned int p = static_cast<unsigned>(firstUvPolygon);
                     p < static_cast<unsigned int>(model.polygonCount); ++p) {
                    const auto& record = model.polygons[p];
                    const std::uint16_t textureIndex =
                        model.polygonTextureIndices[p];
                    if (textureIndex >= model.textureCount)
                        return false;
                    const auto& texture = model.textures[textureIndex];
                    if (!texture.width || !texture.height)
                        return false;

                    // UVs depend only on dimensions and Saturn texture flip,
                    // not polygon identity, camera, position or light. A field
                    // cell-set change frequently leaves these values unchanged
                    // at a buffer slot. Retain the existing nine UV pairs only
                    // when storage and topology for that slot already exist.
                    auto& uvState = g_sceneSubdivUvStates[p];
                    const unsigned int flip = record.textureFlip() & 3u;
                    if (reuseGeometry &&
                        p * 24u < previousSubdivIndexCount &&
                        uvState.width == texture.width &&
                        uvState.height == texture.height && uvState.flip == flip) {
#if LAGI_FIELD_SUBDIV_CACHE
                        if(fieldTemplates)LAGI_SUBDIV_COUNT(uvSlotHits);
#endif
                        continue;
                    }

#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ && LAGI_FIELD_SUBDIV_CACHE
                    if(fieldTemplates && skipBaseTexturedPayload &&
                        splitSubdivisionPrimary() && p<g_liveTownStaticPolygonCount &&
                        p*24u<previousSubdivIndexCount) {
                        uvState={texture.width,texture.height,flip,true};
                        ++g_modelDeferredUVQuads;
                        continue;
                    }
#endif
                    const auto& a =
                        model.vertices[p * 6u + cornerVertex[0]];
                    const auto& b =
                        model.vertices[p * 6u + cornerVertex[1]];
                    const auto& c =
                        model.vertices[p * 6u + cornerVertex[2]];
                    const auto& d =
                        model.vertices[p * 6u + cornerVertex[3]];

#if LAGI_FIELD_SUBDIV_CACHE
                    // The template is independent of scene, polygon and
                    // texture contents. Consume it before the next lookup.
                    bool hit=false;
                    const auto& grid=g_fieldSubdivUvCache.get(
                        texture.width,texture.height,flip,fillMidpointGrid3x3,hit);
                    const auto& gridU=grid.u;
                    const auto& gridV=grid.v;
                    if(fieldTemplates) {
                        if(hit)LAGI_SUBDIV_COUNT(uvTemplateHits);
                        else LAGI_SUBDIV_COUNT(uvTemplateMisses);
                        LAGI_SUBDIV_COUNT(uvWrites);
                    }
#else
                    float gridU[9], gridV[9];
                    {
                        const float u0 =
                            0.5f / static_cast<float>(texture.width);
                        const float v0 =
                            0.5f / static_cast<float>(texture.height);
                        const float u1 =
                            (static_cast<float>(texture.width) - 0.5f) /
                            static_cast<float>(texture.width);
                        const float v1 =
                            (static_cast<float>(texture.height) - 0.5f) /
                            static_cast<float>(texture.height);
                        const float uv[4][2] = {
                            {u0,v0}, {u1,v0}, {u1,v1}, {u0,v1}
                        };
                        int order[4] = {0,1,2,3};
                        switch (record.textureFlip() & 3u) {
                        case 1:
                            order[0]=1; order[1]=0;
                            order[2]=3; order[3]=2;
                            break;
                        case 2:
                            order[0]=3; order[1]=2;
                            order[2]=1; order[3]=0;
                            break;
                        case 3:
                            order[0]=2; order[1]=3;
                            order[2]=0; order[3]=1;
                            break;
                        default:
                            break;
                        }

                        float cornerUv[4][2];
                        for (unsigned c = 0; c < 4u; ++c) {
                            cornerUv[c][0] = uv[order[c]][0];
                            cornerUv[c][1] = uv[order[c]][1];
                        }

                        fillMidpointGrid3x3(
                            cornerUv[0][0], cornerUv[1][0],
                            cornerUv[2][0], cornerUv[3][0], gridU);
                        fillMidpointGrid3x3(
                            cornerUv[0][1], cornerUv[1][1],
                            cornerUv[2][1], cornerUv[3][1], gridV);

                    }
#endif

                    float gridX[9], gridY[9], gridZ[9];
                    if (!reuseGeometry) {
                        fillMidpointGrid3x3(a.x, b.x, c.x, d.x, gridX);
                        fillMidpointGrid3x3(a.y, b.y, c.y, d.y, gridY);
                        fillMidpointGrid3x3(a.z, b.z, c.z, d.z, gridZ);
                    }

                    const unsigned int baseVertex = p * 9u;
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                    const bool primary=splitSubdivisionPrimary();
                    if(primary) g_splitAvoidedBytes+=9u*(reuseGeometry?8u:32u);
#endif
                    for (unsigned int i = 0; i < 9u; ++i) {
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                        if(!primary) {
#endif
                        auto& dst = g_vdp1SubdivVertices[baseVertex + i];
                        if (!reuseGeometry) {
                            dst.x = gridX[i];
                            dst.y = gridY[i];
                            dst.z = gridZ[i];
                            dst.shadeR = 0.0f;
                            dst.shadeG = 0.0f;
                            dst.shadeB = 0.0f;
                        }
                        dst.u = gridU[i];
                        dst.v = gridV[i];
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                        }
#endif
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
                        if(g_splitMirrorsReady) {
                            auto& geom=g_splitGeometry[baseVertex+i];
                            if(!reuseGeometry) {
                                geom.x=gridX[i]; geom.y=gridY[i]; geom.z=gridZ[i];
                                g_splitShade[baseVertex+i]={0.f,0.f,0.f};
                            }
                            geom.u=gridU[i]; geom.v=gridV[i];
                        }
#endif
                    }
#if NEPTUNE_RESIDENT_GEOMETRY_PROOFS
                    // UV and any initial XYZ writes above share one stamp.
                    if(g_splitMirrorsReady) g_modelGeometryRevisions.wrote(p);
#endif
                    uvState = {texture.width, texture.height, flip};

                    const unsigned int quadIndexBase = p * 24u;
                    if (quadIndexBase >= previousSubdivIndexCount) {
#if LAGI_FIELD_SUBDIV_CACHE
                        if(fieldTemplates)LAGI_SUBDIV_COUNT(topologyQuads);
#endif
                        for (unsigned k = 0; k < 24u; ++k) {
                            g_vdp1SubdivQuadIndices[quadIndexBase + k] =
                                static_cast<std::uint16_t>(
                                    baseVertex + gridTris[k]);
                        }
                    }
                }
                g_profilePrepareSubdivBuildUs = static_cast<unsigned int>(
                    sceKernelGetProcessTimeWide() - subdivBuildStartUs);
#if LAGI_FIELD_SUBDIV_CACHE
                if (liveFullMesh) {
                    g_liveTownPreparedUvPolygons = g_liveTownStaticPolygonCount;
                    if (firstUvPolygon && g_profileAppendSample)
                        logging::writef("[NativeStaticUvPrefix] frame=%llu quads=%u\n",
                            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                            static_cast<unsigned>(firstUvPolygon));
                }
#endif
            }
        }
    } else {
        g_vdp1TexturedReady = false;
        g_vdp1BaseTexturedPayloadValid = false;
    }

    const std::uint64_t copyStartUs = sceKernelGetProcessTimeWide();
    if (reserveSceneCapacity && !reuseGeometry) {
        logging::writef(
            "[FieldGeometryCapacity] active=%u reserved=%u verts=%u "
            "subVerts=%u subIndices=%u\n",
            static_cast<unsigned int>(model.polygonCount),
            static_cast<unsigned int>(allocationPolygons),
            g_vdp1VertexCapacity, g_vdp1SubdivVertexCapacity,
            g_vdp1SubdivIndexCapacity);
    }
    // A retained CPU prefix also retains its mapped base positions when
    // this preparation reuses the same LiveTown geometry allocation.
    const auto retainedVertices = reuseGeometry && g_viewMode==7 &&
        g_residentVdp1Model==ResidentVdp1Model::LiveTown &&
        model.vertices==g_sceneCpuMesh.vertices.data() &&
        model.lightingVertices==model.vertices
        ? std::min(g_liveTownRetainedPrefixVertices,model.vertexCount) : 0u;
    const auto copyBytes=(model.vertexCount-retainedVertices)*sizeof(*model.vertices);
    if(copyBytes) {
        std::memcpy(g_vdp1Vertices+retainedVertices,model.vertices+retainedVertices,copyBytes);
        std::memcpy(g_vdp1LightingVertices+retainedVertices,
            model.lightingVertices+retainedVertices,copyBytes);
    }
    if(retainedVertices && g_profileAppendSample)
        logging::writef("[NativeStaticMappedPrefix] vertices=%u savedBytes=%u\n",
            unsigned(retainedVertices),unsigned(2u*retainedVertices*sizeof(*model.vertices)));
    for (unsigned int i = 0; i < vertexCount; ++i)
        g_vdp1Indices[i] = static_cast<std::uint16_t>(i);
    g_profilePrepareCopyUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - copyStartUs);

    return true;
}

static void applyBasicWingAnimationFrame(unsigned int frameIndex)
{
    if (!g_basicWingCpuMesh.animationValid ||
        g_basicWingCpuMesh.animationFrames.empty())
        return;

    frameIndex %= static_cast<unsigned int>(
        g_basicWingCpuMesh.animationFrames.size());

    const auto& frame =
        g_basicWingCpuMesh.animationFrames[frameIndex];

    if (frame.vertices.size() !=
            g_basicWingCpuMesh.vertices.size() ||
        frame.lightingNormals.size() !=
            g_basicWingCpuMesh.lightingNormals.size())
        return;

    g_basicWingCpuMesh.vertices = frame.vertices;
    g_basicWingCpuMesh.lightingNormals =
        frame.lightingNormals;

    const unsigned int vertexCount =
        static_cast<unsigned int>(frame.vertices.size());

    for (unsigned int i = 0; i < vertexCount; ++i) {
        const auto& src = frame.vertices[i];

        if (g_vdp1Vertices) {
            g_vdp1Vertices[i].x = src.x;
            g_vdp1Vertices[i].y = src.y;
            g_vdp1Vertices[i].z = src.z;
        }

        if (g_vdp1LightingVertices) {
            g_vdp1LightingVertices[i].x = src.x;
            g_vdp1LightingVertices[i].y = src.y;
            g_vdp1LightingVertices[i].z = src.z;
        }

        if (g_vdp1TextureVertices) {
            g_vdp1TextureVertices[i].x = src.x;
            g_vdp1TextureVertices[i].y = src.y;
            g_vdp1TextureVertices[i].z = src.z;
        }

        if (g_vdp1GouraudVertices) {
            g_vdp1GouraudVertices[i].x = src.x;
            g_vdp1GouraudVertices[i].y = src.y;
            g_vdp1GouraudVertices[i].z = src.z;
        }
    }
}

static void advanceBasicWingAnimation()
{
    if (!g_basicWingCpuMesh.animationValid ||
        g_basicWingCpuMesh.animationFrames.empty())
        return;

    // Saturn animation is simulation-frame driven. If a frame takes longer
    // than 1/30 second, retain every pose and let playback slow down.
    const unsigned int frameCount = static_cast<unsigned int>(
        g_basicWingCpuMesh.animationFrames.size());
    g_basicWingAnimationFrame =
        (g_basicWingAnimationFrame + 1u) % frameCount;

    applyBasicWingAnimationFrame(
        g_basicWingAnimationFrame);
}

struct ViewerMat4
{
    float m[16];
};

static ViewerMat4 viewerIdentity()
{
    ViewerMat4 r{};
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

static ViewerMat4 viewerMul(const ViewerMat4& a, const ViewerMat4& b)
{
    ViewerMat4 r{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            for (int k = 0; k < 4; ++k) {
                r.m[row * 4 + col] +=
                    a.m[row * 4 + k] * b.m[k * 4 + col];
            }
        }
    }
    return r;
}

static ViewerMat4 viewerRotationX(float angle)
{
    ViewerMat4 r = viewerIdentity();
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    r.m[5] = c;
    r.m[6] = s;
    r.m[9] = -s;
    r.m[10] = c;
    return r;
}

static ViewerMat4 viewerRotationY(float angle)
{
    ViewerMat4 r = viewerIdentity();
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    r.m[0] = c;
    r.m[2] = -s;
    r.m[8] = s;
    r.m[10] = c;
    return r;
}

static ViewerMat4 viewerTranslation(float x, float y, float z)
{
    ViewerMat4 r = viewerIdentity();
    r.m[12] = x;
    r.m[13] = y;
    r.m[14] = z;
    return r;
}

static void azelProjectionScales(
    float fullFovDegrees,
    unsigned int mode,
    float& outXScale,
    float& outYScale)
{
    constexpr float kPi = 3.14159265358979323846f;

    const float halfFovRadians =
        (fullFovDegrees * 0.5f) * kPi / 180.0f;
    const float cotHalf =
        1.0f / std::tan(halfFovRadians);

    float widthFactor = 352.0f / 320.0f;
    float heightFactor = 224.0f / 240.0f;

    if (mode == 1u) {
        widthFactor = 264.0f / 320.0f;
    } else if (mode == 2u) {
        widthFactor = 264.0f / 320.0f;
        heightFactor = 168.0f / 240.0f;
    }

    // Azel initVDP1Projection():
    //   r0 = (352 / 2) * cot(halfFov)
    //   widthScale  = r0 * widthFactor
    //   heightScale = r0 * heightFactor
    // 3dEngine_flush then normalizes those pixel-space projection scales by
    // half of the 352x224 VDP1 viewport.
    outXScale =
        cotHalf * widthFactor;
    outYScale =
        cotHalf *
        (176.0f / 112.0f) *
        heightFactor;

    // Preserve the accepted wide camera: native projected points use the
    // Saturn 4:3 horizontal scale on Vita, exposing additional world rays at
    // the sides. Live RBG sampling applies its inverse about native X=176.
    outXScale *= lagi::saturnDisplayXScale(kWidth, kHeight);
}

#if LAGI_GROUND_PROJECTION_TRACE
// Compare the original model anchor and the validated lowered glow against
// the same view and raw RBG publication. Never change world vertices here.
static void traceGroundReference(float x,float y,float z,float correction) {
    if(!g_nativeSceneViewValid||!g_sceneRbg0Enabled||
       g_groundProjection.widthPx<=0||g_groundProjection.heightPx<=0)return;
    const unsigned mode=unsigned(g_sceneRbg0.ctrl[0])&3u;
    // This raw reference samples parameter A only. A/B switch-to-B or
    // windowed modes are not interpreted as ground samples.
    if(mode!=0u&&mode!=2u)return;
    static std::uint64_t last=~std::uint64_t(0);
    static unsigned seen=0,budget=64;
    const auto serial=azel_bridge::published_frame_number();
    if(!budget||serial==last)return;
    last=serial;
    ++seen;
    if(seen>8u&&seen%60u!=0u)return;
    --budget;
    float sx,sy;
    azelProjectionScales(g_azelProjectionFovDegrees,0u,sx,sy);
    const float nativeX=float(g_groundProjection.widthPx)/176.f*
        lagi::saturnDisplayXScale(kWidth,kHeight);
    const float nativeY=float(g_groundProjection.heightPx)/112.f;
    const float inverseX=lagi::rbgProjectionInverseXScale(false,kWidth,kHeight);
    logging::writef("[GroundProjection] publication=%llu producer=%u scene=%u RPMD=%u world=(%.7f,%.7f,%.7f) nativePx=(%d,%d) fov=%.5f renderScale=(%.7f,%.7f) nativeScale=(%.7f,%.7f) inverseX=%.7f correctionY=%.7f\n",
        static_cast<unsigned long long>(serial),unsigned(g_groundProjection.producerFrame),
        unsigned(g_sceneGameMode),mode,double(x),double(y),double(z),
        g_groundProjection.widthPx,g_groundProjection.heightPx,
        double(g_azelProjectionFovDegrees),double(sx),double(sy),
        double(nativeX),double(nativeY),double(inverseX),double(correction));
    const unsigned ktctl=unsigned(g_sceneRbg0.ctrl[1]);
    const unsigned ktaof=unsigned(g_sceneRbg0.ctrl[2]);
    const auto sample=[&](const char* kind,float worldY,float scaleX,float scaleY) {
        const auto p=lagi::projectGroundReference(g_nativeSceneViewMatrix,x,worldY,z,scaleX,scaleY);
        const auto dot=lagi::groundReferenceDot(p,inverseX);
        unsigned addr=0;
        bool validA=dot.valid;
        float k=1.f;
        if(validA&&(ktctl&1u)) {
            const auto& fixed=g_sceneRbg0.fixedCoefficientA;
            if(!fixed.valid)validA=false;
            else {
                const unsigned size=(ktctl&2u)?2u:4u;
                const unsigned base=(ktaof&7u)*size*65536u;
                addr=lagi::rbgFixedCoefficientAddress(fixed,base,size,unsigned(dot.y),dot.x);
                const auto value=lagi::decodeRbgCoefficient(g_sceneVdp2Raw,addr,size);
                k=value.scale;
                validA=value.invalid<0.5f;
            }
        }
        const auto map=validA?lagi::groundReferenceMap(g_sceneRbg0.transformA,dot,k):
            lagi::GroundReferenceMap{};
        logging::writef("[GroundReference] publication=%llu kind=%s screen=(%.5f,%.5f) viewZ=%.7f dot=(%d,%d) visible=%u rawA=%u coeffAddr=%05X k=%.7f map=(%.5f,%.5f) rawReferenceOnly=1\n",
            static_cast<unsigned long long>(serial),kind,double(p.x),double(p.y),
            double(p.viewZ),dot.x,dot.y,unsigned(p.visible),unsigned(validA),
            addr,double(k),double(map.x),double(map.y));
    };
    sample("authored-render",y,sx,sy);
    sample("authored-native",y,nativeX,nativeY);
    sample("lowered-baseline",y+correction,sx,sy);
}
#endif

static ViewerMat4 buildAzelProjection(
    float fullFovDegrees,
    unsigned int mode,
    float nearZ,
    float farZ)
{
    float xScale = 1.0f;
    float yScale = 1.0f;
    azelProjectionScales(
        fullFovDegrees,
        mode,
        xScale,
        yScale);

    const float zScale =
        farZ / (farZ - nearZ);

    ViewerMat4 projection{};
    projection.m[0] = xScale;
    projection.m[5] = yScale;
    projection.m[10] = zScale;
    projection.m[11] = 1.0f;
    projection.m[14] = -nearZ * zScale;
    return projection;
}

static ViewerMat4 viewerLookAtLH(
    const float eye[3],
    const float target[3],
    const float upPoint[3])
{
    auto normalize = [](float v[3]) {
        const float lenSq =
            v[0]*v[0] + v[1]*v[1] + v[2]*v[2];
        if (lenSq <= 0.0000001f)
            return;
        const float inv = 1.0f / std::sqrt(lenSq);
        v[0] *= inv; v[1] *= inv; v[2] *= inv;
    };
    auto cross = [](const float a[3], const float b[3], float out[3]) {
        out[0] = a[1]*b[2] - a[2]*b[1];
        out[1] = a[2]*b[0] - a[0]*b[2];
        out[2] = a[0]*b[1] - a[1]*b[0];
    };
    auto dot = [](const float a[3], const float b[3]) {
        return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
    };

    float z[3] = {
        target[0] - eye[0],
        target[1] - eye[1],
        target[2] - eye[2]
    };
    normalize(z);

    float up[3] = {
        upPoint[0] - eye[0],
        upPoint[1] - eye[1],
        upPoint[2] - eye[2]
    };
    normalize(up);

    // Keep the stable left-handed view basis here. Authentic Saturn
    // horizontal presentation is handled in buildAuthenticRoomWvp() by
    // mirroring projection X only. Changing this basis changes view-space
    // handedness and also affects the Azel visibility/LOD path.
    float x[3]{};
    cross(up, z, x);
    normalize(x);

    float y[3]{};
    cross(z, x, y);
    normalize(y);

    ViewerMat4 r = viewerIdentity();
    r.m[0] = x[0]; r.m[4] = x[1]; r.m[8]  = x[2];
    r.m[1] = y[0]; r.m[5] = y[1]; r.m[9]  = y[2];
    r.m[2] = z[0]; r.m[6] = z[1]; r.m[10] = z[2];
    r.m[12] = -dot(x, eye);
    r.m[13] = -dot(y, eye);
    r.m[14] = -dot(z, eye);
    return r;
}



static void transformTownEdgeVertices()
{
    if (!g_edgeIdleCpuReady || !g_townPlayerReady ||
        g_edgeIdleCpuMesh.vertices.empty())
        return;

    constexpr float kPi = 3.14159265358979323846f;
    const float a = g_townPlayerYaw + kPi; // sEdgeTask::Draw adds 180 degrees.
    const float c = std::cos(a);
    const float s = std::sin(a);
    const azel::BasicWingAnimationFrame* currentFrame = nullptr;
    const azel::BasicWingAnimationFrame* previousFrame = nullptr;

    if (g_townEdgeAnimation < g_edgeIdleCpuMesh.edgeAnimationClips.size()) {
        const auto& clip =
            g_edgeIdleCpuMesh.edgeAnimationClips[g_townEdgeAnimation];
        if (clip.valid && !clip.frames.empty())
            currentFrame = &clip.frames[
                g_townEdgeAnimationFrame % clip.frames.size()];
    }
    if (g_townEdgePreviousAnimation <
        g_edgeIdleCpuMesh.edgeAnimationClips.size()) {
        const auto& clip = g_edgeIdleCpuMesh.edgeAnimationClips[
            g_townEdgePreviousAnimation];
        if (clip.valid && !clip.frames.empty())
            previousFrame = &clip.frames[
                g_townEdgePreviousFrame % clip.frames.size()];
    }

    for (std::size_t i = 0; i < g_edgeIdleCpuMesh.vertices.size(); ++i) {
        const azel::DebugColorVertex* current =
            &g_edgeIdleCpuMesh.vertices[i];
        const azel::DebugColorVertex* previous = current;
        if (currentFrame && i < currentFrame->vertices.size())
            current = &currentFrame->vertices[i];
        if (previousFrame && i < previousFrame->vertices.size())
            previous = &previousFrame->vertices[i];
        azel::DebugColorVertex blended = *current;
        const float t = std::clamp(g_townEdgeTransition, 0.0f, 1.0f);
        blended.x = previous->x + (current->x - previous->x) * t;
        blended.y = previous->y + (current->y - previous->y) * t;
        blended.z = previous->z + (current->z - previous->z) * t;
        const auto& src = blended;
        const float x =
            src.x * c + src.z * s +
            g_townPlayerPosition[0];
        const float y =
            src.y + g_townPlayerPosition[1];
        const float z =
            -src.x * s + src.z * c +
            g_townPlayerPosition[2];

        const std::size_t dst = g_edgeFirstVertex + i;
        if (dst >= g_staticRoomCpuMesh.worldVertices.size())
            break;

        auto apply = [x,y,z](azel::DebugColorVertex& v) {
            v.x = x; v.y = y; v.z = z;
        };
        apply(g_staticRoomCpuMesh.worldVertices[dst]);
        apply(g_staticRoomCpuMesh.worldLightingVertices[dst]);
        apply(g_staticRoomCpuMesh.vertices[dst]);
        apply(g_staticRoomCpuMesh.lightingVertices[dst]);

        // If the combined room is resident, push only the moving position
        // fields. Texture coordinates/payload are unchanged.
        if (g_residentVdp1Model == ResidentVdp1Model::StaticRoomDiagnostic) {
            if (g_vdp1Vertices) apply(g_vdp1Vertices[dst]);
            if (g_vdp1LightingVertices) apply(g_vdp1LightingVertices[dst]);
            if (g_vdp1TextureVertices) {
                g_vdp1TextureVertices[dst].x = x;
                g_vdp1TextureVertices[dst].y = y;
                g_vdp1TextureVertices[dst].z = z;
            }
            if (g_vdp1GouraudVertices) {
                g_vdp1GouraudVertices[dst].x = x;
                g_vdp1GouraudVertices[dst].y = y;
                g_vdp1GouraudVertices[dst].z = z;
            }
        }
    }

    const float t = std::clamp(g_townEdgeTransition, 0.0f, 1.0f);
    for (std::size_t p = 0; p < g_edgeIdleCpuMesh.polygons; ++p) {
        const auto* current = p < g_edgeIdleCpuMesh.lightingNormals.size()
            ? &g_edgeIdleCpuMesh.lightingNormals[p] : nullptr;
        const auto* previous = current;
        if (currentFrame && p < currentFrame->lightingNormals.size())
            current = &currentFrame->lightingNormals[p];
        if (previousFrame && p < previousFrame->lightingNormals.size())
            previous = &previousFrame->lightingNormals[p];
        const std::size_t dst = g_edgeFirstPolygon + p;
        if (!current || !previous ||
            dst >= g_staticRoomCpuMesh.polygonRecords.size())
            continue;
        auto& record = g_staticRoomCpuMesh.polygonRecords[dst];
        const unsigned mode = (record.lightingControl >> 8) & 3u;
        const unsigned count = mode == 1u ? 1u : 4u;
        for (unsigned corner = 0; corner < count; ++corner) {
            float x = previous->corner[corner][0] +
                (current->corner[corner][0] - previous->corner[corner][0]) * t;
            float y = previous->corner[corner][1] +
                (current->corner[corner][1] - previous->corner[corner][1]) * t;
            float z = previous->corner[corner][2] +
                (current->corner[corner][2] - previous->corner[corner][2]) * t;
            const float length = std::sqrt(x*x + y*y + z*z);
            if (length > 0.000001f) {
                x /= length; y /= length; z /= length;
            }
            const float worldX = x*c + z*s;
            const float worldZ = -x*s + z*c;
            record.lighting[corner].normal[0] =
                static_cast<std::int16_t>(std::lround(worldX * 4096.0f));
            record.lighting[corner].normal[1] =
                static_cast<std::int16_t>(std::lround(y * 4096.0f));
            record.lighting[corner].normal[2] =
                static_cast<std::int16_t>(std::lround(worldZ * 4096.0f));
        }
    }
}

static bool decodeLiveVdp1Texture(
    const azel::SaturnPolygonRecord& record,
    azel::DecodedMode1Texture& out, const unsigned char* textureMemory)
{
    const unsigned commandType =
        static_cast<unsigned>(record.cmdCtrl) & 0x000Fu;
    const unsigned width = record.textureWidth();
    const unsigned height = record.textureHeight();
    const unsigned mode = record.colorMode();

    out = {};
    out.cmdPmod = record.cmdPmod;
    out.cmdColr = record.cmdColr;
    out.cmdSrca = record.cmdSrca;
    out.cmdSize = record.cmdSize;
    out.nativeDependenciesKnown = true;
    if (lagi::vdp1_half_transparent(record.cmdPmod)) {
        static std::uint64_t reported[32]{};
        static unsigned count=0;
        const auto key=lagi::ui_texture_key(record.cmdPmod,record.cmdColr,record.cmdSrca,record.cmdSize);
        bool found=false;
        for(unsigned i=0;i<count;++i) found |= reported[i]==key;
        if (!found && count<32) {
            reported[count++]=key;
            logging::writef("[NativeColorBlend] type=%u PMOD=%04X COLR=%04X SRCA=%04X SIZE=%04X half=1\n",
                commandType,record.cmdPmod,record.cmdColr,record.cmdSrca,record.cmdSize);
        }
    }

    // VDP1 command type 4 is an untextured polygon. CMDSIZE is therefore
    // legitimately zero; CMDCOLR supplies the flat RGB555 color. Represent
    // it as a 1x1 material so it can stay on the same batched GXM path.
    if (commandType == 4u) {
        if ((record.cmdColr & 0x8000u) == 0u)
            return false;

        out.width = 1u;
        out.height = 1u;
        out.rgba.assign(1u, lagi::vdp1_blend_texel(record.cmdPmod,vdp2Rgb555ToAbgr(record.cmdColr)));
        out.opacityKnown = true;
        out.opaque = !lagi::vdp1_half_transparent(record.cmdPmod) && (out.rgba[0] & 0x80000000u) != 0u;

        static bool loggedSolidPolygon = false;
        if (!loggedSolidPolygon) {
            logging::writef(
                "[SceneRender] native flat polygon "
                "CTRL=%04X PMOD=%04X COLR=%04X\n",
                static_cast<unsigned>(record.cmdCtrl),
                static_cast<unsigned>(record.cmdPmod),
                static_cast<unsigned>(record.cmdColr));
            loggedSolidPolygon = true;
        }
        return true;
    }

    if (!width || !height)
        return false;

    const unsigned textureAddress =
        static_cast<unsigned>(record.cmdSrca) << 3;
    const unsigned textureBytes = mode <= 1u ? width * height / 2u
        : width * height * (mode == 5u ? 2u : 1u);
    if (textureAddress + textureBytes > 0x80000u)
        return false;
    const unsigned char* const src =
        textureMemory ? textureMemory + textureAddress
                      : getVdp1Pointer(0x25C00000u + textureAddress);
    if (!src)
        return false;

    out.width = width;
    out.height = height;
    out.rgba.assign(static_cast<std::size_t>(width) * height, 0u);

    // Unwritten texels remain transparent (including end-code row tails).
    // Count produced texels and combine their alpha bits without rereading
    // the entire image at upload. Each decoder writes a texel at most once.
    std::size_t writtenPixels = 0u;
    std::uint32_t opaqueBits = 0x80000000u;
    auto storePixel = [&](unsigned pixel, std::uint32_t color) {
        out.rgba[pixel] = lagi::vdp1_blend_texel(record.cmdPmod,color);
        opaqueBits &= color;
        ++writtenPixels;
    };
    auto finishDecode = [&]() {
        out.opacityKnown = true;
        out.opaque = !lagi::vdp1_half_transparent(record.cmdPmod) && writtenPixels == out.rgba.size() &&
            (opaqueBits & 0x80000000u) != 0u;
        return true;
    };

    const bool spd = (record.cmdPmod & 0x40u) != 0u;
    const bool endDisabled = (record.cmdPmod & 0x80u) != 0u;
    const bool endMode = (record.cmdPmod & 0x20u) == 0u;

    auto trackCramRead = [&](unsigned byte) {
        const unsigned block = (byte & 0x0fffu) / 32u;
        out.nativeCramDependencies[block / 32u] |= 1u << (block % 32u);
    };
    auto cramColor = [&](unsigned index,bool retainZero=false) -> std::uint32_t {
        const unsigned byte = (index * 2u) & 0x0FFFu;
        trackCramRead(byte);
        const std::uint16_t c = readVdp2Be16(g_textBanks.front().cram, byte);
        return (c || retainZero) ? nativeSpriteMetadata(vdp2Rgb555ToAbgr(c),index) : 0u;
    };

    // A descriptor's palette/LUT is fixed throughout this decode. Resolve
    // each used dot once, rather than repeating endian reads and RGB555
    // conversion for every texel. Keep this local: native invalidation and
    // descriptor lifetime semantics are unchanged, including zero colors.
    std::uint32_t dotColors[256];
    std::uint32_t dotColorValid[8]{};
    auto cachedDotColor = [&](unsigned dot, auto resolveColor) {
        const unsigned word = dot >> 5u;
        const std::uint32_t bit = std::uint32_t(1u) << (dot & 31u);
        if ((dotColorValid[word] & bit) == 0u) {
            dotColors[dot] = resolveColor(dot);
            dotColorValid[word] |= bit;
        }
        return dotColors[dot];
    };

    auto decodeDot4 = [&](auto resolveColor, bool completePaletteAvailable) {
        // Larger 4-bit images amortize sixteen resolves; avoid a validity-bit
        // lookup/branch for every texel. Small images retain lazy resolution.
        const bool eagerPalette = completePaletteAvailable && width * height >= 64u;
        if (eagerPalette) {
            for (unsigned dot = 0u; dot < 16u; ++dot)
                dotColors[dot] = resolveColor(dot);
        }
        unsigned pixel = 0u;
        for (unsigned y = 0; y < height; ++y) {
            unsigned endCount = 0u;
            for (unsigned x = 0; x < width; ++x, ++pixel) {
                if (endMode && endCount >= 2u) {
                    // assign() already zeroed the rest of this row.
                    pixel += width - x;
                    break;
                }
                const std::uint8_t packed =
                    src[(x + y * width) / 2u];
                const unsigned dot =
                    (x & 1u) ? (packed & 0x0Fu) : (packed >> 4);
                if (dot == 0u && !spd)
                    continue;
                if (dot == 0x0Fu && !endDisabled) {
                    ++endCount;
                    continue;
                }
                storePixel(pixel, eagerPalette ? dotColors[dot]
                    : cachedDotColor(dot, resolveColor));
            }
        }
    };

    switch (mode) {
    case 0u: {
        const unsigned bank =
            static_cast<unsigned>(record.cmdColr) & 0xFFF0u;
        decodeDot4([&](unsigned dot) {
            return cramColor(bank | dot);
        }, true);
        return finishDecode();
    }

    case 1u: {
        const unsigned lutAddress =
            static_cast<unsigned>(record.cmdColr) << 3;
        if (textureMemory && lutAddress > 0x80000u - 32u)
            return false;
        const unsigned char* const lut =
            textureMemory ? textureMemory + lutAddress
                          : getVdp1Pointer(0x25C00000u + lutAddress);
        if (!lut)
            return false;

        decodeDot4([&](unsigned dot) {
            const std::uint16_t entry =
                static_cast<std::uint16_t>(
                    (static_cast<unsigned>(lut[dot * 2u]) << 8) |
                    static_cast<unsigned>(lut[dot * 2u + 1u]));
            if (entry & 0x8000u)
                return vdp2Rgb555ToAbgr(entry);
            return entry ? cramColor(entry) : 0u;
        }, lutAddress <= 0x80000u - 32u);
        return finishDecode();
    }

    case 2u:
    case 3u:
    case 4u: {
        const unsigned mask = mode == 2u ? 0x3Fu : mode == 3u ? 0x7Fu : 0xFFu;
        const unsigned bank = record.cmdColr & (0xFFFFu & ~mask);
        for (unsigned y = 0; y < height; ++y) {
            unsigned endCount = 0u;
            for (unsigned x = 0; x < width; ++x) {
                if (endMode && endCount >= 2u) break;
                const unsigned p = y * width + x;
                const unsigned rawDot = src[p];
                if (rawDot == 0xFFu && !endDisabled) {
                    ++endCount;
                    continue;
                }
                const unsigned dot = rawDot & mask;
                if (!dot && !spd) continue;
                storePixel(p, cachedDotColor(dot, [&](unsigned value) {
                    return cramColor(bank | value,true);
                }));
            }
        }
        return finishDecode();
    }

    case 5u: {
        for (unsigned y = 0; y < height; ++y) {
            unsigned endCount = 0u;
            for (unsigned x = 0; x < width; ++x) {
                if (endMode && endCount >= 2u) break;
                const unsigned p = y * width + x;
                const std::uint16_t color =
                    static_cast<std::uint16_t>(
                        (static_cast<unsigned>(src[p * 2u]) << 8) |
                        static_cast<unsigned>(src[p * 2u + 1u]));
                if (color == 0x7FFFu && !endDisabled) {
                    ++endCount;
                    continue;
                }
                if (!(color & 0x8000u) && !spd) continue;
                storePixel(p, vdp2Rgb555ToAbgr(color));
            }
        }
        return finishDecode();
    }

    default:
        return false;
    }
}

static std::uint16_t liveTownTextureIndex(
    const azel::SaturnPolygonRecord& record,
    const unsigned char* textureMemory = nullptr)
{
    const auto descriptorKey = [](unsigned pmod, unsigned colr,
                                  unsigned srca, unsigned size) {
        return (static_cast<std::uint64_t>(pmod & 0xFFFFu) << 48) |
               (static_cast<std::uint64_t>(colr & 0xFFFFu) << 32) |
               (static_cast<std::uint64_t>(srca & 0xFFFFu) << 16) |
               static_cast<std::uint64_t>(size & 0xFFFFu);
    };
    const std::uint64_t key = descriptorKey(
        record.cmdPmod, record.cmdColr, record.cmdSrca, record.cmdSize);
    const bool indexedScene = lagi::native_scene_mode(g_sceneGameMode);
    if (indexedScene) {
        // Index only appended descriptors. emplace preserves the original
        // linear search's first match if the source contains duplicates.
        if (g_fieldTextureIndices.bucket_count() < 2048u)
            g_fieldTextureIndices.reserve(2048u);
        while (g_fieldTextureIndexedCount <
               g_staticRoomCpuMesh.decodedTextureData.size()) {
            const auto& texture = g_staticRoomCpuMesh.decodedTextureData[
                g_fieldTextureIndexedCount];
            if (g_fieldTextureIndexedCount < 0xFFFFu)
                g_fieldTextureIndices.emplace(
                    descriptorKey(texture.cmdPmod, texture.cmdColr,
                                  texture.cmdSrca, texture.cmdSize),
                    static_cast<std::uint16_t>(g_fieldTextureIndexedCount));
            ++g_fieldTextureIndexedCount;
        }
        const auto found = g_fieldTextureIndices.find(key);
        if (found != g_fieldTextureIndices.end())
            return found->second;
    }
    for (std::size_t i = 0; !indexedScene &&
         i < g_staticRoomCpuMesh.decodedTextureData.size(); ++i) {
        const auto& texture = g_staticRoomCpuMesh.decodedTextureData[i];
        if (record.cmdPmod == texture.cmdPmod &&
            record.cmdColr == texture.cmdColr &&
            record.cmdSrca == texture.cmdSrca &&
            record.cmdSize == texture.cmdSize)
            return static_cast<std::uint16_t>(i);
    }

    // Authentic boot has already populated VDP1 memory. Decode the live
    // descriptor directly from that Saturn address space rather than relying
    // on the historical direct-boot town bundle/overlay registry.
    azel::DecodedMode1Texture decoded{};
    if (decodeLiveVdp1Texture(record, decoded, textureMemory)) {
        const std::size_t next =
            g_staticRoomCpuMesh.decodedTextureData.size();
        if (next < 0xFFFFu) {
            g_staticRoomCpuMesh.decodedTextureData.push_back(
                std::move(decoded));
            g_nativeDecodedTextureGenerations.resize(next + 1u, 0u);
            g_nativeDecodedTextureGenerations[next] = g_nativeTextureGeneration;
            if (indexedScene) {
                g_fieldTextureIndices.emplace(
                    key, static_cast<std::uint16_t>(next));
                g_fieldTextureIndexedCount = next + 1u;
            }
            return static_cast<std::uint16_t>(next);
        }
    }

    static unsigned int unresolvedLogged = 0u;
    if (unresolvedLogged < 16u) {
        platform::logging::writef(
            "[SceneRender] unresolved live material "
            "CTRL=%04X PMOD=%04X COLR=%04X SRCA=%04X SIZE=%04X mode=%u\n",
            static_cast<unsigned>(record.cmdCtrl),
            static_cast<unsigned>(record.cmdPmod),
            static_cast<unsigned>(record.cmdColr),
            static_cast<unsigned>(record.cmdSrca),
            static_cast<unsigned>(record.cmdSize),
            record.colorMode());
        ++unresolvedLogged;
    }
    return 0xFFFFu;
}

static Vdp1ModelSource liveTownVdp1Source()
{
    Vdp1ModelSource source{};
    source.vertices = g_sceneCpuMesh.vertices.data();
    // Live append previously copied every transformed vertex into an identical
    // second array. The lighting source needs the same immutable positions;
    // normals and current Gouraud payload remain in their separate records.
    source.lightingVertices = source.vertices;
    source.vertexCount = g_sceneCpuMesh.vertices.size();
    source.polygons = g_sceneCpuMesh.polygonRecords.data();
    source.gouraud555 = g_sceneCpuMesh.gouraud555.data();
    source.polygonCount = g_sceneCpuMesh.polygonRecords.size();
    source.textures = g_staticRoomCpuMesh.decodedTextureData.data();
    source.textureCount = g_staticRoomCpuMesh.decodedTextureData.size();
    source.polygonTextureIndices =
        g_sceneCpuMesh.polygonTextureIndices.data();
    source.polygonTextureIndexCount =
        g_sceneCpuMesh.polygonTextureIndices.size();
    return source;
}

// Preparation only: registrations do not select visibility or submit geometry.
// Decode at most one new material per frame; all reads use published ownership.
static bool prepareRegisteredNativeMaterial()
{
    if (!lagi::native_scene_mode(g_sceneGameMode) ||
        g_sceneCpuMesh.polygonRecords.empty())
        return false;
    static std::uint64_t revision = 0u, generation = 0u;
    static std::size_t resourceIndex = 0u, polygonIndex = 0u;
    const auto currentRevision = azel_bridge::published_resource_revision();
    if (revision != currentRevision || generation != g_nativeTextureGeneration) {
        revision = currentRevision;
        generation = g_nativeTextureGeneration;
        resourceIndex = polygonIndex = 0u;
    }
    const auto& resources = azel_bridge::published_model_resources();
    const auto startUs = sceKernelGetProcessTimeWide();
    const auto before = g_staticRoomCpuMesh.decodedTextureData.size();
    while (resourceIndex < resources.size()) {
        const auto& resource = resources[resourceIndex];
        // A pending native write requires a newly published snapshot, not a
        // fallback read of mutable native VRAM on this renderer thread.
        if (resource.textureWriteEpoch != azel_bridge::native_texture_write_epoch())
            return false;
        if (!resource.model || !resource.textureMemory ||
            resource.textureMemory->size() != 0x80000u ||
            polygonIndex >= resource.model->polygons.size()) {
            ++resourceIndex;
            polygonIndex = 0u;
            continue;
        }
        liveTownTextureIndex(resource.model->polygons[polygonIndex++],
            resource.textureMemory->data());
        if (resource.textureWriteEpoch != azel_bridge::native_texture_write_epoch()) {
            // Nothing was uploaded yet. Discard an obsolete appended decode.
#if LAGI_FIELD_CRAM_REVERSE_INDEX
            resetCramUsers();
#endif
            g_staticRoomCpuMesh.decodedTextureData.resize(before);
            g_nativeDecodedTextureGenerations.resize(before);
            g_liveTownMaterialCache.clear();
            g_fieldTextureIndices.clear();
            g_fieldTextureIndexedCount = 0u;
            return false;
        }
        if (g_staticRoomCpuMesh.decodedTextureData.size() != before)
            return true;
        if (sceKernelGetProcessTimeWide() - startUs >= 1000u)
            break;
    }
    return false;
}

static const std::vector<std::uint16_t>* resolvedLiveTownMaterialIndices(
    sProcessed3dModel* modelIdentity,
    std::uint64_t modelGeneration,
    const azel_bridge::LiveVdp1Model& model,
    bool* ordinaryOnly=nullptr)
{
    if(ordinaryOnly) *ordinaryOnly=false;
    if (!modelIdentity)
        return nullptr;

    const auto found = g_liveTownMaterialCache.find(modelIdentity);
    if (found != g_liveTownMaterialCache.end() && modelGeneration &&
        found->second.textureIndices.size() == model.polygons.size()) {
        auto& cached = found->second;
        bool same = cached.generation == modelGeneration &&
            (cached.allResolved || cached.textureGeneration == g_nativeTextureGeneration);
        if (!same && cached.generation && cached.allResolved &&
            cached.descriptors.size() == model.polygons.size()) {
            // A new immutable model snapshot can be geometry-only. Prove
            // every ordered material word matches before reusing its binding.
            same = true;
            for (std::size_t i=0; i<model.polygons.size(); ++i) {
                if (cached.descriptors[i] != liveTownMaterialDescriptor(model.polygons[i])) {
                    same = false;
                    break;
                }
            }
        }
        if (same) {
            cached.generation = modelGeneration;
            cached.textureGeneration = g_nativeTextureGeneration;
            if (ordinaryOnly) *ordinaryOnly = cached.ordinaryOnly;
            return &cached.textureIndices;
        }
    }

    const std::uint64_t resolveStartUs = sceKernelGetProcessTimeWide();
    LiveTownResolvedMaterialCache cached{};
    cached.generation = modelGeneration;
    cached.textureGeneration = g_nativeTextureGeneration;
    cached.textureIndices.reserve(model.polygons.size());
    if (modelGeneration) cached.descriptors.reserve(model.polygons.size());
    for (const auto& record : model.polygons) {
        const auto index = liveTownTextureIndex(record);
        cached.textureIndices.push_back(index);
        cached.allResolved = cached.allResolved && index != 0xFFFFu;
        if (modelGeneration) cached.descriptors.push_back(liveTownMaterialDescriptor(record));
        cached.ordinaryOnly=cached.ordinaryOnly && !(record.cmdPmod & 0x0100u) &&
            !lagi::vdp1_half_transparent(record.cmdPmod);
    }
    g_profileObjectMaterialResolveUs += static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - resolveStartUs);
    ++g_profileObjectMaterialCacheMisses;

    // Bound address-keyed retention across native bundle/scene lifetimes.
    // Callers borrow the vector only through the current append; the scene
    // stores indices rather than pointers, so this eviction is safe.
    constexpr std::size_t maxMaterialBindings = 4096u;
    if (found == g_liveTownMaterialCache.end() &&
        g_liveTownMaterialCache.size() >= maxMaterialBindings)
        g_liveTownMaterialCache.clear();
    const auto& stored = g_liveTownMaterialCache.insert_or_assign(
        modelIdentity, std::move(cached)).first->second;
    if (ordinaryOnly) *ordinaryOnly = modelGeneration && stored.ordinaryOnly;
    return &stored.textureIndices;
}

static void transformLiveLightVectorToModelSpace(
    const azel_bridge::SubmissionState& state,
    std::int32_t outVector[3])
{
    if (state.hasNativeModelLight) {
        for (unsigned axis = 0; axis < 3; ++axis)
            outVector[axis] = state.nativeModelLight[axis];
        return;
    }
    // Azel publishes the light vector in camera/world space while each
    // model's stored lighting normals remain in model space. Rotate the light
    // back through the model basis once per submission so cached and freshly
    // rebuilt static geometry use the same dot-product coordinate space.
    for (unsigned axis = 0; axis < 3; ++axis) {
        std::int64_t light = 0;
        light += static_cast<std::int64_t>(
            state.modelMatrix[axis]) * state.lightVector[0];
        light += static_cast<std::int64_t>(
            state.modelMatrix[4u + axis]) * state.lightVector[1];
        light += static_cast<std::int64_t>(
            state.modelMatrix[8u + axis]) * state.lightVector[2];
        outVector[axis] = static_cast<std::int32_t>(light >> 16);
    }
}

static void appendSceneModel(
    const azel_bridge::LiveVdp1Model& model,
    const azel_bridge::SubmissionState& state,
    const std::uint16_t* resolvedTextureIndices = nullptr,
    std::size_t resolvedTextureIndexCount = 0,
    const azel::DebugColorVertex* preparedVertices = nullptr,
    bool resolvedOrdinaryOnly = false,
    std::size_t* vertexCursor = nullptr,
    bool retainVertices = false,
    bool retainRecords = false)
{
    if (!state.hasModelMatrix)
        return;

    // One sampled frame per 120 publications, not per-vertex instrumentation.
    // Sampled totals include clock overhead and must not be treated as free.
    std::uint64_t appendPhaseStart=g_profileAppendSample
        ? sceKernelGetProcessTimeWide():0;
    const auto appendPhase=[&](std::uint64_t& total) {
        if(!g_profileAppendSample)return;
        const auto now=sceKernelGetProcessTimeWide();
        total+=now-appendPhaseStart;appendPhaseStart=now;
    };
    const float invFixed = 1.0f / 65536.0f;
    float m[12]{};
    for (unsigned i = 0; i < 12; ++i)
        m[i] = state.modelMatrix[i] * invFixed;

    float billboardX[3]{}, billboardY[3]{}, billboardZ[3]{};
    if (state.billboard) {
#if LAGI_NATIVE_BILLBOARD_BASIS_REUSE
        // Exact camera operands, independent of actor identity, matrix,
        // local origin, material and lighting. Copy float representations
        // rather than compare approximate camera directions.
        struct BillboardBasisCache {
            std::array<float,9> camera{}, axes{};
            bool valid=false;
        };
        static BillboardBasisCache cached;
        const std::array<float,9> camera={
            g_townCameraPosition[0],g_townCameraPosition[1],g_townCameraPosition[2],
            g_townCameraTarget[0],g_townCameraTarget[1],g_townCameraTarget[2],
            g_townCameraUp[0],g_townCameraUp[1],g_townCameraUp[2]};
        const bool hit=cached.valid &&
            std::memcmp(camera.data(),cached.camera.data(),sizeof(camera))==0;
        if(hit) {
            std::copy_n(cached.axes.data(),3,billboardX);
            std::copy_n(cached.axes.data()+3,3,billboardY);
            std::copy_n(cached.axes.data()+6,3,billboardZ);
        } else {
#endif
        billboardZ[0] = g_townCameraTarget[0] - g_townCameraPosition[0];
        billboardZ[1] = g_townCameraTarget[1] - g_townCameraPosition[1];
        billboardZ[2] = g_townCameraTarget[2] - g_townCameraPosition[2];
        const float zl = std::sqrt(
            billboardZ[0]*billboardZ[0] + billboardZ[1]*billboardZ[1] +
            billboardZ[2]*billboardZ[2]);
        if (zl > 0.000001f)
            for (float& v : billboardZ) v /= zl;
        float up[3] = {
            g_townCameraUp[0] - g_townCameraPosition[0],
            g_townCameraUp[1] - g_townCameraPosition[1],
            g_townCameraUp[2] - g_townCameraPosition[2]};
        const float ul = std::sqrt(up[0]*up[0] + up[1]*up[1] + up[2]*up[2]);
        if (ul > 0.000001f)
            for (float& v : up) v /= ul;
        billboardX[0] = up[1]*billboardZ[2] - up[2]*billboardZ[1];
        billboardX[1] = up[2]*billboardZ[0] - up[0]*billboardZ[2];
        billboardX[2] = up[0]*billboardZ[1] - up[1]*billboardZ[0];
        const float xl = std::sqrt(
            billboardX[0]*billboardX[0] + billboardX[1]*billboardX[1] +
            billboardX[2]*billboardX[2]);
        if (xl > 0.000001f)
            for (float& v : billboardX) v /= xl;
        billboardY[0] = billboardZ[1]*billboardX[2] - billboardZ[2]*billboardX[1];
        billboardY[1] = billboardZ[2]*billboardX[0] - billboardZ[0]*billboardX[2];
        billboardY[2] = billboardZ[0]*billboardX[1] - billboardZ[1]*billboardX[0];
#if LAGI_NATIVE_BILLBOARD_BASIS_REUSE
            cached.camera=camera;
            std::copy_n(billboardX,3,cached.axes.data());
            std::copy_n(billboardY,3,cached.axes.data()+3);
            std::copy_n(billboardZ,3,cached.axes.data()+6);
            cached.valid=true;
        }
#endif
    }

    auto& vertices = g_sceneCpuMesh.vertices;
    const std::size_t vertexBase = vertexCursor ? *vertexCursor : vertices.size();
    const bool overwriteVertices = vertexBase < vertices.size();
    auto& records = g_sceneCpuMesh.polygonRecords;
    // Static assembly can keep older record objects alive beyond its write
    // cursor. Material indices still grow only with the current model list.
    const std::size_t polygonBase = vertexCursor
        ? g_sceneCpuMesh.polygonTextureIndices.size() : records.size();
    appendPhase(g_profileAppendSetupUs);
    // Append final transformed vertices, without value-initializing every
    // attribute first. Retain geometric capacity growth for new high-water
    // marks; reserving the exact size per actor would repeatedly reallocate.
    const std::size_t neededVertices=vertexBase+model.vertices.size();
    if(neededVertices>vertices.capacity())
        vertices.reserve(std::max(neededVertices, vertices.capacity()*2u));
    if (overwriteVertices && neededVertices > vertices.size())
        vertices.resize(neededVertices);
    if (!retainRecords) {
        const auto existing = std::min(model.polygons.size(), records.size()-polygonBase);
        if (existing)
            std::copy_n(model.polygons.begin(), existing, records.begin()+polygonBase);
        if (existing < model.polygons.size())
            records.insert(records.end(), model.polygons.begin()+existing, model.polygons.end());
    }
    // Apply sparse frame-owned material updates to the final descriptors,
    // never the cached model. Existing Gouraud payload/GXM draw does the rest:
    // no extra draw pass, texture upload, mesh adaptation or GPU synchronization.
    const auto& animated=azel_bridge::published_animated_colors();
    if(state.animatedColorStart<=animated.size() &&
       state.animatedColorCount<=animated.size()-state.animatedColorStart) {
        for(std::size_t i=0;i<state.animatedColorCount;++i) {
            const auto& color=animated[state.animatedColorStart+i];
            if(color.polygon<model.polygons.size())
                lagi::applyNativeAnimatedColor(
                    g_sceneCpuMesh.polygonRecords[polygonBase+color.polygon],color);
        }
    }
    g_sceneCpuMesh.polygonTextureIndices.resize(
        polygonBase + model.polygons.size());
    g_sceneCpuMesh.gouraud555.resize(
        polygonBase + model.polygons.size());
    appendPhase(g_profileAppendStorageUs);

    float projectionOffset[3]{};
    if (g_nativeSceneViewValid &&
        (state.localCoordinatesX != 176 || state.localCoordinatesY != 112)) {
        float projectionX, projectionY;
        azelProjectionScales(g_azelProjectionFovDegrees, 0u, projectionX, projectionY);
        const float canvasWidth = (4.0f / 3.0f) /
            (static_cast<float>(kWidth) / static_cast<float>(kHeight));
        lagi::nativeProjectionOffset(state.localCoordinatesX,
            state.localCoordinatesY, canvasWidth, projectionX, projectionY,
            g_nativeSceneViewMatrix, projectionOffset);
    }
    const bool shiftedProjection = projectionOffset[0] != 0 ||
        projectionOffset[1] != 0 || projectionOffset[2] != 0;

    // The two authored six-quad Camp circles sit 0.01514 world units
    // above the VDP2 floor in the native model transform. The hardware
    // comparison established that moving them down by this amount aligns
    // their footprint. Apply it once at the world-vertex boundary, not via
    // the camera, global depth policy or the VDP2 compositor.
    // All other Saturn submissions preserve their authored coordinates.
    bool campFloorCircle = false;
    if((g_sceneGameMode==1u || g_sceneGameMode==2u) &&
       model.polygons.size()==6u && model.vertices.size()==36u &&
       state.hasModelMatrix && !state.billboard) {
        campFloorCircle = true;
        for(const auto& polygon:model.polygons)
            if(polygon.cmdColr!=0x2100u ||
               (polygon.cmdPmod!=0x0480u && polygon.cmdPmod!=0x0440u)) {
                campFloorCircle=false;
                break;
            }
        if(campFloorCircle)
            for(const auto& vertex:model.vertices)
                if(vertex.y!=0.0f) {
                    campFloorCircle=false;
                    break;
                }
    }
    // Lower the Camp circles below character shadows. RBG0 is composed
    // independently of the world depth buffer.
    const auto groundPolicy=lagi::nativeGroundEffectPolicy(campFloorCircle,
        LAGI_GROUND_EFFECT_DEPTH_BIAS!=0,
        g_nativeSceneViewValid && state.localCoordinatesX==176 && state.localCoordinatesY==112,
        m[4],m[6],m[7]);
    const float kCampCircleFloorHeightCorrection=groundPolicy.correction;
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
    g_groundEffectBiasPolygons.resize(polygonBase+model.polygons.size());
    std::fill(g_groundEffectBiasPolygons.begin()+polygonBase,
        g_groundEffectBiasPolygons.end(),std::uint8_t(groundPolicy.depthBias));
#endif
#if LAGI_GROUND_PROJECTION_TRACE
    // Existing diagnostic material signature selects a reference anchor,
    // not a new rendering rule. Local-coordinate shifts need a separate
    // reference; do not silently compare those with a centered projection.
    if(campFloorCircle && state.localCoordinatesX==176 && state.localCoordinatesY==112)
        traceGroundReference(m[3],m[7],m[11],kCampCircleFloorHeightCorrection);
#endif

    const auto transformVertex = [&](const azel::DebugColorVertex& source) {
        azel::DebugColorVertex v = source;
        if (state.billboard) {
            v.x = m[3] + source.x*billboardX[0] + source.y*billboardY[0] +
                source.z*billboardZ[0];
            v.y = m[7] + source.x*billboardX[1] + source.y*billboardY[1] +
                source.z*billboardZ[1];
            v.z = m[11] + source.x*billboardX[2] + source.y*billboardY[2] +
                source.z*billboardZ[2];
        } else {
            v.x = source.x*m[0] + source.y*m[1] + source.z*m[2] + m[3];
            v.y = source.x*m[4] + source.y*m[5] + source.z*m[6] + m[7];
            v.z = source.x*m[8] + source.y*m[9] + source.z*m[10] + m[11];
        }
        if(campFloorCircle)
            v.y += kCampCircleFloorHeightCorrection;
        if (shiftedProjection) {
            const float viewZ = v.x*g_nativeSceneViewMatrix[8] +
                v.y*g_nativeSceneViewMatrix[9] +
                v.z*g_nativeSceneViewMatrix[10] + g_nativeSceneViewMatrix[11];
            v.x += projectionOffset[0]*viewZ;
            v.y += projectionOffset[1]*viewZ;
            v.z += projectionOffset[2]*viewZ;
        }
        return v;
    };

    // LiveVdp1Model expands each Saturn quad as A,B,C / A,C,D. Transform
    // only the four unique source corners, then duplicate A and C into the
    // triangulated slots. This preserves the exact flattened layout consumed
    // by every existing Neptune path while avoiding two redundant matrix
    // transforms per quad. Keep a defensive generic fallback for any future
    // adapter that does not use the canonical six-vertices-per-quad layout.
    const auto writeVertices = [&](std::size_t offset, const azel::DebugColorVertex* source,
        std::size_t count) {
        if (overwriteVertices)
            std::copy_n(source, count, vertices.data() + offset);
        else
            vertices.insert(vertices.end(), source, source + count);
    };
    if (retainVertices) {
        // Same versioned placement, same offsets, and no preceding write
        // crossed this extent. The old canonical bytes are already in place.
    } else if (preparedVertices) {
        // Cached payload was generated by this exact append path for the
        // same native variant and world matrix. All face colors are retained.
        // Polygon descriptors and current lighting are still built below.
        writeVertices(vertexBase, preparedVertices, model.vertices.size());
    } else if (model.vertices.size() == model.polygons.size() * 6u) {
        const bool hasPositionSources=model.positionSources.size()==model.vertices.size();
        for (std::size_t p = 0; p < model.polygons.size(); ++p) {
            const std::size_t srcBase = p * 6u;
            const auto corner=[&](unsigned k) {
                const auto& source=model.vertices[srcBase+k];
                const auto prior=hasPositionSources?model.positionSources[srcBase+k]:srcBase;
                // Earlier quads are already appended with this submission's
                // matrix, billboard basis and projection offset. Never reuse
                // across submissions or frames, or copy a prior face's color.
                if(prior<srcBase) {
                    auto v=source;
                    const auto& position=g_sceneCpuMesh.vertices[vertexBase+prior];
                    v.x=position.x;v.y=position.y;v.z=position.z;
                    return v;
                }
                return transformVertex(source);
            };
            const auto a = corner(0u);
            const auto b = corner(1u);
            const auto c = corner(2u);
            const auto d = corner(5u);

            const azel::DebugColorVertex quad[6]={a,b,c,a,c,d};
            writeVertices(vertexBase + srcBase, quad, 6u);
        }
    } else {
        for (std::size_t i = 0; i < model.vertices.size(); ++i) {
            const auto v = transformVertex(model.vertices[i]);
            if (overwriteVertices)
                vertices[vertexBase + i] = v;
            else
                vertices.push_back(v);
        }
    }
    if (vertexCursor)
        *vertexCursor = neededVertices;

    // Match the exact six-polygon, flat authored circle model. Log both
    // source and transformed Y, and decompose the transformed Y into
    // basis and translation contributions. The isolated correction above
    // is now production behavior for this exact model signature.
    static unsigned campCircleVertexAuditBudget=8u;
    if(campCircleVertexAuditBudget && model.polygons.size()==6u &&
       model.vertices.size()==36u && state.hasModelMatrix &&
       g_sceneCpuMesh.vertices.size()>=vertexBase+36u) {
        unsigned materialMatches=0u,flatVertices=0u;
        for(const auto& q:model.polygons)
            materialMatches+=unsigned(q.cmdColr==0x2100u &&
                (q.cmdPmod==0x0480u || q.cmdPmod==0x0440u));
        for(const auto& v:model.vertices)
            flatVertices+=unsigned(v.y==0.0f);
        if(materialMatches==6u && flatVertices==model.vertices.size()) {
            --campCircleVertexAuditBudget;
            const auto& source=model.vertices[0];
            const auto& world=g_sceneCpuMesh.vertices[vertexBase];
            const float linearY=source.x*m[4]+source.y*m[5]+source.z*m[6];
            const float translatedY=linearY+m[7];
            logging::writef(
                "[CampCircleVertex] polygonBase=%u source=(%.8f,%.8f,%.8f) "
                "basisY=(%.8f,%.8f,%.8f) linearY=%.8f "
                "translationY=%.8f predictedY=%.8f finalY=%.8f "
                "projectionShiftY=%.8f billboard=%u\n",
                unsigned(polygonBase),double(source.x),double(source.y),
                double(source.z),double(m[4]),double(m[5]),double(m[6]),
                double(linearY),double(m[7]),double(translatedY),
                double(world.y),double(world.y-translatedY),
                unsigned(state.billboard));
        }
    }
    if(campFloorCircle) {
        static unsigned campCircleFloorCorrectionLogBudget=4u;
        if(campCircleFloorCorrectionLogBudget) {
            --campCircleFloorCorrectionLogBudget;
            logging::writef(
                "[CampCircleFloorFix] polygonBase=%u quads=%u originalY=%.8f correctionY=%.8f finalTranslationY=%.8f scope=recognized-ground-effect depthBias=%u\n",
                unsigned(polygonBase),unsigned(model.polygons.size()),
                double(m[7]),double(kCampCircleFloorHeightCorrection),
                double(m[7]+kCampCircleFloorHeightCorrection),unsigned(groundPolicy.depthBias));
        }
    }

    appendPhase(g_profileAppendTransformUs);
    LivePolygonLightState polygonLight{};
    polygonLight.additionalLight=state.additionalLight;
    polygonLight.additionalPointPerCorner=state.additionalPointPerCorner;
    polygonLight.nativePrimaryPointPerCorner=state.nativePrimaryPointPerCorner;
    std::copy(std::begin(state.additionalPointParams),std::end(state.additionalPointParams),polygonLight.additionalPointParams);
    std::copy(std::begin(state.additionalPointView),std::end(state.additionalPointView),polygonLight.additionalPointView);
    polygonLight.transientLaserLights=state.transientLaserLights;
    polygonLight.transientLaserLightCount=state.transientLaserLightCount;
    polygonLight.transientLaserSources=state.transientLaserSources;
    for(unsigned row=0;row<3;++row)
        for(unsigned col=0;col<3;++col)
            polygonLight.modelBasis[row*3+col]=state.modelMatrix[row*4+col];
    if (state.hasLight) {
        // Match Azel's renderer: rotate the captured camera/world-space light
        // into model space once per submission. This is algebraically the
        // same dot product as rotating every model normal forward, but avoids
        // repeating a matrix transform for every lit polygon corner.
        std::int32_t modelSpaceLight[3]{};
        if (!state.billboard || state.hasNativeModelLight)
            transformLiveLightVectorToModelSpace(state, modelSpaceLight);

        for (unsigned axis = 0; axis < 3; ++axis) {
            if (state.billboard && !state.hasNativeModelLight) {
                const float* basis =
                    axis == 0u ? billboardX :
                    (axis == 1u ? billboardY : billboardZ);
                polygonLight.vector[axis] = static_cast<std::int32_t>(
                    std::lround(
                        basis[0] * state.lightVector[0] +
                        basis[1] * state.lightVector[1] +
                        basis[2] * state.lightVector[2]));
            } else {
                polygonLight.vector[axis] = modelSpaceLight[axis];
            }
            polygonLight.color[axis] = state.lightColor[axis];
            polygonLight.falloff[axis] = state.lightFalloff[axis];
        }
        polygonLight.interpolatedFalloff = state.interpolatedFalloff;
        polygonLight.nativeViewDepthRaw = state.nativeViewDepthRaw;
        polygonLight.hasNativeViewDepth = state.hasNativeViewDepth;
        polygonLight.valid = true;
    }

    // Every polygon in this submission shares the captured model-space light.
    if (!model.polygons.empty()) {
        const auto lightIndex = static_cast<std::uint32_t>(g_liveTownLightStates.size());
        g_liveTownLightStates.push_back(polygonLight);
        g_liveTownPolygonLightIndices.insert(g_liveTownPolygonLightIndices.end(),
            model.polygons.size(),lightIndex);
    }
    appendPhase(g_profileAppendLightUs);
    // Model-local material bindings and command classification survive a
    // flattened slot move. Animated overrides still use the canonical walk.
    if(resolvedOrdinaryOnly && !state.animatedColorCount &&
       resolvedTextureIndices && resolvedTextureIndexCount==model.polygons.size()) {
        std::copy_n(resolvedTextureIndices,resolvedTextureIndexCount,
            g_sceneCpuMesh.polygonTextureIndices.begin()+polygonBase);
        if (!retainRecords) {
            for(std::size_t p=0;p<model.polygons.size();++p)
                records[polygonBase+p].model=static_cast<unsigned int>(polygonBase);
        }
        appendPhase(g_profileAppendBindingUs);
        return;
    }
    std::size_t runStart = 0u;
    std::size_t runCount = 0u;
    for (std::size_t p = 0; p < model.polygons.size(); ++p) {
        auto& record = g_sceneCpuMesh.polygonRecords[polygonBase+p];

        if (lagi::vdp1_half_transparent(record.cmdPmod)) {
            // Color calculation reads the existing destination. Do not let
            // texture bucketing reorder overlapping blended commands.
            if (runCount) {
                g_liveTownMeshRanges.push_back({polygonBase+runStart,runCount});
                runCount=0;
            }
            g_liveTownMeshRanges.push_back({polygonBase+p,1u});
        } else if (record.cmdPmod & 0x0100u) {
            if (runCount == 0u)
                runStart = p;
            ++runCount;
            static unsigned int liveMeshTraceBudget = 48u;
            if (liveMeshTraceBudget != 0u) {
                const std::uint16_t resolvedIndex =
                    resolvedTextureIndices &&
                    p < resolvedTextureIndexCount
                        ? resolvedTextureIndices[p]
                        : 0xFFFFu;
                logging::writef(
                    "[PresentationTrace][LiveMesh] p=%u dynamic=%u billboard=%u "
                    "CTRL=%04X PMOD=%04X COLR=%04X SRCA=%04X SIZE=%04X "
                    "resolved=%u\n",
                    static_cast<unsigned int>(p),
                    state.dynamic ? 1u : 0u,
                    state.billboard ? 1u : 0u,
                    static_cast<unsigned int>(record.cmdCtrl),
                    static_cast<unsigned int>(record.cmdPmod),
                    static_cast<unsigned int>(record.cmdColr),
                    static_cast<unsigned int>(record.cmdSrca),
                    static_cast<unsigned int>(record.cmdSize),
                    static_cast<unsigned int>(resolvedIndex));
                --liveMeshTraceBudget;
            }
        } else if (runCount != 0u) {
            g_liveTownMeshRanges.push_back(
                {polygonBase + runStart, runCount});
            runCount = 0u;
        }
        record.model = static_cast<unsigned int>(polygonBase);
        const std::uint16_t textureIndex =
            resolvedTextureIndices && p < resolvedTextureIndexCount
                ? resolvedTextureIndices[p]
                : liveTownTextureIndex(record);
        g_sceneCpuMesh.polygonTextureIndices[polygonBase + p] =
            textureIndex;
        // resize above already constructed fresh zero Gouraud payloads for
        // the appended range; cached static prefixes are reset separately.
    }

    // Preserve the exact positions of Azel-authored VDP1 color/mesh commands in the
    // flattened live-town stream. Adjacent mesh polygons from the same model
    // are coalesced into ranges during the polygon copy, but no scene/object
    // identity is inferred. Half-transparent polygons remain single-command
    // ranges so texture sorting cannot change their blend order.
    if (runCount != 0u)
        g_liveTownMeshRanges.push_back(
            {polygonBase + runStart, runCount});
    appendPhase(g_profileAppendBindingUs);
}

static void appendLiveTownEdge()
{
    g_liveTownShadowFirstPolygon = 0u;
    g_liveTownShadowPolygonCount = 0u;
    g_liveTownEdgeFirstPolygon = 0u;
    g_liveTownEdgePolygonCount = 0u;

    g_profileEdgeCopyUs = 0u;
    g_profileEdgeAnimUs = 0u;
    g_profileEdgeAppendUs = 0u;
    if (!g_edgeIdleCpuReady || !g_townPlayerReady)
        return;

    const std::uint64_t tCopy = sceKernelGetProcessTimeWide();
    azel_bridge::LiveVdp1Model edge{};
    edge.vertices = g_edgeIdleCpuMesh.vertices;
    edge.lightingVertices = g_edgeIdleCpuMesh.lightingVertices;
    edge.polygons = g_edgeIdleCpuMesh.polygonRecords;
    edge.gouraud555.resize(edge.polygons.size());
    g_profileEdgeCopyUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tCopy);

    const std::uint64_t tAnim = sceKernelGetProcessTimeWide();
    const azel::BasicWingAnimationFrame* current = nullptr;
    const azel::BasicWingAnimationFrame* previous = nullptr;
    if (g_townEdgeAnimation < g_edgeIdleCpuMesh.edgeAnimationClips.size()) {
        const auto& clip = g_edgeIdleCpuMesh.edgeAnimationClips[g_townEdgeAnimation];
        if (clip.valid && !clip.frames.empty())
            current = &clip.frames[g_townEdgeAnimationFrame % clip.frames.size()];
    }
    if (g_townEdgePreviousAnimation < g_edgeIdleCpuMesh.edgeAnimationClips.size()) {
        const auto& clip = g_edgeIdleCpuMesh.edgeAnimationClips[g_townEdgePreviousAnimation];
        if (clip.valid && !clip.frames.empty())
            previous = &clip.frames[g_townEdgePreviousFrame % clip.frames.size()];
    }
    const float blend = std::clamp(g_townEdgeTransition, 0.0f, 1.0f);
    if (current && previous && current->vertices.size() == edge.vertices.size() &&
        previous->vertices.size() == edge.vertices.size()) {
        for (std::size_t i = 0; i < edge.vertices.size(); ++i) {
            edge.vertices[i] = previous->vertices[i];
            edge.vertices[i].x += (current->vertices[i].x - edge.vertices[i].x) * blend;
            edge.vertices[i].y += (current->vertices[i].y - edge.vertices[i].y) * blend;
            edge.vertices[i].z += (current->vertices[i].z - edge.vertices[i].z) * blend;
        }
    } else if (current && current->vertices.size() == edge.vertices.size()) {
        edge.vertices = current->vertices;
    }
    if (current && previous &&
        current->lightingNormals.size() == edge.polygons.size() &&
        previous->lightingNormals.size() == edge.polygons.size()) {
        for (std::size_t p = 0; p < edge.polygons.size(); ++p) {
            auto& record = edge.polygons[p];
            const unsigned mode = (record.lightingControl >> 8) & 3u;
            const unsigned count = mode == 1u ? 1u : record.lightingCount;
            for (unsigned corner = 0; corner < count; ++corner) {
                float normal[3]{};
                for (unsigned axis = 0; axis < 3; ++axis) {
                    const float from = previous->lightingNormals[p].corner[corner][axis];
                    const float to = current->lightingNormals[p].corner[corner][axis];
                    normal[axis] = from + (to - from) * blend;
                }
                const float nl = std::sqrt(
                    normal[0]*normal[0] + normal[1]*normal[1] +
                    normal[2]*normal[2]);
                if (nl > 0.000001f)
                    for (float& v : normal) v /= nl;
                for (unsigned axis = 0; axis < 3; ++axis)
                    record.lighting[corner].normal[axis] =
                        static_cast<std::int16_t>(std::lround(
                            std::clamp(normal[axis], -1.0f, 1.0f) * 4096.0f));
            }
        }
    }

    g_profileEdgeAnimUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tAnim);
    const std::uint64_t tAppend = sceKernelGetProcessTimeWide();

    azel_bridge::SubmissionState state{};
    constexpr float kPi = 3.14159265358979323846f;
    const float a = g_townPlayerYaw + kPi;
    const float c = std::cos(a), s = std::sin(a);
    state.modelMatrix[0] = static_cast<std::int32_t>(std::lround(c * 65536.0f));
    state.modelMatrix[2] = static_cast<std::int32_t>(std::lround(s * 65536.0f));
    state.modelMatrix[5] = 0x10000;
    state.modelMatrix[8] = static_cast<std::int32_t>(std::lround(-s * 65536.0f));
    state.modelMatrix[10] = static_cast<std::int32_t>(std::lround(c * 65536.0f));
    state.modelMatrix[3] = static_cast<std::int32_t>(std::lround(g_townPlayerPosition[0] * 65536.0f));
    state.modelMatrix[7] = static_cast<std::int32_t>(std::lround(g_townPlayerPosition[1] * 65536.0f));
    state.modelMatrix[11] = static_cast<std::int32_t>(std::lround(g_townPlayerPosition[2] * 65536.0f));
    state.hasModelMatrix = true;

    // Edge's VDP1 texture mapping was already resolved when the static room
    // asset set was assembled. Reuse those indices instead of performing a
    // linear search across every decoded room texture for every Edge polygon
    // on every frame.
    const std::uint16_t* edgeTextureIndices = nullptr;
    std::size_t edgeTextureIndexCount = 0;
    if (g_edgeFirstPolygon < g_staticRoomCpuMesh.polygonTextureIndices.size()) {
        edgeTextureIndices =
            g_staticRoomCpuMesh.polygonTextureIndices.data() +
            g_edgeFirstPolygon;
        edgeTextureIndexCount = std::min<std::size_t>(
            edge.polygons.size(),
            g_staticRoomCpuMesh.polygonTextureIndices.size() -
                g_edgeFirstPolygon);
    }

    // Original sEdgeTask::Draw submits the COMMON3 mesh shadow under the
    // exact same Edge transform immediately before the animated actor.
    if (g_edgeShadowCpuReady &&
        !g_edgeShadowTownTextureIndices.empty()) {
        azel_bridge::LiveVdp1Model shadow{};
        shadow.vertices = g_edgeShadowCpuMesh.vertices;
        shadow.lightingVertices = g_edgeShadowCpuMesh.lightingVertices;
        shadow.polygons = g_edgeShadowCpuMesh.polygonRecords;
        shadow.gouraud555.resize(shadow.polygons.size());
        azel_bridge::SubmissionState shadowState = state;
        // Keep Azel's original transform. VDP1 mesh visibility is reproduced
        // in the GXM draw state below rather than by moving the geometry.
        g_liveTownShadowFirstPolygon =
            g_sceneCpuMesh.polygonRecords.size();
        appendSceneModel(
            shadow,
            shadowState,
            g_edgeShadowTownTextureIndices.data(),
            g_edgeShadowTownTextureIndices.size());
        g_liveTownShadowPolygonCount =
            g_sceneCpuMesh.polygonRecords.size() -
            g_liveTownShadowFirstPolygon;
    }

    g_liveTownEdgeFirstPolygon =
        g_sceneCpuMesh.polygonRecords.size();
    appendSceneModel(
        edge, state, edgeTextureIndices, edgeTextureIndexCount);
    g_liveTownEdgePolygonCount =
        g_sceneCpuMesh.polygonRecords.size() -
        g_liveTownEdgeFirstPolygon;
    g_profileEdgeAppendUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tAppend);
}

static bool liveTownSubmissionIsDynamic(
    const azel_bridge::RenderSubmission& submission)
{
    if (submission.state.dynamic || submission.state.billboard)
        return true;
#if LAGI_NATIVE_SHADOW_PLANE_ALIGN && LAGI_GROUND_EFFECT_DEPTH_BIAS
    // A corrected shadow is a render-only transform; neither resident
    // model admission nor the static prefix may reuse its authored matrix.
    if (submission.nativeTownShadow)
        return true;
#endif

    LiveTownInstanceKey key{};
    key.model = submission.model;
    key.sceneMode = g_sceneGameMode;
    key.bundleIndex = submission.bundleIndex;
    key.cellIndex = submission.cellIndex;
    key.objectIndex = submission.objectIndex;
    key.modelTableOffset = submission.modelTableOffset;
    return g_liveTownAutoDynamicIdentities.find(key) !=
        g_liveTownAutoDynamicIdentities.end();
}

static void refreshLiveTownStaticLighting(bool freshlyAppended,
    const std::vector<std::size_t>& staticOrders)
{
    std::size_t polygonBase = 0u;
    g_fieldPolygonProbes.clear();
    g_fieldProbeActive = g_sceneGameMode == 3u &&
        g_fieldProbeBudget != 0u && (++g_fieldProbeFrames % 120u == 1u);
    if (g_fieldProbeActive) --g_fieldProbeBudget;
    static unsigned int fieldFalloffCompareBudget = 0u;
    // appendSceneModel already wrote this publication's light state for every
    // static polygon on a complete rebuild. Keep the scan for retained meshes
    // and diagnostic frames, which also populate the polygon probes.
    if (freshlyAppended && !g_fieldProbeActive && !fieldFalloffCompareBudget)
        return;

    // Same index math used by updateLiveTownAzelLighting(), but kept local to
    // this diagnostic so the checkpoint cannot alter rendering.
    const float activeFar =
        g_nativeSceneFarPlane > 0.0f
            ? g_nativeSceneFarPlane
            : (g_staticRoomCpuReady &&
               g_staticRoomCpuMesh.cameraFar > 0.0f
                ? g_staticRoomCpuMesh.cameraFar
                : static_cast<float>(0xF000) / 65536.0f);
    const std::int64_t farRaw = std::max<std::int64_t>(
        1,
        static_cast<std::int64_t>(
            std::llround(activeFar * 65536.0f)));
    const std::int64_t oneOverFar =
        (static_cast<std::int64_t>(0x8000) << 16) / farRaw;
    const std::int64_t oneOverFar256 = oneOverFar << 8;
    const auto diagnosticFalloffIndexFromRaw =
        [&](std::int64_t rawDepth) {
            const std::int64_t viewDepth =
                std::max<std::int64_t>(0, rawDepth) << 8;
            const std::int64_t scaled = std::max<std::int64_t>(
                0, (viewDepth * oneOverFar256) >> 32);
            const int byteOffset =
                (static_cast<int>((scaled << 1) >> 8)) & ~7;
            return std::clamp(byteOffset >> 3, 0, 31);
        };

    const auto& orderedSubmissions = azel_bridge::published_submissions();
    for (const auto order : staticOrders) {
        const auto& submission = orderedSubmissions[order];
        const auto* model = azel_bridge::published_adapted_model(
            static_cast<std::uint32_t>(submission.adaptedModelIndex));

        const std::size_t polygonCount = model->polygons.size();
        if (polygonBase + polygonCount > g_liveTownStaticPolygonCount ||
            polygonBase + polygonCount > g_liveTownPolygonLightIndices.size())
            break;

        if (g_fieldProbeActive && polygonBase + polygonCount <=
                g_sceneCpuMesh.polygonRecords.size()) {
            unsigned int mismatches = 0u;
            unsigned int first = 0u;
            std::uint32_t cachedHash = 2166136261u, sourceHash = cachedHash;
            for (std::size_t p = 0; p < polygonCount; ++p) {
                const auto& cached = g_sceneCpuMesh.polygonRecords[polygonBase + p];
                const auto& source = model->polygons[p];
                const auto ch = fieldRecordHash(cached), sh = fieldRecordHash(source);
                cachedHash = (cachedHash ^ ch) * 16777619u;
                sourceHash = (sourceHash ^ sh) * 16777619u;
                if (ch != sh || cached.model != polygonBase) {
                    if (mismatches == 0u) first = static_cast<unsigned int>(p);
                    ++mismatches;
                }
            }
            // At most eight submissions per sample; prefer the first mismatch
            // within each range, otherwise record a baseline source polygon.
            if (g_fieldPolygonProbes.size() < 8u && polygonCount != 0u) {
                g_fieldPolygonProbes.push_back({polygonBase + first,
                    submission.cellIndex, submission.objectIndex,
                    submission.modelTableOffset, first});
                const auto& c = g_sceneCpuMesh.polygonRecords[polygonBase + first];
                const auto& s = model->polygons[first];
                unsigned int differences = 0u;
                if (c.lightingControl != s.lightingControl) differences |= 1u;
                if (c.lightingCount != s.lightingCount) differences |= 2u;
                for (unsigned int corner = 0; corner < 4u; ++corner) {
                    if (c.lighting[corner].hasColor != s.lighting[corner].hasColor)
                        differences |= 16u;
                    for (unsigned int axis = 0; axis < 3u; ++axis) {
                        if (c.lighting[corner].normal[axis] != s.lighting[corner].normal[axis])
                            differences |= 4u;
                        if (c.lighting[corner].color[axis] != s.lighting[corner].color[axis])
                            differences |= 8u;
                    }
                    if (c.indices[corner] != s.indices[corner]) differences |= 32u;
                }
                if (c.model != polygonBase || c.polygonInModel != s.polygonInModel)
                    differences |= 32u;
                if (c.cmdCtrl != s.cmdCtrl || c.cmdPmod != s.cmdPmod ||
                    c.cmdColr != s.cmdColr || c.cmdSrca != s.cmdSrca ||
                    c.cmdSize != s.cmdSize) differences |= 64u;
                logging::writef(
                    "[FieldPolygonCompare] frame=%u rebuilt=%u cell=%u obj=%08X "
                    "model=%08X base=%u count=%u mismatch=%u first=%u "
                    "hash=%08X/%08X diff=%02X control=%04X/%04X count=%u/%u "
                    "association=%u/%u texture=%u\n",
                    g_fieldProbeFrames, g_liveTownStaticRebuilt,
                    submission.cellIndex, submission.objectIndex,
                    submission.modelTableOffset, static_cast<unsigned int>(polygonBase),
                    static_cast<unsigned int>(polygonCount), mismatches, first,
                    cachedHash, sourceHash, differences, c.lightingControl, s.lightingControl,
                    c.lightingCount, s.lightingCount, c.model,
                    static_cast<unsigned int>(polygonBase),
                    g_sceneCpuMesh.polygonTextureIndices[polygonBase + first]);
            }
        }

        LivePolygonLightState light{};
        light.additionalLight=submission.state.additionalLight;
        light.additionalPointPerCorner=submission.state.additionalPointPerCorner;
        light.nativePrimaryPointPerCorner=submission.state.nativePrimaryPointPerCorner;
        std::copy(std::begin(submission.state.additionalPointParams),std::end(submission.state.additionalPointParams),light.additionalPointParams);
        std::copy(std::begin(submission.state.additionalPointView),std::end(submission.state.additionalPointView),light.additionalPointView);
        // Static geometry reuses its polygons across frames. Re-snapshot
        // transient shot lights here just as appendSceneModel() does for
        // dynamic objects, otherwise the cached environment never receives
        // the current laser's position, color, or light count.
        light.transientLaserLights=submission.state.transientLaserLights;
        light.transientLaserSources=submission.state.transientLaserSources;
        light.transientLaserLightCount=submission.state.transientLaserLightCount;
        for(unsigned row=0;row<3;++row)
            for(unsigned col=0;col<3;++col)
                light.modelBasis[row*3+col]=
                    submission.state.modelMatrix[row*4+col];
        if (submission.state.hasLight) {
            // Static geometry keeps model-space normals across cache hits.
            // Refresh the current Azel light in that same model space instead
            // of copying the raw camera/world-space vector onto cached quads.
            transformLiveLightVectorToModelSpace(
                submission.state, light.vector);
            for (unsigned axis = 0; axis < 3; ++axis) {
                light.color[axis] = submission.state.lightColor[axis];
                light.falloff[axis] = submission.state.lightFalloff[axis];
            }
            light.interpolatedFalloff = submission.state.interpolatedFalloff;
            light.nativeViewDepthRaw =
                submission.state.nativeViewDepthRaw;
            light.hasNativeViewDepth =
                submission.state.hasNativeViewDepth;
            light.valid = true;
        }

        if (fieldFalloffCompareBudget != 0u &&
            submission.state.hasNativeViewDepth &&
            g_sceneGameMode == 3u &&
            g_nativeSceneViewValid &&
            polygonBase + polygonCount <=
                g_sceneCpuMesh.polygonRecords.size()) {
            const int objectIndex = diagnosticFalloffIndexFromRaw(
                submission.state.nativeViewDepthRaw);

            int minPolygonIndex = 31;
            int maxPolygonIndex = 0;
            unsigned int differingPolygons = 0u;
            for (std::size_t p = 0; p < polygonCount; ++p) {
                const std::size_t globalPolygon = polygonBase + p;
                if (globalPolygon * 6u >=
                    g_sceneCpuMesh.vertices.size())
                    break;

                const auto& v =
                    g_sceneCpuMesh.vertices[globalPolygon * 6u];
                float viewZ =
                    v.x * g_nativeSceneViewMatrix[8] +
                    v.y * g_nativeSceneViewMatrix[9] +
                    v.z * g_nativeSceneViewMatrix[10] +
                    g_nativeSceneViewMatrix[11];
                const std::int64_t rawDepth =
                    static_cast<std::int64_t>(
                        std::llround(std::fabs(viewZ) * 65536.0f));
                const int polygonIndex =
                    diagnosticFalloffIndexFromRaw(rawDepth);
                minPolygonIndex =
                    std::min(minPolygonIndex, polygonIndex);
                maxPolygonIndex =
                    std::max(maxPolygonIndex, polygonIndex);
                if (polygonIndex != objectIndex)
                    ++differingPolygons;
            }

            logging::writef(
                "[FieldFalloffCompare] cell=%u obj=%08X model=%08X "
                "originRaw=%d objectIdx=%d polyIdx=%d..%d "
                "different=%u/%u\n",
                submission.cellIndex,
                submission.objectIndex,
                submission.modelTableOffset,
                submission.state.nativeViewDepthRaw,
                objectIndex,
                minPolygonIndex,
                maxPolygonIndex,
                differingPolygons,
                static_cast<unsigned int>(polygonCount));
            --fieldFalloffCompareBudget;
        }

        if (polygonCount) {
            const auto lightIndex = g_liveTownPolygonLightIndices[polygonBase];
            if (lightIndex >= g_liveTownLightStates.size()) return;
            g_liveTownLightStates[lightIndex] = light;
        }

        polygonBase += polygonCount;
    }
}

// Shared with submission: do not infer a subdivision route from view mode
// alone. Allocation, shader availability and capacity may require fallback.
static bool liveSubdivisionBuffersReady(const Vdp1ModelSource& model)
{
    return g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
        g_vdp1SubdivVertices && g_vdp1SubdivIndices &&
        g_vdp1SubdivVertexCapacity >= model.polygonCount * 9u &&
        g_vdp1SubdivIndexCapacity >= model.polygonCount * 24u &&
        g_gouraudSubdivVertexProgram;
}

#if NEPTUNE_GEOMETRY_OBSERVE
// Sample the existing adapter without changing resource ownership or draw
// decisions. These are provisional position-payload keys, NOT GPU eligibility.
static void observeNativeSceneGeometry()
{
    const auto start = sceKernelGetProcessTimeWide();
    constexpr std::size_t maxKeys = 1024u;
    std::unordered_set<neptune::GeometryRepresentationKey,
        neptune::GeometryRepresentationKeyHash> keys;
    unsigned total=0, missing=0, unversioned=0, dynamic=0, viewDependent=0;
    unsigned specialShape=0, candidates=0, duplicates=0, overflow=0;
    std::uint64_t uniquePositionBytes=0, uniqueSubdivEstimateBytes=0;
#if NEPTUNE_GEOMETRY_ARENA_PROBE
    std::vector<GeometryEstimate> estimates;
#endif
    for (const auto& submission : azel_bridge::published_submissions()) {
        ++total;
        const auto* model = submission.adaptedModelIndex < 0 ? nullptr :
            azel_bridge::published_adapted_model(
                static_cast<std::uint32_t>(submission.adaptedModelIndex));
        if (!model || model->vertices.empty() || model->polygons.empty()) {
            ++missing; continue;
        }
        const auto resource = azel_bridge::published_geometry_resource(
            static_cast<std::uint32_t>(submission.adaptedModelIndex),
            submission.modelGeneration);
        if (!resource.key.valid()) { ++unversioned; continue; }
        const auto& state = submission.state;
        if (!state.hasModelMatrix || state.billboard ||
            state.localCoordinatesX != 176 || state.localCoordinatesY != 112) {
            ++viewDependent; continue;
        }
        if (liveTownSubmissionIsDynamic(submission) || state.animatedColorCount) {
            ++dynamic; continue;
        }
        // Conservatively exclude the shape class containing the existing
        // game-specific floor correction, regardless of scene mode.
        if (model->polygons.size()==6u && model->vertices.size()==36u) {
            ++specialShape; continue;
        }
        neptune::GeometryRepresentationKey key{};
        // The producer validates the exact published immutable snapshot.
        // Representation eligibility and baked dependencies remain provisional.
        key.source = resource.key;
        key.layout = 1u; // transformed DebugColorVertex payload estimate
        key.coordinateConvention = 1u; // centered native world transform
        key.space = neptune::GeometrySpace::Transformed;
        std::copy_n(state.modelMatrix, 12, key.transform.begin());
        ++candidates;
        if (keys.find(key)!=keys.end()) { ++duplicates; continue; }
        if (keys.size()>=maxKeys) { ++overflow; continue; }
        keys.insert(key);
        const auto positionBytes=std::uint64_t(model->vertices.size()) *
            sizeof(azel::DebugColorVertex);
        uniquePositionBytes += positionBytes;
        // Separate hypothetical subdivision storage estimate; actual UV,
        // shading, indexing and material dependencies are not validated here.
        const auto subdivBytes=std::uint64_t(model->polygons.size()) *
            (9u*sizeof(SubdivGouraudVertex)+24u*sizeof(std::uint16_t));
        uniqueSubdivEstimateBytes += subdivBytes;
#if NEPTUNE_GEOMETRY_ARENA_PROBE
        if (g_geometryArena) estimates.emplace_back(key,positionBytes+subdivBytes);
#endif
    }
    logging::writef("[NeptuneGeometryObserve] frame=%llu mode=%u total=%u "
        "missing=%u unversioned=%u dynamic=%u viewDependent=%u specialShape=%u "
        "candidates=%u unique=%u duplicates=%u overflow=%u "
        "positionBytes=%llu subdivEstimateBytes=%llu sampleUs=%llu provisional=1\n",
        static_cast<unsigned long long>(azel_bridge::published_frame_number()),
        unsigned(g_sceneGameMode),total,missing,unversioned,dynamic,viewDependent,
        specialShape,candidates,unsigned(keys.size()),duplicates,overflow,
        static_cast<unsigned long long>(uniquePositionBytes),
        static_cast<unsigned long long>(uniqueSubdivEstimateBytes),
        static_cast<unsigned long long>(sceKernelGetProcessTimeWide()-start));
#if NEPTUNE_GEOMETRY_ARENA_PROBE
    observeGeometryArena(estimates);
#endif
}
#endif

static bool buildNativeSceneFrame()
{
    const bool previousMappedPrefixValid=g_liveTownMappedStaticPrefixValid;
    g_liveTownMappedStaticPrefixValid=false;
    g_liveTownRetainedPrefixVertices=0;
    g_liveTownRetainedSubdivPolygons=0;
#if LAGI_FIELD_SUBDIV_CACHE
    g_liveTownRetainedUvPolygons=0;
#endif
#if NEPTUNE_GEOMETRY_ARENA_PROBE
    ensureGeometryArena();
#if NEPTUNE_RESIDENT_SUBDIV_INDICES
    ensureResidentSubdivisionTopology();
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
    ensureSplitSubdivisionStreams();
#endif
#endif
#endif
    g_profileFieldStreamLogUs = 0u;
    const std::uint64_t buildStartUs = sceKernelGetProcessTimeWide();
    const unsigned int decodedTexturesBefore =
        static_cast<unsigned int>(
            g_staticRoomCpuMesh.decodedTextureData.size());
    const unsigned int modelCacheMisses =
        azel_bridge::published_model_cache_misses();
    const unsigned int explicitStaticContextsSet =
        azel_bridge::published_explicit_static_contexts_set();
    const unsigned int explicitStaticContextsConsumed =
        azel_bridge::published_explicit_static_contexts_consumed();

    g_profileBuildScanUs = 0u;
    g_profileBuildCacheUs = 0u;
    g_profileBuildEdgeUs = 0u;
    g_profileBuildValidateUs = 0u;
    g_profileTextureRefreshUs = 0u;
    g_profileTextureRefreshCount = 0u;
    g_profileBuildUploadUs = 0u;
    g_profilePrepareReleaseUs = 0u;
    g_profilePrepareBaseAllocUs = 0u;
    g_profilePrepareWireUs = 0u;
    g_profilePrepareTextureUploadUs = 0u;
    g_profilePrepareTexturedAllocUs = 0u;
    g_profilePrepareTexturedBuildUs = 0u;
    g_profilePrepareSubdivAllocUs = 0u;
    g_profilePrepareSubdivBuildUs = 0u;
    g_profilePrepareCopyUs = 0u;
    g_profilePrepareReusedTextures = false;
    g_profilePrepareReusedGeometry = false;
    g_profilePrepareSkippedBasePayload = false;
    g_profileObjectAppendUs = 0u;
    g_profileAppendSample=(azel_bridge::published_frame_number()%120u)==0u;
    g_profileObjectMaterialResolveUs = 0u;
    g_profileObjectMaterialCacheMisses = 0u;
    g_liveTownStaticIdentityHits = 0u;
    g_liveTownStaticIdentityMisses = 0u;

    const std::uint32_t identityResetEpoch =
        g_liveTownStaticIdentityResetEpoch.load(std::memory_order_relaxed);
    if (identityResetEpoch != g_liveTownStaticIdentityAppliedEpoch) {
        g_liveTownCanonicalSubdivFull = false;
        g_liveTownKnownStaticIdentities.clear();
        g_liveTownTransformHistory.clear();
        g_liveTownAutoDynamicIdentities.clear();
        g_liveTownStaticIdentityAppliedEpoch = identityResetEpoch;
#if NEPTUNE_GEOMETRY_PAYLOAD_PROBE
        reportGeometryPayloads();
        clearGeometryPayloads();
#endif
#if LAGI_FIELD_CACHE_TRACE
        g_fieldPrepareWindow={};g_fieldPrepareFrames=0;
#endif
#if LAGI_FIELD_SUBDIV_CACHE
        g_fieldSubdivPositionSlots.clear();
#if LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
        g_nativeDynamicSubdivSlots.clear();
#endif
        g_liveTownPreparedUvPolygons = 0;
#endif
#if LAGI_FIELD_PLACEMENT_CACHE
        g_fieldPlacementCache.clear();
        g_staticPrefixPlacements.clear();
#if LAGI_FIELD_CACHE_TRACE
        g_fieldPlacementWindow={};
#endif
#endif
#if LAGI_FIELD_CACHE_TRACE
        g_fieldCacheHistory.reset();
        g_fieldCacheWindow={};
#endif
    }

    if (g_liveTownKnownStaticIdentities.bucket_count() < 512u)
        g_liveTownKnownStaticIdentities.reserve(512u);
    const std::uint64_t tScan = sceKernelGetProcessTimeWide();
    std::uint64_t staticSignature = 1469598103934665603ull;
    bool hasBillboards = false;
    g_liveTownSubmissionCount = 0u;
    g_liveTownMeshRanges.clear();
    g_sceneSubmissionRanges.clear();
    g_sceneSubmissionPolygonPrefix.reset();
    g_liveTownStaticSubmissionCount = 0u;
    g_liveTownBillboardSubmissionCount = 0u;
    g_liveTownStaticSubmittedPolygons = 0u;
    g_liveTownBillboardSubmittedPolygons = 0u;

    // Promote transform-changing instances to the universal dynamic path.
    // The key deliberately excludes the matrix: the matrix is what we observe
    // for change. Explicit dynamic/billboard submissions already bypass this.
    const auto& orderedSubmissions = azel_bridge::published_submissions();
    for (const auto& submission : orderedSubmissions) {
        if (submission.state.dynamic ||
            submission.state.billboard ||
            submission.adaptedModelIndex < 0 ||
            !submission.state.hasModelMatrix)
            continue;

        LiveTownInstanceKey key{};
        key.model = submission.model;
        key.sceneMode = g_sceneGameMode;
        key.bundleIndex = submission.bundleIndex;
        key.cellIndex = submission.cellIndex;
        key.objectIndex = submission.objectIndex;
        key.modelTableOffset = submission.modelTableOffset;

        auto& history = g_liveTownTransformHistory[key];
        if (history.valid &&
            std::memcmp(
                history.matrix,
                submission.state.modelMatrix,
                sizeof(history.matrix)) != 0) {
            g_liveTownAutoDynamicIdentities.emplace(key);
        }
        std::memcpy(
            history.matrix,
            submission.state.modelMatrix,
            sizeof(history.matrix));
        history.valid = true;
    }

    // Classify only after observing every transform in this publication.
    // Cache order indices for this build, without keeping snapshot borrows.
    static std::vector<std::size_t> staticOrders, dynamicOrders;
    staticOrders.clear();
    dynamicOrders.clear();
    for (std::size_t order = 0; order < orderedSubmissions.size(); ++order) {
        const auto& submission = orderedSubmissions[order];
        if (submission.adaptedModelIndex < 0)
            continue;
        const auto* model = azel_bridge::published_adapted_model(
            static_cast<std::uint32_t>(submission.adaptedModelIndex));
        if (!model) continue;

        const bool dynamic = liveTownSubmissionIsDynamic(submission);
        (dynamic ? dynamicOrders : staticOrders).push_back(order);
        ++g_liveTownSubmissionCount;
        if (submission.state.billboard) {
            ++g_liveTownBillboardSubmissionCount;
            g_liveTownBillboardSubmittedPolygons +=
                static_cast<unsigned int>(model->polygons.size());
        } else if (!dynamic) {
            ++g_liveTownStaticSubmissionCount;
            g_liveTownStaticSubmittedPolygons +=
                static_cast<unsigned int>(model->polygons.size());
        }

        if (!dynamic) {
            // Geometry/material identity only. Lighting is renderer state and
            // must not invalidate/rebuild the static world mesh.
            staticSignature ^= static_cast<std::uint64_t>(
                reinterpret_cast<std::uintptr_t>(submission.model));
            staticSignature *= 1099511628211ull;
            staticSignature ^= submission.modelGeneration;
            staticSignature *= 1099511628211ull;
            staticSignature ^= static_cast<std::uint8_t>(
                submission.bundleIndex);
            staticSignature *= 1099511628211ull;
            staticSignature ^= submission.cellIndex;
            staticSignature *= 1099511628211ull;
            staticSignature ^= submission.objectIndex;
            staticSignature *= 1099511628211ull;
            staticSignature ^= submission.modelTableOffset;
            staticSignature *= 1099511628211ull;
            staticSignature ^= model->polygons.size();
            staticSignature *= 1099511628211ull;
            if (submission.state.hasModelMatrix) {
                for (unsigned int component = 0; component < 12u; ++component) {
                    staticSignature ^= static_cast<std::uint32_t>(
                        submission.state.modelMatrix[component]);
                    staticSignature *= 1099511628211ull;
                }
            }

            LiveTownStaticIdentity identity{};
            identity.model = submission.model;
            identity.sceneMode = g_sceneGameMode;
            identity.bundleIndex = submission.bundleIndex;
            identity.cellIndex = submission.cellIndex;
            identity.objectIndex = submission.objectIndex;
            identity.modelTableOffset = submission.modelTableOffset;
            std::memcpy(
                identity.modelMatrix,
                submission.state.modelMatrix,
                sizeof(identity.modelMatrix));
            const auto known =
                g_liveTownKnownStaticIdentities.find(identity);
            if (known == g_liveTownKnownStaticIdentities.end()) {
                g_liveTownKnownStaticIdentities.emplace(identity);
                ++g_liveTownStaticIdentityMisses;
            } else {
                ++g_liveTownStaticIdentityHits;
            }
        }
        hasBillboards = hasBillboards || submission.state.billboard;
    }
    g_liveTownHasBillboards = hasBillboards;
#if NEPTUNE_RESIDENT_SUBDIV_INDICES
    if (g_profileAppendSample) reportResidentSubdivisionTopology();
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
    if (g_profileAppendSample) reportSplitSubdivisionStreams();
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
    if (g_profileAppendSample) reportResidentModelGeometry();
#endif
#endif
#endif
#if NEPTUNE_GEOMETRY_OBSERVE
    if (g_profileAppendSample) observeNativeSceneGeometry();
#if NEPTUNE_GEOMETRY_PAYLOAD_PROBE
    if (g_profileAppendSample) reportGeometryPayloads();
#endif
#endif
    g_profileBuildScanUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tScan);

    const std::uint64_t tCache = sceKernelGetProcessTimeWide();
    // Billboards are always dynamic submissions and are appended after the
    // cached static prefix. Their presence must not invalidate otherwise stable
    // environment geometry. Only a change in the actual static submission set
    // rebuilds the static cache.
    g_liveTownStaticRebuilt =
        staticSignature != g_liveTownStaticSignature;
#if LAGI_FIELD_CACHE_TRACE
    // Observe only signature changes (and the first baseline). No per-object
    // logging or per-frame hash table allocation on stable field frames.
    lagi::FieldCacheDelta fieldCacheDelta{};
    bool fieldCacheBaseline=false;
    std::uint64_t fieldCacheClassificationUs=0;
    if(g_sceneGameMode==3u &&
       (g_liveTownStaticRebuilt || !g_fieldCacheHistory.initialized())) {
        const auto started=sceKernelGetProcessTimeWide();
        fieldCacheBaseline=!g_fieldCacheHistory.initialized();
        g_fieldCacheHistory.begin();
        for(const auto order:staticOrders) {
            const auto& submission=orderedSubmissions[order];
            if(!submission.state.fieldEnvironment) continue;
            const auto* model=azel_bridge::published_adapted_model(
                static_cast<std::uint32_t>(submission.adaptedModelIndex));
            lagi::FieldCacheVariant v{};
            v.placement={submission.bundleIndex,submission.cellIndex,submission.objectIndex};
            v.model=reinterpret_cast<std::uintptr_t>(submission.model);
            v.generation=submission.modelGeneration;
            v.offset=submission.modelTableOffset;
            v.polygons=static_cast<std::uint32_t>(model->polygons.size());
            v.hasMatrix=submission.state.hasModelMatrix;
            std::copy_n(submission.state.modelMatrix,12,v.matrix.begin());
            g_fieldCacheHistory.add(v);
        }
        fieldCacheDelta=g_fieldCacheHistory.finish();
        fieldCacheClassificationUs=sceKernelGetProcessTimeWide()-started;
    }
#endif
    bool freshlyAppendedStaticLighting = g_liveTownStaticRebuilt;
#if LAGI_FIELD_PLACEMENT_CACHE
    const bool allowExactPlacements=g_viewMode==7;
    const auto placementKey=[](const azel_bridge::RenderSubmission& sub,
        const azel_bridge::LiveVdp1Model& model) {
        lagi::FieldPlacementKey key{};
        const auto& state=sub.state;
        if(!sub.model || !sub.modelGeneration || !state.hasModelMatrix ||
           state.dynamic || state.billboard || state.animatedColorCount ||
           state.localCoordinatesX!=176 || state.localCoordinatesY!=112 ||
           model.vertices.empty()) return key;
        key.model=reinterpret_cast<std::uintptr_t>(sub.model);
        key.generation=sub.modelGeneration;
        key.bundle=sub.bundleIndex;
        key.cell=sub.cellIndex;
        key.object=sub.objectIndex;
        key.offset=sub.modelTableOffset;
        key.vertices=model.vertices.size();
        key.polygons=model.polygons.size();
        std::copy_n(state.modelMatrix,12,key.matrix.begin());
        return key;
    };
    const auto exactQuadPlacement=[](const azel_bridge::LiveVdp1Model& model) {
        // Six-quad Camp floor patches may have an additional position
        // correction. Keep them on the canonical path.
        return !model.polygons.empty() &&
            model.vertices.size()==model.polygons.size()*6u &&
            model.polygons.size()!=6u;
    };
#endif
    if (g_liveTownStaticRebuilt) {
#if LAGI_NATIVE_COARSE_AUDIT
        ++g_coarseStaticEpoch;
#endif
        // Corner-bit comparison validates shades even when a new polygon
        // occupies an existing mapped slot. Storage replacement resets it.
        std::size_t resumeStatic=0, vertexEnd=0, polygonEnd=0, lightEnd=0;
        std::size_t previousVertexLimit=0, previousPolygonLimit=0;
#if LAGI_FIELD_PLACEMENT_CACHE && !NEPTUNE_GEOMETRY_PAYLOAD_PROBE
        static std::vector<StaticPrefixPlacement> previousPlacements;
        static bool suffixReuseFaulted=false;
        previousPlacements.swap(g_staticPrefixPlacements);
        g_staticPrefixPlacements.clear();
        if (!suffixReuseFaulted && allowExactPlacements && previousMappedPrefixValid &&
            !previousPlacements.empty()) {
            previousVertexLimit = std::min(g_liveTownStaticVertexCount,
                g_sceneCpuMesh.vertices.size());
            previousPolygonLimit = std::min(g_liveTownStaticPolygonCount,
                g_sceneCpuMesh.polygonRecords.size());
        }
        std::size_t retained=0, meshEnd=0;
        for(;allowExactPlacements && retained<previousPlacements.size() &&
              retained<g_sceneStaticSubmissionRanges.size() &&
              resumeStatic<staticOrders.size();++resumeStatic) {
            const auto order=staticOrders[resumeStatic];
            const auto& sub=orderedSubmissions[order];
            const auto* model=azel_bridge::published_adapted_model(
                static_cast<std::uint32_t>(sub.adaptedModelIndex));
            const auto& old=previousPlacements[retained];
            if(!exactQuadPlacement(*model) || !(placementKey(sub,*model)==old.key) ||
               old.vertexBegin!=vertexEnd ||
               old.vertexEnd>g_sceneCpuMesh.vertices.size() ||
               old.polygonEnd>g_sceneCpuMesh.polygonRecords.size() ||
               old.polygonEnd>g_sceneCpuMesh.gouraud555.size() ||
               old.polygonEnd>g_sceneCpuMesh.polygonTextureIndices.size() ||
               old.polygonEnd>g_liveTownPolygonLightIndices.size() ||
               old.lightEnd>g_liveTownLightStates.size() ||
               old.meshRangeEnd>g_liveTownStaticMeshRanges.size()) break;
            auto range=g_sceneStaticSubmissionRanges[retained++];
            range.azelOrder=order;
            g_sceneSubmissionRanges.push_back(range);
            g_staticPrefixPlacements.push_back(old);
            vertexEnd=old.vertexEnd;
            polygonEnd=old.polygonEnd;
            lightEnd=old.lightEnd;
            meshEnd=old.meshRangeEnd;
        }
        g_liveTownMeshRanges.assign(g_liveTownStaticMeshRanges.begin(),
            g_liveTownStaticMeshRanges.begin()+meshEnd);
        std::size_t previousPlacement = retained;
        unsigned retainedSuffixVertices=0, suffixAudits=0, retainedSuffixRecords=0, recordAudits=0;
        static bool suffixRecordsFaulted=false;
        if (suffixRecordsFaulted)
            previousPolygonLimit=0;
        if(retained) {
            freshlyAppendedStaticLighting=false;
            if(g_profileAppendSample)
                logging::writef("[NativeStaticPrefix] frame=%llu retainedModels=%u retainedPolys=%u\n",
                    static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                    unsigned(retained),unsigned(polygonEnd));
        }
#endif
        if(previousMappedPrefixValid)
            g_liveTownRetainedPrefixVertices=vertexEnd;
        if (previousMappedPrefixValid && g_liveTownCanonicalSubdivFull && g_viewMode == 7 &&
            g_residentVdp1Model == ResidentVdp1Model::LiveTown && !g_profileAppendSample) {
            g_liveTownRetainedSubdivPolygons =
                std::min(polygonEnd, g_sceneSubdivPositionValid.size());
        }
        // Invalidate reassigned slots, including those currently invisible.
        // A zero bit in a retained slot still requires writing canonical XYZ.
        g_sceneSubdivPositionValid.resize(g_liveTownRetainedSubdivPolygons);
#if LAGI_FIELD_SUBDIV_CACHE
        if (previousMappedPrefixValid)
            g_liveTownRetainedUvPolygons = std::min(polygonEnd, g_liveTownPreparedUvPolygons);
#endif
        // Keep the old static bytes alive until the new cursor passes them.
        // Each append touches only its own vertex extent.
        g_sceneCpuMesh.vertices.resize(std::max(vertexEnd, previousVertexLimit));
        std::size_t vertexCursor=vertexEnd;
        g_sceneCpuMesh.polygonRecords.resize(std::max(polygonEnd, previousPolygonLimit));
        g_sceneCpuMesh.gouraud555.resize(polygonEnd);
        std::fill(g_sceneCpuMesh.gouraud555.begin(),g_sceneCpuMesh.gouraud555.end(),
            azel::SaturnGouraud555Quad{});
        g_sceneCpuMesh.polygonTextureIndices.resize(polygonEnd);
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
        g_groundEffectBiasPolygons.resize(polygonEnd);
#endif
        g_liveTownLightStates.resize(lightEnd);
        g_liveTownPolygonLightIndices.resize(polygonEnd);
        for (std::size_t i=resumeStatic;i<staticOrders.size();++i) {
            const auto submissionOrder=staticOrders[i];
            const auto& submission=orderedSubmissions[submissionOrder];
            const auto* model = azel_bridge::published_adapted_model(
                static_cast<std::uint32_t>(submission.adaptedModelIndex));

            // Preserve the existing refresh path if the append cannot
            // materialize all the static polygons the refresh would visit.
            if (!submission.state.hasModelMatrix && !model->polygons.empty())
                freshlyAppendedStaticLighting = false;

            // Static visible-set changes must not redo the resident
            // model-to-texture search. With roughly 1,000 decoded textures,
            // resolving every polygon on every static-prefix rebuild was the
            // dominant ~110 ms cache cost in FLD_A3. The binding is a stable
            // property of the adapted Azel model and uses the same generic
            // cache as task-owned/dynamic submissions.
            bool resolvedOrdinaryOnly=false;
            const auto* resolved = resolvedLiveTownMaterialIndices(
                submission.model, submission.modelGeneration, *model,&resolvedOrdinaryOnly);
            const std::size_t first=g_sceneCpuMesh.polygonTextureIndices.size();
            const azel::DebugColorVertex* preparedVertices=nullptr;
            bool retainVertices=false, retainRecords=false;
#if LAGI_FIELD_PLACEMENT_CACHE
            const auto key=placementKey(submission,*model);
            const bool eligible=key.generation &&
                ((g_sceneGameMode==3u && submission.state.fieldEnvironment) ||
                 (allowExactPlacements && exactQuadPlacement(*model)));
            const std::size_t firstVertex=vertexCursor;
#if !NEPTUNE_GEOMETRY_PAYLOAD_PROBE
            if (!suffixReuseFaulted && firstVertex < previousVertexLimit) {
                while (previousPlacement < previousPlacements.size() &&
                    previousPlacements[previousPlacement].vertexEnd <= firstVertex)
                    ++previousPlacement;
                if (previousPlacement < previousPlacements.size()) {
                    const auto& old=previousPlacements[previousPlacement];
                    retainVertices=key.generation && exactQuadPlacement(*model) &&
                        old.vertexBegin==firstVertex && old.vertexEnd==firstVertex+key.vertices &&
                        old.vertexEnd<=previousVertexLimit &&
                        old.key==key;
                    retainRecords=retainVertices && !suffixRecordsFaulted &&
                        resolvedOrdinaryOnly && resolved && resolved->size()==key.polygons &&
                        old.polygonEnd==first+key.polygons && old.polygonEnd<=previousPolygonLimit;
                }
            }
            if (retainVertices && g_profileAppendSample) {
                const auto* cached = g_fieldPlacementCache.find(key);
                if (!cached) {
                    retainVertices=false;
                } else {
                    ++suffixAudits;
                    static_assert(sizeof(azel::DebugColorVertex)==16u);
                    if (std::memcmp(cached,g_sceneCpuMesh.vertices.data()+firstVertex,
                            key.vertices*sizeof(*cached))!=0) {
                        suffixReuseFaulted=true;
                        retainVertices=false;
                        logging::writef("[NativeStaticSuffixFault] frame=%llu firstVertex=%u vertices=%u\n",
                            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                            unsigned(firstVertex),unsigned(key.vertices));
                    }
                }
            }
            if (retainVertices)
                retainedSuffixVertices+=static_cast<unsigned>(key.vertices);
            if (!retainVertices)
                retainRecords=false;
            if (retainRecords && g_profileAppendSample) {
                ++recordAudits;
                const auto& records=g_sceneCpuMesh.polygonRecords;
                for (std::size_t p=0;p<key.polygons;++p) {
                    if (sameStaticPolygonRecord(records[first+p],model->polygons[p],first))
                        continue;
                    retainRecords=false;
                    suffixRecordsFaulted=true;
                    logging::writef("[NativeStaticRecordFault] frame=%llu polygon=%u\n",
                        static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                        static_cast<unsigned>(first+p));
                    break;
                }
            }
            if (retainRecords)
                retainedSuffixRecords+=static_cast<unsigned>(key.polygons);
#endif
            if(eligible && !retainVertices) {
#if LAGI_FIELD_CACHE_TRACE
                const auto lookupStart=sceKernelGetProcessTimeWide();
#endif
                preparedVertices=g_fieldPlacementCache.find(key);
#if LAGI_FIELD_CACHE_TRACE
                auto& w=g_fieldPlacementWindow;
                w.lookupUs+=sceKernelGetProcessTimeWide()-lookupStart;
                if(preparedVertices){++w.hits;w.hitVertices+=key.vertices;}
                else {++w.misses;w.missVertices+=key.vertices;}
#endif
            }
#if LAGI_FIELD_CACHE_TRACE
            else if(!retainVertices) ++g_fieldPlacementWindow.bypass;
#endif
#endif
#if NEPTUNE_GEOMETRY_PAYLOAD_PROBE
            const auto payloadFirst=vertexCursor;
#endif
            appendSceneModel(
                *model,
                submission.state,
                resolved && !resolved->empty() ? resolved->data() : nullptr,
                resolved ? resolved->size() : 0u,
                preparedVertices,resolvedOrdinaryOnly,&vertexCursor,retainVertices,retainRecords);
#if NEPTUNE_GEOMETRY_PAYLOAD_PROBE
            const auto& payloadState=submission.state;
            if (submission.modelGeneration && payloadState.hasModelMatrix &&
                !payloadState.billboard && !payloadState.dynamic &&
                !payloadState.animatedColorCount &&
                payloadState.localCoordinatesX==176 &&
                payloadState.localCoordinatesY==112 &&
                !(model->polygons.size()==6u && model->vertices.size()==36u) &&
                !model->vertices.empty() &&
                vertexCursor-payloadFirst==model->vertices.size()) {
                neptune::GeometryRepresentationKey payloadKey{};
                payloadKey.source=azel_bridge::published_geometry_resource(
                    static_cast<std::uint32_t>(submission.adaptedModelIndex),
                    submission.modelGeneration).key;
                payloadKey.layout=1u;
                payloadKey.coordinateConvention=1u;
                payloadKey.space=neptune::GeometrySpace::Transformed;
                std::copy_n(payloadState.modelMatrix,12,payloadKey.transform.begin());
                verifyGeometryPayload(payloadKey,g_sceneCpuMesh.vertices.data()+payloadFirst,
                    model->vertices.size()*sizeof(azel::DebugColorVertex));
            }
#endif
#if LAGI_FIELD_PLACEMENT_CACHE
            // Copy only the newly appended range, after the canonical
            // transform (including shared-source corner reuse) completes.
            if(eligible && !preparedVertices && !retainVertices &&
                vertexCursor-firstVertex==key.vertices) {
#if LAGI_FIELD_CACHE_TRACE
                const auto storeStart=sceKernelGetProcessTimeWide();
#endif
                const bool stored=g_fieldPlacementCache.store(key,
                    g_sceneCpuMesh.vertices.data()+firstVertex,key.vertices);
#if LAGI_FIELD_CACHE_TRACE
                auto& w=g_fieldPlacementWindow;
                w.stored+=stored;
                w.storeUs+=sceKernelGetProcessTimeWide()-storeStart;
                w.peakBytes=std::max(w.peakBytes,g_fieldPlacementCache.bytes());
#else
                (void)stored;
#endif
            }
#endif
            const auto polygonCursor=g_sceneCpuMesh.polygonTextureIndices.size();
            const auto count=polygonCursor-first;
            if(count)g_sceneSubmissionRanges.push_back({first,count,submissionOrder});
#if LAGI_FIELD_PLACEMENT_CACHE && !NEPTUNE_GEOMETRY_PAYLOAD_PROBE
            if(allowExactPlacements && count) {
                const bool exact=key.generation && exactQuadPlacement(*model) &&
                    count==key.polygons;
                g_staticPrefixPlacements.push_back({exact?key:lagi::FieldPlacementKey{},
                    firstVertex,vertexCursor,polygonCursor,
                    g_liveTownLightStates.size(),g_liveTownMeshRanges.size()});
            }
#endif
        }
        g_sceneCpuMesh.vertices.resize(vertexCursor);
        g_sceneCpuMesh.polygonRecords.resize(g_sceneCpuMesh.polygonTextureIndices.size());
#if LAGI_FIELD_PLACEMENT_CACHE && !NEPTUNE_GEOMETRY_PAYLOAD_PROBE
        if((retainedSuffixVertices || suffixAudits) && g_profileAppendSample)
            logging::writef("[NativeStaticSuffix] frame=%llu vertices=%u savedBytes=%u audits=%u\n",
                static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                retainedSuffixVertices, unsigned(retainedSuffixVertices*sizeof(azel::DebugColorVertex)),
                suffixAudits);
        if((retainedSuffixRecords || recordAudits) && g_profileAppendSample)
            logging::writef("[NativeStaticRecordSuffix] frame=%llu polygons=%u savedBytes=%u audits=%u\n",
                static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                retainedSuffixRecords, unsigned(retainedSuffixRecords*sizeof(azel::SaturnPolygonRecord)),
                recordAudits);
#endif
        g_liveTownStaticSignature = staticSignature;
        g_liveTownStaticVertexCount = g_sceneCpuMesh.vertices.size();
        g_liveTownStaticPolygonCount = g_sceneCpuMesh.polygonRecords.size();
        g_liveTownStaticLightStateCount = g_liveTownLightStates.size();
        g_liveTownStaticMeshRanges = g_liveTownMeshRanges;
        g_sceneStaticSubmissionRanges = g_sceneSubmissionRanges;
    } else {
#if LAGI_FIELD_SUBDIV_CACHE
        // A dynamic material change can require preparation while the
        // entire static prefix keeps its original slot association.
        if (previousMappedPrefixValid)
            g_liveTownRetainedUvPolygons =
                std::min(g_liveTownStaticPolygonCount, g_liveTownPreparedUvPolygons);
#endif
        g_sceneCpuMesh.vertices.resize(g_liveTownStaticVertexCount);
        g_sceneCpuMesh.polygonRecords.resize(g_liveTownStaticPolygonCount);
        g_sceneCpuMesh.gouraud555.resize(g_liveTownStaticPolygonCount);

        // The old all-dynamic path rebuilt every static model through
        // appendSceneModel() each frame, which zeroed every polygon's
        // Gouraud payload before current-frame lighting was evaluated.
        // Reusing the static prefix must preserve that lifecycle: resize()
        // alone retains the previous frame's shade values and can leave stale
        // lighting on polygons that are skipped by the current visibility
        // pass. Clear only the cached static shade prefix; geometry, materials,
        // polygon records, and resident GPU resources remain untouched.
        std::fill(
            g_sceneCpuMesh.gouraud555.begin(),
            g_sceneCpuMesh.gouraud555.end(),
            azel::SaturnGouraud555Quad{});

        g_sceneCpuMesh.polygonTextureIndices.resize(
            g_liveTownStaticPolygonCount);
        g_liveTownLightStates.resize(g_liveTownStaticLightStateCount);
        g_liveTownPolygonLightIndices.resize(g_liveTownStaticPolygonCount);
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
        g_groundEffectBiasPolygons.resize(g_liveTownStaticPolygonCount);
#endif
        g_liveTownMeshRanges = g_liveTownStaticMeshRanges;
        g_sceneSubmissionRanges = g_sceneStaticSubmissionRanges;
        // The cached geometry retains its static order, but interleaved
        // dynamic submissions may occupy different Azel slots each frame.
        // Rebind current producer indices without rebuilding any vertices.
        std::size_t staticRange=0;
        for(const auto order:staticOrders) {
            const auto& submission=orderedSubmissions[order];
            const auto* adapted=azel_bridge::published_adapted_model(
                static_cast<std::uint32_t>(submission.adaptedModelIndex));
            if(adapted->polygons.empty())continue;
            if(staticRange<g_sceneSubmissionRanges.size())
                g_sceneSubmissionRanges[staticRange++].azelOrder=order;
        }
    }
    g_profileBuildCacheUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tCache);

    // Retained static polygons still receive the current Azel light payload.
    refreshLiveTownStaticLighting(freshlyAppendedStaticLighting, staticOrders);

    // Task-owned town objects retain their native per-frame transform
    // lifecycle. Their model/material mapping is immutable, though, so cache
    // polygon->town-texture indices by native model identity exactly as Edge
    // reuses its already-resolved mapping. Only transforms/normals are rebuilt
    // per instance each frame.
    const std::uint64_t tObjects = sceKernelGetProcessTimeWide();
    g_profileAppendSetupUs=g_profileAppendStorageUs=0;
    g_profileAppendTransformUs=g_profileAppendLightUs=g_profileAppendBindingUs=0;
    for(const auto submissionOrder:dynamicOrders) {
        const auto& submission=orderedSubmissions[submissionOrder];
        const auto* model = azel_bridge::published_adapted_model(
            static_cast<std::uint32_t>(submission.adaptedModelIndex));

        const auto* resolved = resolvedLiveTownMaterialIndices(
            submission.model, submission.modelGeneration, *model);
        const std::size_t first=g_sceneCpuMesh.polygonRecords.size();
        const auto appendWithState=[&](const azel_bridge::SubmissionState& state) {
            appendSceneModel(*model,state,
                resolved && !resolved->empty() ? resolved->data() : nullptr,
                resolved ? resolved->size() : 0u);
        };
#if LAGI_NATIVE_SHADOW_PLANE_ALIGN && LAGI_GROUND_EFFECT_DEPTH_BIAS
        // This is a render-only copy of the producer-proven shadow matrix,
        // not a change to actor position or the published submission. Only
        // the audited flat, near-ground mesh on the native town plane enters.
        const auto& state=submission.state;
        bool flatShadow=submission.nativeTownShadow &&
            (g_sceneGameMode==1u || g_sceneGameMode==2u) &&
            g_nativeSceneViewValid && state.hasModelMatrix && !state.billboard &&
            state.localCoordinatesX==176 && state.localCoordinatesY==112 &&
            model->polygons.size()==1u && model->vertices.size()==6u &&
            (model->polygons[0].cmdPmod & 0x0100u)!=0;
        if(flatShadow)
            for(const auto& vertex:model->vertices)
                if(vertex.y!=0.0f) {flatShadow=false;break;}
        const auto y=lagi::nativeShadowPlaneOrigin(flatShadow,
            state.modelMatrix[4],state.modelMatrix[6],state.modelMatrix[7]);
        if(y!=state.modelMatrix[7]) {
            auto renderState=state;
            renderState.modelMatrix[7]=y;
            appendWithState(renderState);
            static unsigned traceBudget=8;
            if(traceBudget) {
                --traceBudget;
                logging::writef("[NativeShadowPlane] offset=%04X authoredY=%d renderY=%d scene=%u\n",
                    unsigned(submission.nativeTownShadowOffset),int(state.modelMatrix[7]),
                    int(y),unsigned(g_sceneGameMode));
            }
        } else
#endif
            appendWithState(submission.state);
        const auto count=g_sceneCpuMesh.polygonRecords.size()-first;
        if(count)g_sceneSubmissionRanges.push_back({first,count,submissionOrder});
    }
    // Assembly emits ranges in physical order before the Azel sort. Prove
    // exact coverage with a walk over model descriptors. Any Edge or shadow
    // polygons are appended below, after this covered prefix.
    const auto scenePolygonCount = g_sceneCpuMesh.polygonRecords.size();
    std::size_t coveredPolygons = 0;
    bool exactCoverage = true;
    for (const auto& range : g_sceneSubmissionRanges) {
        if (range.first != coveredPolygons || !range.count ||
            range.count > scenePolygonCount - coveredPolygons) {
            exactCoverage = false;
            break;
        }
        coveredPolygons += range.count;
    }
    if (exactCoverage && coveredPolygons == scenePolygonCount)
        g_sceneSubmissionPolygonPrefix = coveredPolygons;

    // The flattening cache is grouped by lifetime, but draw order belongs to
    // the Azel task frame. Sort only the range descriptors, not cached meshes.
    std::sort(g_sceneSubmissionRanges.begin(),g_sceneSubmissionRanges.end(),
        [](const SceneSubmissionRange&a,const SceneSubmissionRange&b){
            return a.azelOrder<b.azelOrder;
        });
    if(g_profileAppendSample && !g_sceneSubmissionRanges.empty()) {
        unsigned materialRuns=0, orderedRuns=0, discontinuities=0;
        std::size_t previousEnd=0;
        bool firstRange=true;
        for(const auto& range:g_sceneSubmissionRanges) {
            if(!firstRange && range.first!=previousEnd)++discontinuities;
            firstRange=false;
            previousEnd=range.first+range.count;
            const auto end=std::min(previousEnd,g_sceneCpuMesh.polygonRecords.size());
            for(std::size_t p=range.first;p<end;) {
                const auto& record=g_sceneCpuMesh.polygonRecords[p];
                const unsigned texture=g_sceneCpuMesh.polygonTextureIndices[p];
                const bool ordered=(record.cmdPmod&0x0100u) ||
                    lagi::vdp1_half_transparent(record.cmdPmod);
                ++materialRuns;
                if(ordered)++orderedRuns;
                std::size_t next=p+1;
                while(next<end &&
                    g_sceneCpuMesh.polygonTextureIndices[next]==texture &&
                    bool((g_sceneCpuMesh.polygonRecords[next].cmdPmod&0x0100u) ||
                        lagi::vdp1_half_transparent(g_sceneCpuMesh.polygonRecords[next].cmdPmod))==ordered)
                    ++next;
                p=next;
            }
        }
        logging::writef("[NativeOrderReplay] submissions=%u runs=%u orderedRuns=%u storageDiscontinuities=%u polygons=%u originalOrder=1 depthOpaque=LEQUAL depthOrdered=native exactCoverage=%u\n",
            unsigned(g_sceneSubmissionRanges.size()),materialRuns,orderedRuns,
            discontinuities,unsigned(scenePolygonCount),unsigned(g_sceneSubmissionPolygonPrefix.has_value()));
    }
    g_profileObjectAppendUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tObjects);
    if(g_profileAppendSample) {
        logging::writef("[LiveAppendPerf] frame=%llu submissions=%u setup=%llu storage=%llu transform=%llu light=%llu binding=%llu total=%u sampled=1 materialModels=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            g_liveTownSubmissionCount,
            static_cast<unsigned long long>(g_profileAppendSetupUs),
            static_cast<unsigned long long>(g_profileAppendStorageUs),
            static_cast<unsigned long long>(g_profileAppendTransformUs),
            static_cast<unsigned long long>(g_profileAppendLightUs),
            static_cast<unsigned long long>(g_profileAppendBindingUs),
            g_profileObjectAppendUs,
            static_cast<unsigned>(g_liveTownMaterialCache.size()));
    }

    const std::uint64_t tEdge = sceKernelGetProcessTimeWide();
    // Town mode owns Edge. Field mode publishes its dragon/rider hierarchy
    // through Azel's normal addObjectToDrawList() path, so never inject the
    // town actor into a field frame.
    if ((g_sceneGameMode == 1u || g_sceneGameMode == 2u) && g_scenePlayerPresent)
        appendLiveTownEdge();
    else {
        g_liveTownShadowFirstPolygon = 0u;
        g_liveTownShadowPolygonCount = 0u;
        g_liveTownEdgeFirstPolygon = 0u;
        g_liveTownEdgePolygonCount = 0u;
    }
    g_profileBuildEdgeUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tEdge);

    const std::uint64_t tValidate = sceKernelGetProcessTimeWide();
    // Refresh only materials referenced by this native frame. Historical
    // descriptors stay resident, but cannot supply stale texels when a Saturn
    // address is reused or its palette changes. An inactive stale entry is
    // refreshed when it next becomes active, not uploaded on every transition.
    auto& decodedTextures = g_staticRoomCpuMesh.decodedTextureData;
    const auto& materialIndices = g_sceneCpuMesh.polygonTextureIndices;
    const auto& polygonRecords = g_sceneCpuMesh.polygonRecords;
    if (g_nativeDecodedTextureGenerations.size() > decodedTextures.size())
        g_nativeDecodedTextureGenerations.clear();
    g_nativeDecodedTextureGenerations.resize(decodedTextures.size(), 0u);

    // Offscreen material preparation may append to the atlas without
    // changing the current frame. Keep the existing ordered active-binding
    // signature and validate it during the material refresh walk.
    std::uint64_t signature = staticSignature;
    signature ^= polygonRecords.size();
    signature *= 1099511628211ull;
    std::size_t unresolvedPolygon = materialIndices.size();
    const std::size_t materialPolygonCount =
        std::min(materialIndices.size(), polygonRecords.size());
    const auto refreshStartUs = sceKernelGetProcessTimeWide();
    for (std::size_t polygon = 0; polygon < materialPolygonCount; ++polygon) {
        const auto index = materialIndices[polygon];
        signature ^= index;
        signature *= 1099511628211ull;
        if (index == 0xFFFFu && unresolvedPolygon == materialIndices.size())
            unresolvedPolygon = polygon;
        if (index >= decodedTextures.size())continue;
        if (g_nativeDecodedTextureGenerations[index] == g_nativeTextureGeneration) {
#if LAGI_FIELD_TEXTURE_DECOUPLE
            // CPU decode and GPU upload are separate lifetimes. A previously
            // inactive descriptor may have a valid decode but an older GPU
            // payload (or an interrupted upload). Check active entries even
            // after leaving field mode. Existing prefix validation remains
            // responsible for descriptor compatibility when upload is needed.
            if(!g_vdp1TextureDataDirty &&
                g_residentVdp1Model==ResidentVdp1Model::LiveTown &&
                index<g_vdp1GpuTextures.size() &&
                (index>=g_nativeGpuTextureGenerations.size() ||
                 g_nativeGpuTextureGenerations[index]!=g_nativeDecodedTextureGenerations[index]))
                g_vdp1TextureDataDirty=true;
#endif
            continue;
        }
        const auto& descriptor = polygonRecords[polygon];
        azel::DecodedMode1Texture refreshed{};
        if (!decodeLiveVdp1Texture(descriptor, refreshed))
            return false;
#if LAGI_FIELD_CRAM_REVERSE_INDEX
        if(decodedTextures[index].nativeDependenciesKnown!=refreshed.nativeDependenciesKnown ||
            decodedTextures[index].nativeCramDependencies!=refreshed.nativeCramDependencies ||
            decodedTextures[index].cmdPmod!=refreshed.cmdPmod ||
            decodedTextures[index].cmdSize!=refreshed.cmdSize)
            resetCramUsers();
#endif
        decodedTextures[index] = std::move(refreshed);
        g_nativeDecodedTextureGenerations[index] = g_nativeTextureGeneration;
        ++g_profileTextureRefreshCount;
        g_vdp1TextureDataDirty = true;
    }
    g_profileTextureRefreshUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - refreshStartUs);
    g_sceneCpuMesh.polygons = static_cast<unsigned int>(
        polygonRecords.size());
    if (g_sceneCpuMesh.vertices.empty() ||
        g_sceneCpuMesh.vertices.size() > 65535u ||
        materialIndices.size() != polygonRecords.size() ||
        g_liveTownPolygonLightIndices.size() != polygonRecords.size()) {
        static bool loggedInvalidGeometry = false;
        if (!loggedInvalidGeometry) {
            logging::writef(
                "[SceneRender] live frame validation failed "
                "verts=%u polys=%u texIndices=%u submissions=%u atlas=%u\n",
                static_cast<unsigned>(g_sceneCpuMesh.vertices.size()),
                static_cast<unsigned>(g_sceneCpuMesh.polygonRecords.size()),
                static_cast<unsigned>(
                    g_sceneCpuMesh.polygonTextureIndices.size()),
                g_liveTownSubmissionCount,
                static_cast<unsigned>(
                    g_staticRoomCpuMesh.decodedTextureData.size()));
            loggedInvalidGeometry = true;
        }
        return false;
    }

    if (unresolvedPolygon != materialIndices.size()) {
        static bool loggedInvalidMaterial = false;
        if (!loggedInvalidMaterial) {
            logging::writef(
                "[SceneRender] live frame rejected unresolved material "
                "poly=%u polys=%u atlas=%u submissions=%u\n",
                static_cast<unsigned>(unresolvedPolygon),
                static_cast<unsigned>(polygonRecords.size()),
                static_cast<unsigned>(decodedTextures.size()),
                g_liveTownSubmissionCount);
            loggedInvalidMaterial = true;
        }
        return false;
    }
    g_profileBuildValidateUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tValidate);

    const std::uint64_t tUpload = sceKernelGetProcessTimeWide();
    g_profilePositionSyncUs = 0u;
    g_profilePositionSyncVertices = 0u;
    g_profilePositionSyncLegacyVertices = 0u;
    const bool fullSubdivMode = g_viewMode == 7 || g_viewMode == 13 || g_viewMode == 14 || g_viewMode == 15 || g_viewMode == 16 || g_viewMode == 17 || g_viewMode == 18 || g_viewMode == 19 || g_viewMode == 20 || g_viewMode == 21 || g_viewMode == 22 || g_viewMode == 23 || g_viewMode == 24;
    const bool changed = !previousMappedPrefixValid || !g_liveTownPrepared ||
        g_residentVdp1Model != ResidentVdp1Model::LiveTown ||
        g_vdp1TextureDataDirty ||
        g_vdp1GpuTextures.size() != g_staticRoomCpuMesh.decodedTextureData.size() ||
        signature != g_liveTownSignature ||
        (!fullSubdivMode && !g_vdp1BaseTexturedPayloadValid);
#if LAGI_FIELD_CACHE_TRACE
    if(g_sceneGameMode==3u) {
        auto& pc=g_fieldPrepareFrame;
        pc.prepared=changed;
        pc.signature=signature!=g_liveTownSignature;
        pc.dirty=g_vdp1TextureDataDirty;
        pc.count=g_vdp1GpuTextures.size()!=g_staticRoomCpuMesh.decodedTextureData.size();
        pc.notReady=!g_liveTownPrepared || g_residentVdp1Model!=ResidentVdp1Model::LiveTown;
        pc.base=!fullSubdivMode && !g_vdp1BaseTexturedPayloadValid;
        pc.refreshed=g_profileTextureRefreshCount;
    }
#endif
    g_liveTownSignature = signature;
    if (changed) {
        if (!prepare_vdp1_model(
                liveTownVdp1Source(),
                true,
                fullSubdivMode))
            return false;
        g_residentVdp1Model = ResidentVdp1Model::LiveTown;
        g_liveTownPrepared = true;
        g_liveTownMappedStaticPrefixValid=true;
    } else {
        const bool subdivisionOnly = fullSubdivMode &&
            liveSubdivisionBuffersReady(liveTownVdp1Source()) &&
            g_vdp1TexturedReady && g_vdp1GouraudVertices &&
            g_vdp1TextureIndices && liveTownVdp1Source().texturesValid() &&
            g_texturedGouraudSubdivFragmentProgram &&
            ((g_staticRoomCpuReady && g_staticRoomCpuMesh.lightingValid) || std::any_of(
                g_liveTownLightStates.begin(),g_liveTownLightStates.end(),
                [](const LivePolygonLightState& light){return light.valid;}));
        // LAGI_LIVE_POSITION_SYNC_BEGIN
        const std::size_t firstDynamicVertex = g_liveTownStaticRebuilt
            ? 0u : g_liveTownStaticVertexCount;
        const auto positionSyncStartUs = sceKernelGetProcessTimeWide();
        // Keep each GPU-backed write stream contiguous. Interleaving three
        // uncached destinations per vertex defeats ARM store coalescing.
        if (firstDynamicVertex < g_sceneCpuMesh.vertices.size()) {
            std::memcpy(g_vdp1Vertices + firstDynamicVertex,
                g_sceneCpuMesh.vertices.data() + firstDynamicVertex,
                (g_sceneCpuMesh.vertices.size() - firstDynamicVertex) *
                    sizeof(g_sceneCpuMesh.vertices[0]));
        }
        // Subdivision uploads its own current positions from model.vertices.
        // These legacy streams are used only by base/diagnostic fallback.
        if (!subdivisionOnly) {
            for (std::size_t i = firstDynamicVertex;
                 i < g_sceneCpuMesh.vertices.size(); ++i) {
                const auto& v = g_sceneCpuMesh.vertices[i];
                g_vdp1TextureVertices[i].x = v.x;
                g_vdp1TextureVertices[i].y = v.y;
                g_vdp1TextureVertices[i].z = v.z;
            }
            for (std::size_t i = firstDynamicVertex;
                 i < g_sceneCpuMesh.vertices.size(); ++i) {
                const auto& v = g_sceneCpuMesh.vertices[i];
                g_vdp1GouraudVertices[i].x = v.x;
                g_vdp1GouraudVertices[i].y = v.y;
                g_vdp1GouraudVertices[i].z = v.z;
            }
        }
        g_profilePositionSyncVertices = static_cast<unsigned int>(
            g_sceneCpuMesh.vertices.size() > firstDynamicVertex
                ? g_sceneCpuMesh.vertices.size() - firstDynamicVertex : 0u);
        g_profilePositionSyncLegacyVertices = subdivisionOnly ? 0u : g_profilePositionSyncVertices;
        g_profilePositionSyncUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - positionSyncStartUs);
        // LAGI_LIVE_POSITION_SYNC_END
        g_liveTownMappedStaticPrefixValid=!g_liveTownStaticRebuilt;
#if LAGI_FIELD_SUBDIV_CACHE
        if (g_liveTownStaticRebuilt || g_viewMode != 7)
            g_liveTownPreparedUvPolygons = 0;
#endif
    }
    g_profileBuildUploadUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - tUpload);

#if LAGI_FIELD_PLACEMENT_CACHE && LAGI_FIELD_CACHE_TRACE
    auto& pw=g_fieldPlacementWindow;
    if(++pw.frames==120u) {
        const auto evictions=g_fieldPlacementCache.evictions();
        logging::writef("[FieldPlacementWindow] frame=%llu frames=%u hits=%u misses=%u stored=%u bypass=%u "
            "hitVerts=%llu missVerts=%llu entries=%u bytes=%u peakBytes=%u evictions=%llu lookupUs=%llu storeUs=%llu mode=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            pw.frames,pw.hits,pw.misses,pw.stored,pw.bypass,
            static_cast<unsigned long long>(pw.hitVertices),static_cast<unsigned long long>(pw.missVertices),
            static_cast<unsigned>(g_fieldPlacementCache.size()),static_cast<unsigned>(g_fieldPlacementCache.bytes()),
            static_cast<unsigned>(pw.peakBytes),
            static_cast<unsigned long long>(evictions-pw.lastEvictions),
            static_cast<unsigned long long>(pw.lookupUs),static_cast<unsigned long long>(pw.storeUs),
            g_sceneGameMode);
        pw={};pw.lastEvictions=evictions;pw.peakBytes=g_fieldPlacementCache.bytes();
    }
#endif
    if (g_sceneGameMode == 3u) {
        static unsigned int fieldStreamHeartbeat = 0u;
        const unsigned int decodedTexturesAfter =
            static_cast<unsigned int>(
                g_staticRoomCpuMesh.decodedTextureData.size());
        const unsigned int buildElapsedUs =
            static_cast<unsigned int>(
                sceKernelGetProcessTimeWide() - buildStartUs);
#if LAGI_FIELD_CACHE_TRACE
        auto& w=g_fieldCacheWindow;
        ++w.frames;
        w.classificationUs+=fieldCacheClassificationUs;
        if(g_liveTownStaticRebuilt) {
            ++w.rebuilds;w.rebuildBuildUs+=buildElapsedUs;
            const auto& d=fieldCacheDelta;
            if(fieldCacheBaseline) ++w.baseline;
            else if(d.ambiguous) ++w.ambiguous;
            else {
                w.lodFrames+=d.lod!=0;w.lod+=d.lod;
                w.entryExitFrames+=(d.added||d.removed);w.added+=d.added;w.removed+=d.removed;
                w.orderFrames+=d.reordered;
                w.resourceFrames+=d.resource!=0;w.resource+=d.resource;
                w.transformFrames+=d.transform!=0;w.transform+=d.transform;
                w.unclassified+=!(d.lod||d.added||d.removed||d.reordered||d.resource||d.transform);
            }
        } else w.retainedBuildUs+=buildElapsedUs;
        if(w.frames==120u) {
            logging::writef("[FieldCacheWindow] frame=%llu frames=%u rebuilds=%u baseline=%u "
                "lodFrames=%u lod=%u entryExitFrames=%u added=%u removed=%u orderFrames=%u "
                "resourceFrames=%u resource=%u transformFrames=%u transform=%u ambiguous=%u unclassified=%u "
                "classificationUs=%llu rebuildMeanUs=%llu retainedMeanUs=%llu\\n",
                static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                w.frames,w.rebuilds,w.baseline,w.lodFrames,w.lod,w.entryExitFrames,w.added,w.removed,w.orderFrames,
                w.resourceFrames,w.resource,w.transformFrames,w.transform,w.ambiguous,w.unclassified,
                static_cast<unsigned long long>(w.classificationUs),
                static_cast<unsigned long long>(w.rebuilds?w.rebuildBuildUs/w.rebuilds:0),
                static_cast<unsigned long long>(w.frames>w.rebuilds?w.retainedBuildUs/(w.frames-w.rebuilds):0));
            w={};
        }
#endif
#if LAGI_FIELD_CACHE_TRACE
        auto& prep=g_fieldPrepareWindow;
        const auto& cur=g_fieldPrepareFrame;
        prep.cram+=cur.cram;prep.vdp1+=cur.vdp1;prep.format+=cur.format;
        prep.deferred+=cur.deferred;prep.prepared+=cur.prepared;
        prep.signature+=cur.signature;prep.dirty+=cur.dirty;prep.count+=cur.count;
        prep.notReady+=cur.notReady;prep.base+=cur.base;
        prep.uploadCalls+=cur.uploadCalls;prep.zeroUploads+=cur.zeroUploads;
        prep.uploaded+=cur.uploaded;prep.refreshed+=cur.refreshed;
        prep.prefixSkipped+=cur.prefixSkipped;prep.invalidateUs+=cur.invalidateUs;
        prep.uploadUs+=cur.uploadUs;
        prep.cramFast+=cur.cramFast;prep.cramCandidates+=cur.cramCandidates;
        prep.cramAffected+=cur.cramAffected;prep.cramFallback+=cur.cramFallback;
        if(++g_fieldPrepareFrames==120u) {
            logging::writef("[FieldPrepareWindow] frame=%llu frames=%u cram=%u vdp1=%u format=%u deferred=%u "
                "prepared=%u signature=%u dirty=%u count=%u notReady=%u base=%u "
                "uploadCalls=%u zeroUploads=%u uploaded=%u refreshed=%u prefixSkipped=%u "
                "invalidateUs=%llu uploadUs=%llu textures=%u cramFast=%u cramCandidates=%u cramAffected=%u cramFallback=%u\n",
                static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                g_fieldPrepareFrames,prep.cram,prep.vdp1,prep.format,prep.deferred,
                prep.prepared,prep.signature,prep.dirty,prep.count,prep.notReady,prep.base,
                prep.uploadCalls,prep.zeroUploads,prep.uploaded,prep.refreshed,prep.prefixSkipped,
                static_cast<unsigned long long>(prep.invalidateUs),
                static_cast<unsigned long long>(prep.uploadUs),decodedTexturesAfter,
                prep.cramFast,prep.cramCandidates,prep.cramAffected,prep.cramFallback);
            prep={};g_fieldPrepareFrames=0;
        }
#endif
        const bool periodicSample =
            (fieldStreamHeartbeat++ % 120u) == 0u;
        if ((changed && !g_profilePrepareReusedGeometry) ||
            modelCacheMisses != 0u ||
            g_profileObjectMaterialCacheMisses != 0u ||
            decodedTexturesAfter != decodedTexturesBefore ||
            periodicSample) {
            const std::uint64_t logStartUs = sceKernelGetProcessTimeWide();
            logging::writef(
                "[FieldStream] frame=%llu submissions=%u polys=%u verts=%u "
                "modelMiss=%u matMiss=%u textures=%u->%u prepare=%u "
                "gpuTex=%u dirty=%u staticCtx=%u/%u staticSubs=%u billboards=%u "
                "meshRanges=%u/%u staticId=%u/%u/%u "
                "staticRebuilt=%u append=%uus material=%uus "
                "upload=%uus build=%uus reuseTex=%u reuseGeom=%u skipBase=%u release=%uus "
                "baseAlloc=%uus wire=%uus texUpload=%uus texAlloc=%uus "
                "texBuild=%uus subAlloc=%uus subBuild=%uus copy=%uus "
                "validate=%uus refresh=%uus refreshed=%u\n",
                static_cast<unsigned long long>(
                    azel_bridge::published_frame_number()),
                g_liveTownSubmissionCount,
                static_cast<unsigned int>(
                    g_sceneCpuMesh.polygonRecords.size()),
                static_cast<unsigned int>(
                    g_sceneCpuMesh.vertices.size()),
                modelCacheMisses,
                g_profileObjectMaterialCacheMisses,
                decodedTexturesBefore,
                decodedTexturesAfter,
                changed ? 1u : 0u,
                static_cast<unsigned int>(g_vdp1GpuTextures.size()),
                g_vdp1TextureDataDirty ? 1u : 0u,
                explicitStaticContextsSet,
                explicitStaticContextsConsumed,
                g_liveTownStaticSubmissionCount,
                g_liveTownBillboardSubmissionCount,
                static_cast<unsigned int>(g_liveTownMeshRanges.size()),
                static_cast<unsigned int>(
                    g_liveTownStaticMeshRanges.size()),
                g_liveTownStaticIdentityHits,
                g_liveTownStaticIdentityMisses,
                static_cast<unsigned int>(
                    g_liveTownKnownStaticIdentities.size()),
                g_liveTownStaticRebuilt ? 1u : 0u,
                g_profileObjectAppendUs,
                g_profileObjectMaterialResolveUs,
                g_profileBuildUploadUs,
                buildElapsedUs,
                g_profilePrepareReusedTextures ? 1u : 0u,
                g_profilePrepareReusedGeometry ? 1u : 0u,
                g_profilePrepareSkippedBasePayload ? 1u : 0u,
                g_profilePrepareReleaseUs,
                g_profilePrepareBaseAllocUs,
                g_profilePrepareWireUs,
                g_profilePrepareTextureUploadUs,
                g_profilePrepareTexturedAllocUs,
                g_profilePrepareTexturedBuildUs,
                g_profilePrepareSubdivAllocUs,
                g_profilePrepareSubdivBuildUs,
                g_profilePrepareCopyUs,
                g_profileBuildValidateUs,
                g_profileTextureRefreshUs,
                g_profileTextureRefreshCount);
            g_profileFieldStreamLogUs = static_cast<unsigned int>(
                sceKernelGetProcessTimeWide() - logStartUs);
        }
    }

    static bool loggedFirstLiveFrame = false;
    if (!loggedFirstLiveFrame) {
        logging::writef(
            "[SceneRender] live frame ready verts=%u polys=%u "
            "atlas=%u submissions=%u\n",
            static_cast<unsigned>(g_sceneCpuMesh.vertices.size()),
            static_cast<unsigned>(g_sceneCpuMesh.polygonRecords.size()),
            static_cast<unsigned>(
                g_staticRoomCpuMesh.decodedTextureData.size()),
            g_liveTownSubmissionCount);
        loggedFirstLiveFrame = true;
    }
    return true;
}

static ViewerMat4 buildAuthenticRoomWvp()
{
    const bool nativeCamera =
        g_townCameraReady;

    ViewerMat4 view{};
    if (g_nativeSceneViewValid) {
        // Azel stores a row-major 3x4 matrix used as M * column-vector.
        // Neptune shaders consume row-vectors, so transpose it here.
        view = viewerIdentity();
        view.m[0]  = g_nativeSceneViewMatrix[0];
        view.m[4]  = g_nativeSceneViewMatrix[1];
        view.m[8]  = g_nativeSceneViewMatrix[2];
        view.m[12] = g_nativeSceneViewMatrix[3];
        view.m[1]  = g_nativeSceneViewMatrix[4];
        view.m[5]  = g_nativeSceneViewMatrix[5];
        view.m[9]  = g_nativeSceneViewMatrix[6];
        view.m[13] = g_nativeSceneViewMatrix[7];
        view.m[2]  = g_nativeSceneViewMatrix[8];
        view.m[6]  = g_nativeSceneViewMatrix[9];
        view.m[10] = g_nativeSceneViewMatrix[10];
        view.m[14] = g_nativeSceneViewMatrix[11];
    } else {
        view =
            viewerLookAtLH(
                nativeCamera
                    ? g_townCameraPosition
                    : g_staticRoomCpuMesh.cameraPosition,
                nativeCamera
                    ? g_townCameraTarget
                    : g_staticRoomCpuMesh.cameraTarget,
                nativeCamera
                    ? g_townCameraUp
                    : g_staticRoomCpuMesh.cameraUp);
    }

    const bool nativeFieldClip =
        lagi::native_scene_mode(g_sceneGameMode) &&
        g_nativeSceneNearPlane > 0.0f &&
        g_nativeSceneFarPlane > g_nativeSceneNearPlane;
    const float nearPlane =
        nativeFieldClip
            ? g_nativeSceneNearPlane
            : (g_staticRoomCpuReady && g_staticRoomCpuMesh.cameraNear > 0.0f
                ? g_staticRoomCpuMesh.cameraNear
                : static_cast<float>(0x999) / 65536.0f);
    const float farPlane =
        nativeFieldClip
            ? g_nativeSceneFarPlane
            : (g_staticRoomCpuReady && g_staticRoomCpuMesh.cameraFar > nearPlane
                ? g_staticRoomCpuMesh.cameraFar
                : static_cast<float>(0xF000) / 65536.0f);

    ViewerMat4 projection =
        buildAzelProjection(
            g_azelProjectionFovDegrees,
            0u,
            nearPlane,
            farPlane);

    // All captured native views use the same orientation as flight. An extra
    // X reflection reverses both the image and projected triangle winding.
    // Retain the historical mirror only for the reconstructed camera fallback.
    if (!g_nativeSceneViewValid && !lagi::native_scene_depth_mode(g_sceneGameMode))
        projection.m[0] = -projection.m[0];

    return viewerMul(view, projection);
}

static ViewerMat4 buildViewerWvp(bool roomMode)
{
    constexpr float kDefaultFovDegrees = 80.0f;
    constexpr float kDefaultNear =
        static_cast<float>(0x999) / 65536.0f;
    constexpr float kDefaultFar =
        static_cast<float>(0x200000) / 65536.0f;

    const float* center =
        roomMode
            ? g_staticRoomViewCenter
            : g_basicWingViewCenter;

    const ViewerMat4 centerToOrigin =
        viewerTranslation(
            -center[0],
            -center[1],
            -center[2]);
    const ViewerMat4 yaw =
        viewerRotationY(g_viewYaw);
    const ViewerMat4 pitch =
        viewerRotationX(g_viewPitch);
    const ViewerMat4 camera =
        viewerTranslation(
            0.0f,
            0.0f,
            g_viewDistance);
    ViewerMat4 projection =
        buildAzelProjection(
            kDefaultFovDegrees,
            0u,
            kDefaultNear,
            kDefaultFar);

    // All Saturn/Azel-authored 3D uses the same presentation conversion.
    // This includes diagnostic model views as well as room/scene views.
    projection.m[0] = -projection.m[0];

    // Geometry remains in native Azel game space. Debug framing is purely a
    // view transform: translate the model/scene center to the origin, orbit
    // it, then place the camera far enough away to fit it.
    return viewerMul(
        viewerMul(
            viewerMul(
                viewerMul(
                    centerToOrigin,
                    yaw),
                pitch),
            camera),
        projection);
}

static void computeDebugFrame(
    const std::vector<azel::DebugColorVertex>& vertices,
    float outCenter[3],
    float& outDistance)
{
    if (vertices.empty()) {
        outCenter[0] = outCenter[1] = outCenter[2] = 0.0f;
        outDistance = 3.0f;
        return;
    }

    float minV[3] = {
        vertices[0].x,
        vertices[0].y,
        vertices[0].z
    };
    float maxV[3] = {
        vertices[0].x,
        vertices[0].y,
        vertices[0].z
    };

    for (const auto& v : vertices) {
        minV[0] = std::min(minV[0], v.x);
        minV[1] = std::min(minV[1], v.y);
        minV[2] = std::min(minV[2], v.z);
        maxV[0] = std::max(maxV[0], v.x);
        maxV[1] = std::max(maxV[1], v.y);
        maxV[2] = std::max(maxV[2], v.z);
    }

    for (unsigned int i = 0; i < 3; ++i)
        outCenter[i] = (minV[i] + maxV[i]) * 0.5f;

    float radiusSq = 0.0f;
    for (const auto& v : vertices) {
        const float dx = v.x - outCenter[0];
        const float dy = v.y - outCenter[1];
        const float dz = v.z - outCenter[2];
        radiusSq = std::max(
            radiusSq,
            dx*dx + dy*dy + dz*dz);
    }

    const float radius =
        std::max(std::sqrt(radiusSq), 0.01f);

    float xScale = 1.0f;
    float yScale = 1.0f;
    azelProjectionScales(
        80.0f,
        0u,
        xScale,
        yScale);

    // Keep a little margin and account for the bounding sphere extending
    // toward the camera. This changes only camera distance, never model scale.
    outDistance =
        radius +
        radius * std::max(xScale, yScale) / 0.72f;
}

struct ViewerScreenPoint
{
    float x = 0.0f;
    float y = 0.0f;
    bool valid = false;
};

struct GouraudQuadPrep
{
    bool visible = false;
    ViewerScreenPoint screen[4]{};
};

static std::vector<GouraudQuadPrep> g_liveTownGouraudPrep;
static const azel::DebugColorVertex* g_liveTownGouraudPrepVertices = nullptr;
static std::size_t g_liveTownGouraudPrepPolygonCount = 0;
static bool g_liveTownGouraudPrepValid = false;
#if LAGI_NATIVE_OCCLUSION_AUDIT
// Mask is intentionally separate from Gouraud visibility. Only audit
// counters may consume it; the renderer still lights and draws every quad.
static std::vector<std::uint8_t> g_nativeOcclusionMask;
static std::uint64_t g_nativeOcclusionPublication=0;
static bool g_nativeOcclusionReady=false;
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
using OcclusionClipCorners=std::array<std::array<float,4>,4>;
static std::vector<OcclusionClipCorners> g_nativeOcclusionClipCorners;
static bool g_nativeOcclusionCaptureClip=false;
#endif
#endif

static int viewerRenderWidth()
{
    return g_halfResolution ? (kWidth / 2) : kWidth;
}

static int viewerRenderHeight()
{
    return g_halfResolution ? (kHeight / 2) : kHeight;
}

extern "C" int lagiVdp1BackgroundHalfWidth()
{
    // Invert the horizontal transform used for native distorted sprites.
    const int denominator = 4 * viewerRenderHeight();
    return (176 * 3 * viewerRenderWidth() + denominator - 1) / denominator;
}
static int viewerRenderPitch()
{
    return g_halfResolution ? 512 : 1024;
}

static ViewerScreenPoint projectViewerPoint(
    const ViewerMat4& wvp,
    const azel::DebugColorVertex& v)
{
    // Shader uses mul(float4(position,1), wvp): row-vector convention.
    const float clipX =
        v.x * wvp.m[0] + v.y * wvp.m[4] +
        v.z * wvp.m[8] + wvp.m[12];
    const float clipY =
        v.x * wvp.m[1] + v.y * wvp.m[5] +
        v.z * wvp.m[9] + wvp.m[13];
    const float clipW =
        v.x * wvp.m[3] + v.y * wvp.m[7] +
        v.z * wvp.m[11] + wvp.m[15];

    if (clipW <= 0.00001f)
        return {};

    const float ndcX = clipX / clipW;
    const float ndcY = clipY / clipW;

    ViewerScreenPoint out{};
    out.x = (ndcX * 0.5f + 0.5f) *
        static_cast<float>(viewerRenderWidth());
    out.y = (0.5f - ndcY * 0.5f) *
        static_cast<float>(viewerRenderHeight());
    out.valid = true;
    return out;
}

// Conservative homogeneous clip test for the Vita backend. This does not
// replace Azel's town visibility/LOD pipeline: Azel has already selected the
// cells, objects and models that reach this point. It only avoids referencing
// a submitted quad when all four of its corners are outside the same hardware
// clip plane, which is equivalent to work GXM would otherwise discard later.
static std::uint8_t viewerClipOutcode(
    const ViewerMat4& wvp,
    const azel::DebugColorVertex& v)
{
    const float clipX =
        v.x * wvp.m[0] + v.y * wvp.m[4] +
        v.z * wvp.m[8] + wvp.m[12];
    const float clipY =
        v.x * wvp.m[1] + v.y * wvp.m[5] +
        v.z * wvp.m[9] + wvp.m[13];
    const float clipZ =
        v.x * wvp.m[2] + v.y * wvp.m[6] +
        v.z * wvp.m[10] + wvp.m[14];
    const float clipW =
        v.x * wvp.m[3] + v.y * wvp.m[7] +
        v.z * wvp.m[11] + wvp.m[15];

    std::uint8_t out = 0;
    if (clipX < -clipW) out |= 1u << 0; // left
    if (clipX >  clipW) out |= 1u << 1; // right
    if (clipY < -clipW) out |= 1u << 2; // bottom
    if (clipY >  clipW) out |= 1u << 3; // top
    if (clipZ <  0.0f)  out |= 1u << 4; // near (GXM/D3D-style 0..W Z)
    if (clipZ >  clipW) out |= 1u << 5; // far
    return out;
}

static void prepareLiveTownGouraudVisibility(const ViewerMat4& wvp)
{
    const std::uint64_t prepStartUs = sceKernelGetProcessTimeWide();
    static const unsigned int cornerVertex[4] = {0u, 1u, 2u, 5u};
    const std::size_t polygonCount =
        g_sceneCpuMesh.polygonRecords.size();

    g_liveTownGouraudPrep.assign(polygonCount, GouraudQuadPrep{});
#if LAGI_NATIVE_OCCLUSION_AUDIT && LAGI_NATIVE_OCCLUSION_FAST_AUDIT
    if(g_nativeOcclusionCaptureClip)
        g_nativeOcclusionClipCorners.resize(polygonCount);
#endif
    g_liveTownGouraudPrepVertices = g_sceneCpuMesh.vertices.data();
    g_liveTownGouraudPrepPolygonCount = polygonCount;
    g_liveTownGouraudPrepValid =
        polygonCount != 0u &&
        g_sceneCpuMesh.vertices.size() == polygonCount * 6u;
    g_profileGouraudVisibleQuads = 0u;
    g_profileGouraudTotalQuads = static_cast<unsigned int>(polygonCount);

    if (!g_liveTownGouraudPrepValid) {
        g_profileGouraudPrepUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - prepStartUs);
        return;
    }

    for (std::size_t p = 0; p < polygonCount; ++p) {
        auto& prep = g_liveTownGouraudPrep[p];
        bool projectable = true;
        std::uint8_t sharedOutcode = 0x3Fu;

        for (unsigned int corner = 0; corner < 4u; ++corner) {
            const auto& v = g_sceneCpuMesh.vertices[
                p * 6u + cornerVertex[corner]];
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
            // One nonprojectable corner rejects the whole quad in the
            // original policy. No other corner's clip result can revive it.
            const float clipW =
                v.x * wvp.m[3] + v.y * wvp.m[7] +
                v.z * wvp.m[11] + wvp.m[15];
            if (clipW <= 0.00001f) {
                projectable = false;
                break;
            }
#endif
            const float clipX =
                v.x * wvp.m[0] + v.y * wvp.m[4] +
                v.z * wvp.m[8] + wvp.m[12];
            const float clipY =
                v.x * wvp.m[1] + v.y * wvp.m[5] +
                v.z * wvp.m[9] + wvp.m[13];
            const float clipZ =
                v.x * wvp.m[2] + v.y * wvp.m[6] +
                v.z * wvp.m[10] + wvp.m[14];
#if !LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
            const float clipW =
                v.x * wvp.m[3] + v.y * wvp.m[7] +
                v.z * wvp.m[11] + wvp.m[15];
#endif

#if LAGI_NATIVE_OCCLUSION_AUDIT && LAGI_NATIVE_OCCLUSION_FAST_AUDIT
            if(g_nativeOcclusionCaptureClip)
                g_nativeOcclusionClipCorners[p][corner]={clipX,clipY,clipZ,clipW};
#endif
            std::uint8_t outcode = 0u;
            if (clipX < -clipW) outcode |= 1u << 0;
            if (clipX >  clipW) outcode |= 1u << 1;
            if (clipY < -clipW) outcode |= 1u << 2;
            if (clipY >  clipW) outcode |= 1u << 3;
            if (clipZ <  0.0f)  outcode |= 1u << 4;
            if (clipZ >  clipW) outcode |= 1u << 5;
            sharedOutcode &= outcode;

#if !LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
            if (clipW <= 0.00001f) {
                projectable = false;
                continue;
            }
#endif
        }

        prep.visible = projectable && sharedOutcode == 0u;
        if (prep.visible)
            ++g_profileGouraudVisibleQuads;
    }

    g_profileGouraudPrepUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - prepStartUs);
}

#if LAGI_NATIVE_OCCLUSION_AUDIT
static bool projectNativeAuditQuad(const ViewerMat4& wvp,std::size_t p,neptune::OcclusionQuad& q)
{
    const auto* v=g_sceneCpuMesh.vertices.data()+p*6u;
    float x[9],y[9],z[9];
    // Match the existing FULL subdivision topology and midpoint order,
    // not an unsplit quad or a loose world bounding box.
    fillMidpointGrid3x3(v[0].x,v[1].x,v[2].x,v[5].x,x);
    fillMidpointGrid3x3(v[0].y,v[1].y,v[2].y,v[5].y,y);
    fillMidpointGrid3x3(v[0].z,v[1].z,v[2].z,v[5].z,z);
    for(unsigned i=0;i<9;++i) {
        const auto clip=[&](unsigned k) {
            return double(x[i])*wvp.m[k]+double(y[i])*wvp.m[k+4]+
                double(z[i])*wvp.m[k+8]+wvp.m[k+12];
        };
        const auto w=clip(3),cz=clip(2);
        if(!std::isfinite(w)||w<=0.00001||!std::isfinite(cz)||
            cz<0||cz>w)return false;
        const auto nx=clip(0)/w,ny=clip(1)/w;
        if(!std::isfinite(nx)||!std::isfinite(ny))return false;
        q[i]={(nx*0.5+0.5)*neptune::OcclusionAuditGrid::width,
            (0.5-ny*0.5)*neptune::OcclusionAuditGrid::height,cz/w};
    }
    return true;
}

#if LAGI_NATIVE_COARSE_AUDIT
#include "neptune_coarse_audit.inc"
static void measureCoarsePipeline(const CoarseSample&);
#endif

static void auditNativeOcclusion(const ViewerMat4& wvp)
{
    g_nativeOcclusionReady=false;
    const auto started=sceKernelGetProcessTimeWide();
    const auto count=g_sceneCpuMesh.polygonRecords.size();
    const auto skip=[](const char* reason) {
        logging::writef("[NativeOcclusionSkip] publication=%llu scene=%u reason=%s applied=0\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            unsigned(g_sceneGameMode),reason);
    };
    if(!g_liveTownGouraudPrepValid || !g_sceneSubmissionPolygonPrefix ||
        *g_sceneSubmissionPolygonPrefix>count ||
        g_sceneCpuMesh.polygonTextureIndices.size()!=count ||
        count>neptune::kSubdivisionMaxQuads ||
        g_residentVdp1Model!=ResidentVdp1Model::LiveTown ||
        !g_vdp1TexturedReady || !lagi::native_scene_depth_mode(g_sceneGameMode)) {
        skip("unproven-native-layout");return;
    }
    const auto& sources=azel_bridge::published_submissions();
    // Classification is recomputed from this publication. No cached task,
    // texture or scene pointer participates in visibility decisions.
    static std::vector<std::uint8_t> eligible,ordered;
    eligible.assign(count,0u);
    ordered.assign(count,0u);
    for(const auto& range:g_liveTownMeshRanges) {
        if(range.first>count || range.count>count-range.first) {
            skip("ordered-range");return;
        }
        std::fill_n(ordered.begin()+range.first,range.count,1u);
    }
    unsigned ordinary=0,staticCandidates=0,rejectMaterial=0,rejectOrder=0,
        rejectSource=0,rejectProjection=0,occluders[2]{},nonConvex=0,
        rejectTexture=0,rejectOpacity=0,rejectPmod=0,unrangedVisible=0;
    for(std::size_t p=*g_sceneSubmissionPolygonPrefix;p<count;++p)
        unrangedVisible+=unsigned(g_liveTownGouraudPrep[p].visible);
    for(const auto& range:g_sceneSubmissionRanges) {
        if(range.azelOrder>=sources.size() || range.first>*g_sceneSubmissionPolygonPrefix ||
            range.count>*g_sceneSubmissionPolygonPrefix-range.first) {
            skip("submission-range");return;
        }
        const auto& sub=sources[range.azelOrder];
        for(auto p=range.first;p<range.first+range.count;++p) {
            if(!g_liveTownGouraudPrep[p].visible)continue;
            // Deliberately exclude billboards, shadows, unusual local
            // origins and unproven command/texture classes. These are not
            // safe opaque occluders merely because they write depth.
            if(!sub.state.hasModelMatrix || sub.state.billboard ||
                sub.nativeTownShadow || sub.state.localCoordinatesX!=176 ||
                sub.state.localCoordinatesY!=112) {++rejectSource;continue;}
            const auto& record=g_sceneCpuMesh.polygonRecords[p];
            const auto ti=g_sceneCpuMesh.polygonTextureIndices[p];
            if(ordered[p] || (record.cmdPmod&0x0100u) ||
                lagi::vdp1_half_transparent(record.cmdPmod)
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
                || (p<g_groundEffectBiasPolygons.size() && g_groundEffectBiasPolygons[p])
#endif
                ) {++rejectOrder;continue;}
            if(ti>=g_vdp1GpuTextures.size()) {++rejectMaterial;++rejectTexture;continue;}
            const auto& t=g_vdp1GpuTextures[ti];
            const auto colorMode=record.cmdPmod&7u;
            if(!t.data || !t.width || !t.height) {
                ++rejectMaterial;++rejectTexture;continue;
            }
            if(!t.opaque || t.mesh) {++rejectMaterial;++rejectOpacity;continue;}
            if(t.cmdPmod!=record.cmdPmod || (colorMode!=0u && colorMode!=4u)) {
                ++rejectMaterial;++rejectPmod;continue;
            }
            eligible[p]=1u;
            ++ordinary;
            if(p<g_liveTownStaticPolygonCount && !sub.state.dynamic &&
                !sub.state.animatedColorCount) {
                eligible[p]=2u;
                ++staticCandidates;
            }
        }
    }
    if(ordinary+rejectMaterial+rejectOrder+rejectSource+unrangedVisible!=
        g_profileGouraudVisibleQuads) {
        skip("visibility-accounting");return;
    }
    static neptune::OcclusionAuditGrid grids[2];
    const auto enabled=[](unsigned k) {
        return LAGI_NATIVE_OCCLUSION_WINDING==0 ||
            LAGI_NATIVE_OCCLUSION_WINDING==(k?1:-1);
    };
    bool cacheHit=false;
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
    // The grid depends on exact projected source geometry and eligible
    // membership, not on NPC animation, light colors or task addresses.
    // Compare complete keys, never a hash or approximate camera equality.
    static std::vector<std::uint32_t> key,retainedKey;
    static bool retainedValid=false;
    static unsigned retainedOccluders[2]{},retainedProjection=0,retainedNonConvex=0;
    key.clear();
    const auto word=[&](float f) {
        std::uint32_t bits;std::memcpy(&bits,&f,sizeof(bits));key.push_back(bits);
    };
    for(float f:wvp.m)word(f);
    key.push_back(unsigned(g_sceneGameMode));
    key.push_back(unsigned(viewerRenderWidth()));
    key.push_back(unsigned(viewerRenderHeight()));
    key.push_back(unsigned(g_liveTownStaticPolygonCount));
    for(std::size_t p=0;p<count;++p)if(eligible[p]==2u) {
        key.push_back(unsigned(p));
        const auto* v=g_sceneCpuMesh.vertices.data()+p*6u;
        for(unsigned c:{0u,1u,2u,5u}) {word(v[c].x);word(v[c].y);word(v[c].z);}
    }
    cacheHit=retainedValid && key==retainedKey;
    if(cacheHit) {
        for(unsigned k=0;k<2;++k) {
            grids[k].restartQueries();occluders[k]=retainedOccluders[k];
        }
        rejectProjection=retainedProjection;nonConvex=retainedNonConvex;
    }
#endif
    if(!cacheHit)for(auto& grid:grids)grid.clear();
    g_nativeOcclusionMask.assign(count,0u);
    const auto project=[&](std::size_t p,neptune::OcclusionQuad& q) {
        return projectNativeAuditQuad(wvp,p,q);
    };
    // Keep both winding hypotheses separate. GXM viewport/cull convention
    // and GPU depth/subpixel precision have not been certified. This also
    // models final opaque coverage, NOT command-order-safe early removal.
    if(!cacheHit)for(std::size_t p=0;p<count;++p)if(eligible[p]==2u) {
        neptune::OcclusionQuad q;
        if(!project(p,q)){++rejectProjection;continue;}
        const auto sign=neptune::OcclusionAuditGrid::winding(q);
        if(!sign){++nonConvex;continue;}
        const unsigned k=sign>0?1u:0u;
        if(enabled(k) && !grids[k].exhausted() &&
            grids[k].rasterize(q,sign,LAGI_NATIVE_OCCLUSION_FAST_AUDIT!=0))
            ++occluders[k];
    }
    if(!cacheHit)for(unsigned k=0;k<2;++k)if(enabled(k))grids[k].buildHierarchy();
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
    if(!cacheHit) {
        retainedValid=true;
        for(unsigned k=0;k<2;++k) {
            if(enabled(k) && grids[k].exhausted())retainedValid=false;
            retainedOccluders[k]=occluders[k];
        }
        retainedProjection=rejectProjection;retainedNonConvex=nonConvex;
        if(retainedValid)retainedKey=key;
    }
#endif
    const auto rasterEnd=sceKernelGetProcessTimeWide();
    unsigned queried=0,rejectTargetProjection=0,hidden[2]{};
    neptune::OcclusionAuditGrid::TileMap hiddenMaps[2]{};
    for(auto& map:hiddenMaps) {
        map.fill('.');
        map.back()='\0';
    }
    unsigned rangeTests=0,rangeHits=0,rangeQuads=0,referenceTargets=0;
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
    static std::vector<neptune::OcclusionQuad> targets;
    static std::vector<std::uint8_t> validTargets,rangeMasks;
    targets.resize(count);validTargets.assign(count,0u);rangeMasks.assign(count,0u);
    const auto sharedProject=[&](std::size_t p,neptune::OcclusionQuad& q) {
        if(p>=g_nativeOcclusionClipCorners.size())return false;
        const auto& c=g_nativeOcclusionClipCorners[p];
        // Homogeneous interpolation is linear before perspective divide.
        // This is an audit estimate, not an exact GPU rounding proof.
        // Reject near-plane or far-plane uncertainty and let reference
        // projection handle these cases. Never use this to change rendering.
        float clip[4][9];
        for(unsigned k=0;k<4;++k)
            fillMidpointGrid3x3(c[0][k],c[1][k],c[2][k],c[3][k],clip[k]);
        for(unsigned i=0;i<9;++i) {
            const float w=clip[3][i],z=clip[2][i];
            if(!std::isfinite(w)||w<=0.001f||!std::isfinite(z)||
                z<=w*0.0001f||z>=w*0.9999f)return false;
            const float inv=1.f/w;
            const float x=clip[0][i]*inv,y=clip[1][i]*inv;
            if(!std::isfinite(x)||!std::isfinite(y))return false;
            q[i]={(double(x)*0.5+0.5)*neptune::OcclusionAuditGrid::width,
                (0.5-double(y)*0.5)*neptune::OcclusionAuditGrid::height,
                double(z*inv)};
        }
        return true;
    };
    for(std::size_t p=0;p<count;++p)if(eligible[p]) {
        auto& q=targets[p];
        if(!sharedProject(p,q)) {
            ++referenceTargets;
            if(!project(p,q)){++rejectTargetProjection;continue;}
        }
        validTargets[p]=1u;
    }
    // Query an enclosing rectangle for a submission's eligible targets.
    // If it fails, query individual polygons. This cannot remove actual
    // geometry and does not assume that a submission is a whole actor.
    for(const auto& range:g_sceneSubmissionRanges) {
        double lx=1.e6,ly=1.e6,hx=-1.e6,hy=-1.e6,z=1.;
        unsigned n=0;
        bool bounded=true;
        for(auto p=range.first;p<range.first+range.count;++p)if(eligible[p]) {
            if(!validTargets[p]){bounded=false;break;}
            ++n;
            for(const auto& v:targets[p]) {
                lx=std::min(lx,v.x);ly=std::min(ly,v.y);
                hx=std::max(hx,v.x);hy=std::max(hy,v.y);
                z=std::min(z,v.z);
            }
        }
        if(!bounded||n<4)continue;
        neptune::OcclusionQuad bounds{};
        for(unsigned i=0;i<9;++i)
            bounds[i]={i%2?hx:lx,i%3?hy:ly,z};
        for(unsigned k=0;k<2;++k)if(enabled(k)) {
            ++rangeTests;
            if(!grids[k].hidden(bounds))continue;
            ++rangeHits;rangeQuads+=n;
            for(auto p=range.first;p<range.first+range.count;++p)
                if(validTargets[p])rangeMasks[p]|=std::uint8_t(1u<<k);
        }
    }
#endif
    for(std::size_t p=0;p<count;++p)if(eligible[p]) {
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
        if(!validTargets[p])continue;
        const auto& q=targets[p];
#else
        neptune::OcclusionQuad q;
        if(!project(p,q)){++rejectTargetProjection;continue;}
#endif
        ++queried;
        for(unsigned k=0;k<2;++k)if(enabled(k) &&
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
            ((rangeMasks[p]&(1u<<k)) ||
#endif
             grids[k].hidden(q)
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
            )
#endif
            ) {
            g_nativeOcclusionMask[p]|=std::uint8_t(1u<<k);
            ++hidden[k];
            neptune::OcclusionAuditGrid::markHiddenTiles(q,hiddenMaps[k]);
        }
    }
    g_nativeOcclusionPublication=azel_bridge::published_frame_number();
    g_nativeOcclusionReady=true;
    const auto elapsed=sceKernelGetProcessTimeWide()-started;
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
    // Same publication reference, not a comparison between camera captures.
    // Keep its extra cost separate; never promote the fast estimate to a
    // GPU certificate, even when every sampled decision agrees.
    static unsigned referenceCadence=0;
    if(referenceCadence++%8u==0u) {
        const auto verifyStart=sceKernelGetProcessTimeWide();
        static neptune::OcclusionAuditGrid reference[2];
        for(auto& grid:reference)grid.clear();
        for(std::size_t p=0;p<count;++p)if(eligible[p]==2u) {
            neptune::OcclusionQuad q;
            if(!project(p,q))continue;
            const int sign=neptune::OcclusionAuditGrid::winding(q);
            if(!sign)continue;
            const unsigned k=sign>0?1u:0u;
            if(enabled(k)&&!reference[k].exhausted())
                reference[k].rasterize(q,sign);
        }
        for(unsigned k=0;k<2;++k)if(enabled(k))reference[k].buildHierarchy();
        unsigned referenceHidden[2]{},fastOnly[2]{},referenceOnly[2]{};
        for(std::size_t p=0;p<count;++p)if(eligible[p]) {
            neptune::OcclusionQuad q;
            const bool projected=project(p,q);
            for(unsigned k=0;k<2;++k)if(enabled(k)) {
                const bool old=projected && reference[k].hidden(q);
                const bool fast=(g_nativeOcclusionMask[p]&(1u<<k))!=0;
                referenceHidden[k]+=unsigned(old);
                fastOnly[k]+=unsigned(fast&&!old);
                referenceOnly[k]+=unsigned(old&&!fast);
            }
        }
        const auto verifyUs=sceKernelGetProcessTimeWide()-verifyStart;
        for(unsigned k=0;k<2;++k)if(enabled(k))
            logging::writef("[NativeOcclusionReference] publication=%llu scene=%u winding=%d coverageEqual=%u referenceHidden=%u fastHidden=%u fastOnly=%u referenceOnly=%u referenceExhausted=%u fastExhausted=%u referenceUs=%u applied=0\n",
                static_cast<unsigned long long>(g_nativeOcclusionPublication),
                unsigned(g_sceneGameMode),k?1:-1,
                unsigned(reference[k].sameCoverage(grids[k])),referenceHidden[k],
                hidden[k],fastOnly[k],referenceOnly[k],unsigned(reference[k].exhausted()),
                unsigned(grids[k].exhausted()),unsigned(verifyUs));
    }
#endif
    logging::writef("[NativeOcclusionFastPerf] publication=%llu scene=%u cacheHit=%u rangeTests=%u rangeHits=%u rangeQuads=%u referenceTargets=%u fast=%u winding=%d applied=0\n",
        static_cast<unsigned long long>(g_nativeOcclusionPublication),unsigned(g_sceneGameMode),
        unsigned(cacheHit),rangeTests,rangeHits,rangeQuads,referenceTargets,
        unsigned(LAGI_NATIVE_OCCLUSION_FAST_AUDIT),int(LAGI_NATIVE_OCCLUSION_WINDING));
    logging::writef("[NativeOcclusionEligibility] publication=%llu scene=%u visible=%u eligible=%u unranged=%u source=%u order=%u texture=%u opacity=%u pmod=%u targetProjection=%u\n",
        static_cast<unsigned long long>(g_nativeOcclusionPublication),unsigned(g_sceneGameMode),
        g_profileGouraudVisibleQuads,ordinary,unrangedVisible,rejectSource,rejectOrder,
        rejectTexture,rejectOpacity,rejectPmod,rejectTargetProjection);
    for(unsigned k=0;k<2;++k)if(enabled(k)) {
        logging::writef("[NativeOcclusionAudit] publication=%llu scene=%u winding=%d grid=120x68 visible=%u eligible=%u staticCandidates=%u rejectMaterial=%u rejectOrder=%u rejectSource=%u rejectProjection=%u nonConvex=%u occluders=%u coveredCells=%u coveredTiles=%u queried=%u hidden=%u tested=%u exhausted=%u buildUs=%u queryUs=%u totalUs=%u applied=0\n",
            static_cast<unsigned long long>(g_nativeOcclusionPublication),
            unsigned(g_sceneGameMode),k?1:-1,g_profileGouraudVisibleQuads,
            ordinary,staticCandidates,rejectMaterial,rejectOrder,rejectSource,
            rejectProjection,nonConvex,occluders[k],grids[k].coveredCells(),
            grids[k].coveredTiles(),queried,hidden[k],grids[k].tested(),
            unsigned(grids[k].exhausted()),unsigned(rasterEnd-started),
            unsigned(elapsed-(rasterEnd-started)),unsigned(elapsed));
        const auto coverage=grids[k].coverageMap();
        logging::writef("[NativeOcclusionCoverage] publication=%llu winding=%d tiles=15x9 coverage=%s targets=%s\n",
            static_cast<unsigned long long>(g_nativeOcclusionPublication),
            k?1:-1,coverage.data(),hiddenMaps[k].data());
    }
}
#endif

// The GPU subdivision path needs only homogeneous clip visibility. Recover
// screen payload lazily for the nonsubdivided Gouraud fallback, preserving
// the original reciprocal/multiply order rather than changing its rounding.
static void projectLiveTownGouraudScreen(const ViewerMat4& wvp,
    std::size_t polygon, GouraudQuadPrep& prep)
{
    if (!prep.visible || prep.screen[0].valid)
        return;
    static const unsigned int cornerVertex[4] = {0u, 1u, 2u, 5u};
    for (unsigned corner = 0; corner < 4u; ++corner) {
        const auto& v = g_sceneCpuMesh.vertices[polygon * 6u + cornerVertex[corner]];
        const float clipX = v.x*wvp.m[0] + v.y*wvp.m[4] + v.z*wvp.m[8] + wvp.m[12];
        const float clipY = v.x*wvp.m[1] + v.y*wvp.m[5] + v.z*wvp.m[9] + wvp.m[13];
        const float clipW = v.x*wvp.m[3] + v.y*wvp.m[7] + v.z*wvp.m[11] + wvp.m[15];
        const float invW = 1.0f / clipW;
        prep.screen[corner].x = (clipX * invW * 0.5f + 0.5f) * static_cast<float>(viewerRenderWidth());
        prep.screen[corner].y = (0.5f - clipY * invW * 0.5f) * static_cast<float>(viewerRenderHeight());
        prep.screen[corner].valid = true;
    }
}

static void generateAzelFalloff(
    std::uint32_t r4,
    std::uint32_t r5,
    std::uint32_t r6,
    std::int16_t out[32][3])
{
    auto s8 = [](std::uint32_t value) -> std::int32_t {
        return static_cast<std::int8_t>(value & 0xFFu);
    };

    std::int32_t r9t =
        0x8421 * (s8(r5) - s8(r6));
    std::int32_t r10t =
        0x8421 * (s8(r5 >> 8) - s8(r6 >> 8));
    std::int32_t r11t =
        0x8421 * (s8(r5 >> 16) - s8(r6 >> 16));

    std::int32_t r1t =
        0x84210 * (s8(r6) - s8(r4));
    std::int32_t r5t = s8(r4) << 24;
    std::int32_t r2t =
        0x84210 * (s8(r6 >> 8) - s8(r4 >> 8));
    std::int32_t r6t = s8(r4 >> 8) << 24;
    std::int32_t r3t =
        0x84210 * (s8(r6 >> 16) - s8(r4 >> 16));
    std::int32_t r7t = s8(r4 >> 16) << 24;

    for (int i = 0; i < 32; ++i) {
        out[i][0] =
            static_cast<std::int16_t>(
                static_cast<std::uint32_t>(r5t) >> 16);
        out[i][1] =
            static_cast<std::int16_t>(
                static_cast<std::uint32_t>(r6t) >> 16);
        out[i][2] =
            static_cast<std::int16_t>(
                static_cast<std::uint32_t>(r7t) >> 16);

        r1t += r9t;
        r2t += r10t;
        r3t += r11t;

        r5t += r1t;
        r6t += r2t;
        r7t += r3t;
    }
}

static void generateViewerAzelFalloff(
    std::int16_t out[32][3])
{
    generateAzelFalloff(
        0x00030102u,
        0x00000000u,
        0x00000000u,
        out);
}

static void updateViewerAzelLighting()
{
    if (g_basicWingCpuMesh.lightingNormals.size() !=
            g_basicWingCpuMesh.polygons ||
        g_basicWingCpuMesh.gouraud555.size() !=
            g_basicWingCpuMesh.polygons)
        return;

    // Mirror the Basic Wing menu's actual Azel light setup:
    //     setupLight(0, 0, 0x10000, 0x161918)
    // setupLight stores the directional vector as -input >> 4, so the
    // camera-space light used by ComputeColorFromNormal is (0,0,-4096).
    // The RGB channel ordering below matches Azel's reversed storage.
    constexpr int lightR = 0x18;
    constexpr int lightG = 0x19;
    constexpr int lightB = 0x16;

    static bool falloffReady = false;
    static std::int16_t falloffMap[32][3]{};
    if (!falloffReady) {
        generateViewerAzelFalloff(falloffMap);
        falloffReady = true;
    }

    const ViewerMat4 rotation =
        viewerMul(
            viewerRotationY(g_viewYaw),
            viewerRotationX(g_viewPitch));

    auto transformDirection = [&](float x, float y, float z) {
        struct V { float x, y, z; } out;
        out.x = x * rotation.m[0] +
                y * rotation.m[4] +
                z * rotation.m[8];
        out.y = x * rotation.m[1] +
                y * rotation.m[5] +
                z * rotation.m[9];
        out.z = x * rotation.m[2] +
                y * rotation.m[6] +
                z * rotation.m[10];
        const float lenSq =
            out.x * out.x + out.y * out.y + out.z * out.z;
        if (lenSq > 0.0000001f) {
            const float invLen = 1.0f / std::sqrt(lenSq);
            out.x *= invLen;
            out.y *= invLen;
            out.z *= invLen;
        }
        return out;
    };

    auto viewDepthForQuad = [&](unsigned int p) {
        const auto& v = g_basicWingCpuMesh.vertices[p * 6u];

        // The debug camera now frames native Azel game-space geometry by
        // translating the model bounds center in the view matrix rather than
        // rescaling the model itself.
        const float x =
            v.x - g_basicWingViewCenter[0];
        const float y =
            v.y - g_basicWingViewCenter[1];
        const float z0 =
            v.z - g_basicWingViewCenter[2];

        const float z =
            x * rotation.m[2] +
            y * rotation.m[6] +
            z0 * rotation.m[10] +
            g_viewDistance;
        return std::fabs(z);
    };

    for (unsigned int p = 0;
         p < g_basicWingCpuMesh.polygons; ++p) {
        // The dragon morph viewer uses a 16.0 far clip. Azel's
        // GetDistanceFalloff mapping with that setup is effectively two
        // falloff-table entries per view-space unit:
        // index = clamp(floor(depth * 2), 0, 31).
        const int falloffIndex =
            std::max(
                0,
                std::min(
                    31,
                    static_cast<int>(
                        viewDepthForQuad(p) * 2.0f)));

        const int fallR = falloffMap[falloffIndex][0];
        const int fallG = falloffMap[falloffIndex][1];
        const int fallB = falloffMap[falloffIndex][2];

        for (unsigned int corner = 0; corner < 4; ++corner) {
            const auto& source =
                g_basicWingCpuMesh.lightingNormals[p].corner[corner];

            // Keep the light fixed relative to the camera by rotating the
            // posed model-space normal into view space every frame.
            const auto n =
                transformDirection(source[0], source[1], source[2]);

            // Azel's camera-space light vector is (0,0,-4096). With a
            // normalized normal represented at Saturn scale 4096, the high
            // word of the fixed-point dot is approximately 256 * max(-Nz,0).
            const float dot = std::max(0.0f, -n.z);
            const int dotHi =
                static_cast<int>(dot * 256.0f);

            int accum[3] = {fallR, fallG, fallB};
            if (dotHi > 0) {
                accum[0] += lightR * dotHi;
                accum[1] += lightG * dotHi;
                accum[2] += lightB * dotHi;
            }

            for (int channel = 0; channel < 3; ++channel) {
                accum[channel] =
                    std::max(0, std::min(0x1F00, accum[channel]));
                const int gouraud5 =
                    (accum[channel] >> 8) & 0x1F;
                g_basicWingCpuMesh.gouraud555[p]
                    .corner[corner][channel] =
                    (static_cast<float>(gouraud5) - 16.0f) /
                    31.0f;
            }
        }
    }
}

static void updateStaticRoomAzelLighting(bool authenticDepth)
{
    if (!g_staticRoomCpuReady ||
        !g_staticRoomCpuMesh.lightingValid ||
        g_staticRoomCpuMesh.gouraud555.size() !=
            g_staticRoomCpuMesh.polygons)
        return;

    std::int16_t falloffMap[32][3]{};
    generateAzelFalloff(
        g_staticRoomCpuMesh.lightFalloff[0],
        g_staticRoomCpuMesh.lightFalloff[1],
        g_staticRoomCpuMesh.lightFalloff[2],
        falloffMap);

    float cameraForward[3] = {
        g_staticRoomCpuMesh.cameraTarget[0] -
            g_staticRoomCpuMesh.cameraPosition[0],
        g_staticRoomCpuMesh.cameraTarget[1] -
            g_staticRoomCpuMesh.cameraPosition[1],
        g_staticRoomCpuMesh.cameraTarget[2] -
            g_staticRoomCpuMesh.cameraPosition[2]
    };
    const float forwardLenSq =
        cameraForward[0]*cameraForward[0] +
        cameraForward[1]*cameraForward[1] +
        cameraForward[2]*cameraForward[2];
    if (forwardLenSq > 0.0000001f) {
        const float inv = 1.0f / std::sqrt(forwardLenSq);
        cameraForward[0] *= inv;
        cameraForward[1] *= inv;
        cameraForward[2] *= inv;
    }

    auto falloffIndexForQuad = [&](unsigned int p) {
        if (!authenticDepth ||
            !g_staticRoomCpuMesh.cameraValid ||
            g_staticRoomCpuMesh.worldVertices.size() <
                (p * 6u + 1u))
            return 0;

        const auto& v =
            g_staticRoomCpuMesh.worldVertices[p * 6u];

        const float dx =
            v.x - g_staticRoomCpuMesh.cameraPosition[0];
        const float dy =
            v.y - g_staticRoomCpuMesh.cameraPosition[1];
        const float dz =
            v.z - g_staticRoomCpuMesh.cameraPosition[2];

        const float depth =
            std::fabs(
                dx * cameraForward[0] +
                dy * cameraForward[1] +
                dz * cameraForward[2]);

        const std::int64_t rawDepth =
            static_cast<std::int64_t>(
                std::llround(depth * 65536.0f));

        // Match Azel drawObject() + GetDistanceFalloff():
        // computeViewDepth returns abs(viewZ) << 8, then GetDistanceFalloff
        // multiplies by oneOverFarClip256 and indexes the 32-entry table.
        const std::int64_t viewDepth =
            rawDepth << 8;
        const std::int64_t farRaw =
            static_cast<std::int64_t>(
                std::llround(
                    g_staticRoomCpuMesh.cameraFar * 65536.0f));
        if (farRaw <= 0)
            return 0;

        const std::int64_t oneOverFar =
            (static_cast<std::int64_t>(0x8000) << 16) /
            farRaw;
        const std::int64_t oneOverFar256 =
            oneOverFar << 8;
        std::int64_t scaledDepth =
            (viewDepth * oneOverFar256) >> 32;
        if (scaledDepth < 0)
            scaledDepth = 0;

        const int byteOffset =
            (static_cast<int>((scaledDepth << 1) >> 8)) & ~7;
        return std::max(0, std::min(31, byteOffset >> 3));
    };

    const int lightVector[3] = {
        static_cast<int>(std::lround(
            -g_staticRoomCpuMesh.lightDirection[0] * 4096.0f)),
        static_cast<int>(std::lround(
            -g_staticRoomCpuMesh.lightDirection[1] * 4096.0f)),
        static_cast<int>(std::lround(
            -g_staticRoomCpuMesh.lightDirection[2] * 4096.0f))
    };

    for (unsigned int p = 0;
         p < g_staticRoomCpuMesh.polygons; ++p) {
        const auto& record =
            g_staticRoomCpuMesh.polygonRecords[p];
        const unsigned int mode =
            (record.lightingControl >> 8) & 3u;

        auto& out = g_staticRoomCpuMesh.gouraud555[p];
        out = {};

        if (mode == 0u || record.lightingCount == 0u)
            continue;

        for (unsigned int corner = 0; corner < 4u; ++corner) {
            const unsigned int normalIndex =
                mode == 1u ? 0u : corner;
            if (normalIndex >= record.lightingCount)
                continue;

            const auto& lighting =
                record.lighting[normalIndex];

            int dotProduct =
                static_cast<int>(lighting.normal[0]) * lightVector[0] +
                static_cast<int>(lighting.normal[1]) * lightVector[1] +
                static_cast<int>(lighting.normal[2]) * lightVector[2];

            const int falloffIndex =
                falloffIndexForQuad(p);
            int accum[3] = {
                falloffMap[falloffIndex][0],
                falloffMap[falloffIndex][1],
                falloffMap[falloffIndex][2]
            };

            if (mode == 2u && lighting.hasColor) {
                accum[0] +=
                    static_cast<std::int16_t>(lighting.color[0]);
                accum[1] +=
                    static_cast<std::int16_t>(lighting.color[1]);
                accum[2] +=
                    static_cast<std::int16_t>(lighting.color[2]);
            }

            if (dotProduct > 0) {
                const int dotHi =
                    static_cast<int>(
                        static_cast<std::uint32_t>(
                            dotProduct) >> 16);
                accum[0] +=
                    static_cast<int>(
                        g_staticRoomCpuMesh.lightColor[0]) * dotHi;
                accum[1] +=
                    static_cast<int>(
                        g_staticRoomCpuMesh.lightColor[1]) * dotHi;
                accum[2] +=
                    static_cast<int>(
                        g_staticRoomCpuMesh.lightColor[2]) * dotHi;
            }

            for (int channel = 0; channel < 3; ++channel) {
                accum[channel] =
                    std::max(
                        0,
                        std::min(
                            0x1F00,
                            accum[channel]));
                const int gouraud5 =
                    (accum[channel] >> 8) & 0x1F;
                out.corner[corner][channel] =
                    (static_cast<float>(gouraud5) - 16.0f) /
                    31.0f;
            }
        }
    }
}

void toggle_debug_console()
{
    // Plain Select toggles only the lightweight performance HUD.
    if (!g_viewerReady)
        return;

    if (g_renderThreadStarted && g_renderFrameFreeSema >= 0)
        sceKernelWaitSema(g_renderFrameFreeSema, 1, nullptr);
    g_showThreadTimingOsd = !g_showThreadTimingOsd;
    if (g_renderThreadStarted && g_renderFrameFreeSema >= 0)
        sceKernelSignalSema(g_renderFrameFreeSema, 1);
}

void toggle_full_debug_screen()
{
    if (!g_viewerReady || !g_gxmProbeAttempted)
        return;

    if (g_renderThreadStarted && g_renderFrameFreeSema >= 0)
        sceKernelWaitSema(g_renderFrameFreeSema, 1, nullptr);

    g_debugVisible = !g_debugVisible;
    g_probeDisplayingGxm = !g_debugVisible;

    if (g_renderThreadStarted && g_renderFrameFreeSema >= 0)
        sceKernelSignalSema(g_renderFrameFreeSema, 1);
}

void show_game_presentation()
{
    // One-way handoff from the loading framebuffer to native GXM town
    // presentation. The old diagnostic screen is intentionally not toggled
    // back in during play.
    if (g_gxmProbeAttempted) {
        if (!g_viewerReady)
            return;
        g_debugVisible = false;
        g_probeDisplayingGxm = true;
        return;
    }

    g_gxmProbeAttempted = true;
    g_suppressGxmInitPassStatus = true;

    SceGxmInitializeParams params{};
    params.flags = 0;
    params.displayQueueMaxPendingCount = 1;
    params.displayQueueCallback = nullptr;
    params.displayQueueCallbackDataSize = 0;
    params.parameterBufferSize = SCE_GXM_DEFAULT_PARAMETER_BUFFER_SIZE;

    const int initResult = sceGxmInitialize(&params);
    if (initResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM INIT 0X%08X",
                      static_cast<unsigned int>(initResult));
        failure(line);
        return;
    }

    g_gxmInitialized = true;
    status("[PASS] GXM INITIALIZE", 0xFF80E0FFu);

    g_probeVdm = probeGpuAlloc(
        SCE_GXM_DEFAULT_VDM_RING_BUFFER_SIZE,
        SCE_GXM_MEMORY_ATTRIB_READ, &g_probeVdmUid);
    g_probeVertex = probeGpuAlloc(
        SCE_GXM_DEFAULT_VERTEX_RING_BUFFER_SIZE,
        SCE_GXM_MEMORY_ATTRIB_READ, &g_probeVertexUid);
    g_probeFragment = probeGpuAlloc(
        SCE_GXM_DEFAULT_FRAGMENT_RING_BUFFER_SIZE,
        SCE_GXM_MEMORY_ATTRIB_READ, &g_probeFragmentUid);

    unsigned int fragmentUsseOffset = 0;
    g_probeFragmentUsse = probeFragmentUsseAlloc(
        SCE_GXM_DEFAULT_FRAGMENT_USSE_RING_BUFFER_SIZE,
        &g_probeFragmentUsseUid, &fragmentUsseOffset);

    if (!g_probeVdm || !g_probeVertex || !g_probeFragment ||
        !g_probeFragmentUsse) {
        failure("[FAIL] GXM RING MEMORY");
        return;
    }

    status("[PASS] GXM RING MEMORY", 0xFF80E0FFu);

    g_probeContextHost = std::malloc(SCE_GXM_MINIMUM_CONTEXT_HOST_MEM_SIZE);
    if (!g_probeContextHost) {
        failure("[FAIL] GXM CONTEXT HOST MEM");
        return;
    }

    SceGxmContextParams contextParams{};
    contextParams.hostMem = g_probeContextHost;
    contextParams.hostMemSize = SCE_GXM_MINIMUM_CONTEXT_HOST_MEM_SIZE;
    contextParams.vdmRingBufferMem = g_probeVdm;
    contextParams.vdmRingBufferMemSize = SCE_GXM_DEFAULT_VDM_RING_BUFFER_SIZE;
    contextParams.vertexRingBufferMem = g_probeVertex;
    contextParams.vertexRingBufferMemSize = SCE_GXM_DEFAULT_VERTEX_RING_BUFFER_SIZE;
    contextParams.fragmentRingBufferMem = g_probeFragment;
    contextParams.fragmentRingBufferMemSize = SCE_GXM_DEFAULT_FRAGMENT_RING_BUFFER_SIZE;
    contextParams.fragmentUsseRingBufferMem = g_probeFragmentUsse;
    contextParams.fragmentUsseRingBufferMemSize =
        SCE_GXM_DEFAULT_FRAGMENT_USSE_RING_BUFFER_SIZE;
    contextParams.fragmentUsseRingBufferOffset = fragmentUsseOffset;

    const int contextResult =
        sceGxmCreateContext(&contextParams, &g_probeContext);
    if (contextResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM CONTEXT 0X%08X",
                      static_cast<unsigned int>(contextResult));
        failure(line);
        return;
    }

    status("[PASS] GXM CONTEXT", 0xFF80E0FFu);

    SceGxmRenderTargetParams rtParams{};
    rtParams.flags = 0;
    rtParams.width = kWidth;
    rtParams.height = kHeight;
    rtParams.scenesPerFrame = 1;
    rtParams.multisampleMode = kMultisampleMode;
    rtParams.multisampleLocations = 0;
    rtParams.driverMemBlock = -1;

    const int rtResult =
        sceGxmCreateRenderTarget(&rtParams, &g_probeRenderTarget);
    if (rtResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM TARGET 0X%08X",
                      static_cast<unsigned int>(rtResult));
        failure(line);
        std::printf("[GXM] sceGxmCreateRenderTarget failed: 0x%08X\n",
                    static_cast<unsigned int>(rtResult));
        return;
    }

    status("[PASS] GXM RENDER TARGET", 0xFF80E0FFu);

    SceGxmRenderTargetParams halfRtParams = rtParams;
    halfRtParams.width = viewerRenderWidth();
    halfRtParams.height = viewerRenderHeight();

    const int halfRtResult =
        sceGxmCreateRenderTarget(&halfRtParams, &g_probeRenderTargetHalf);
    if (halfRtResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM HALF TARGET 0X%08X",
                      static_cast<unsigned int>(halfRtResult));
        failure(line);
        return;
    }

    status("[PASS] GXM HALF RENDER TARGET", 0xFF80E0FFu);

    SceGxmRenderTargetParams movieRtParams = halfRtParams;
    movieRtParams.multisampleMode = SCE_GXM_MULTISAMPLE_NONE;
    const int movieRtResult =
        sceGxmCreateRenderTarget(&movieRtParams, &g_movieRenderTarget);
    if (movieRtResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM MOVIE TARGET 0X%08X",
                      static_cast<unsigned int>(movieRtResult));
        failure(line);
        return;
    }
    status("[PASS] GXM MOVIE TARGET NO-MSAA", 0xFF80E0FFu);

    SceGxmRenderTargetParams cinepakPresentationParams = movieRtParams;
    cinepakPresentationParams.width = kCinepakOutputWidth;
    cinepakPresentationParams.height = kCinepakOutputHeight;
    if (sceGxmCreateRenderTarget(
            &cinepakPresentationParams, &g_cinepakPresentationRenderTarget) < 0) {
        failure("[FAIL] GXM CINEPAK 640X368 TARGET");
        return;
    }

    SceGxmRenderTargetParams cinepakResolveRtParams = movieRtParams;
    cinepakResolveRtParams.width = kWidth / 2;
    cinepakResolveRtParams.height = kHeight / 2;
    if (sceGxmCreateRenderTarget(
            &cinepakResolveRtParams, &g_cinepakResolveRenderTarget) < 0) {
        failure("[FAIL] GXM CINEPAK RESOLVE TARGET");
        return;
    }

    SceGxmRenderTargetParams frontendHighRtParams = movieRtParams;
    frontendHighRtParams.width = kWidth;
    frontendHighRtParams.height = kHeight;
    const int frontendHighRtResult =
        sceGxmCreateRenderTarget(
            &frontendHighRtParams, &g_frontendHighRenderTarget);
    if (frontendHighRtResult < 0) {
        char line[78];
        std::snprintf(
            line, sizeof(line), "[FAIL] GXM FRONTEND 960X544 TARGET 0X%08X",
            static_cast<unsigned int>(frontendHighRtResult));
        failure(line);
        return;
    }
    status("[PASS] GXM FRONTEND 960X544 TARGET", 0xFF80E0FFu);

    SceGxmRenderTargetParams sceneRbg0RtParams = movieRtParams;
    sceneRbg0RtParams.width = kSceneRbg0Width;
    sceneRbg0RtParams.height = kSceneRbg0Height;
    if (sceGxmCreateRenderTarget(
            &sceneRbg0RtParams, &g_sceneRbg0RenderTarget) < 0) {
        failure("[FAIL] GXM RBG0 RESOLVE TARGET");
        return;
    }
    status("[PASS] GXM RBG0 352X224 TARGET", 0xFF80E0FFu);

    constexpr int gxmPitch = kGxmPitch;
    constexpr unsigned int colorBytes =
        static_cast<unsigned int>(gxmPitch * kHeight * sizeof(std::uint32_t));

    g_probeColorBuffer = static_cast<std::uint32_t*>(
        probeCdramAlloc(
            colorBytes,
            SCE_GXM_MEMORY_ATTRIB_READ | SCE_GXM_MEMORY_ATTRIB_WRITE,
            &g_probeColorUid));
    if (!g_probeColorBuffer) {
        failure("[FAIL] GXM COLOR MEMORY");
        return;
    }

    std::memset(g_probeColorBuffer, 0, colorBytes);

    const int colorResult = sceGxmColorSurfaceInit(
        &g_probeColorSurface,
        SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,
        SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
        kWidth, kHeight, gxmPitch, g_probeColorBuffer);
    if (colorResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM COLOR 0X%08X",
                      static_cast<unsigned int>(colorResult));
        failure(line);
        return;
    }

    const int halfColorResult = sceGxmColorSurfaceInit(
        &g_probeColorSurfaceHalf,
        SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,
        SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
        viewerRenderWidth(), viewerRenderHeight(), viewerRenderPitch(), g_probeColorBuffer);
    if (halfColorResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM HALF COLOR 0X%08X",
                      static_cast<unsigned int>(halfColorResult));
        failure(line);
        return;
    }

    const int movieColorResult = sceGxmColorSurfaceInit(
        &g_movieColorSurface,
        SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,
        SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
        viewerRenderWidth(), viewerRenderHeight(), viewerRenderPitch(), g_probeColorBuffer);
    if (movieColorResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM MOVIE COLOR 0X%08X",
                      static_cast<unsigned int>(movieColorResult));
        failure(line);
        return;
    }

    if (sceGxmColorSurfaceInit(
            &g_cinepakPresentationColorSurface,
            SCE_GXM_COLOR_FORMAT_A8B8G8R8, SCE_GXM_COLOR_SURFACE_LINEAR,
            SCE_GXM_COLOR_SURFACE_SCALE_NONE, SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
            kCinepakOutputWidth, kCinepakOutputHeight, kCinepakOutputWidth,
            g_probeColorBuffer) < 0) {
        failure("[FAIL] GXM CINEPAK 640X368 COLOR");
        return;
    }

    const int frontendHighColorResult = sceGxmColorSurfaceInit(
        &g_frontendHighColorSurface,
        SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,
        SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
        kWidth, kHeight, gxmPitch, g_probeColorBuffer);
    if (frontendHighColorResult < 0) {
        char line[78];
        std::snprintf(
            line, sizeof(line), "[FAIL] GXM FRONTEND 960X544 COLOR 0X%08X",
            static_cast<unsigned int>(frontendHighColorResult));
        failure(line);
        return;
    }

    if (sceGxmSyncObjectCreate(&g_probeSync) < 0) {
        failure("[FAIL] GXM SYNC OBJECT");
        return;
    }

    // Interactive viewer uses a second GXM scanout surface so the GPU never
    // redraws the buffer currently being scanned out.
    g_probeColorBuffer2 = static_cast<std::uint32_t*>(
        probeCdramAlloc(
            colorBytes,
            SCE_GXM_MEMORY_ATTRIB_READ | SCE_GXM_MEMORY_ATTRIB_WRITE,
            &g_probeColorUid2));
    if (!g_probeColorBuffer2) {
        failure("[FAIL] GXM COLOR MEMORY 2");
        return;
    }

    std::memset(g_probeColorBuffer2, 0, colorBytes);

    const int colorResult2 = sceGxmColorSurfaceInit(
        &g_probeColorSurface2,
        SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,
        SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
        kWidth, kHeight, gxmPitch, g_probeColorBuffer2);
    if (colorResult2 < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM COLOR2 0X%08X",
                      static_cast<unsigned int>(colorResult2));
        failure(line);
        return;
    }

    const int halfColorResult2 = sceGxmColorSurfaceInit(
        &g_probeColorSurfaceHalf2,
        SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,
        SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
        viewerRenderWidth(), viewerRenderHeight(), viewerRenderPitch(), g_probeColorBuffer2);
    if (halfColorResult2 < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM HALF COLOR2 0X%08X",
                      static_cast<unsigned int>(halfColorResult2));
        failure(line);
        return;
    }

    const int movieColorResult2 = sceGxmColorSurfaceInit(
        &g_movieColorSurface2,
        SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,
        SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
        viewerRenderWidth(), viewerRenderHeight(), viewerRenderPitch(), g_probeColorBuffer2);
    if (movieColorResult2 < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM MOVIE COLOR2 0X%08X",
                      static_cast<unsigned int>(movieColorResult2));
        failure(line);
        return;
    }

    if (sceGxmColorSurfaceInit(
            &g_cinepakPresentationColorSurface2,
            SCE_GXM_COLOR_FORMAT_A8B8G8R8, SCE_GXM_COLOR_SURFACE_LINEAR,
            SCE_GXM_COLOR_SURFACE_SCALE_NONE, SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
            kCinepakOutputWidth, kCinepakOutputHeight, kCinepakOutputWidth,
            g_probeColorBuffer2) < 0) {
        failure("[FAIL] GXM CINEPAK 640X368 COLOR2");
        return;
    }

    const int frontendHighColorResult2 = sceGxmColorSurfaceInit(
        &g_frontendHighColorSurface2,
        SCE_GXM_COLOR_FORMAT_A8B8G8R8,
        SCE_GXM_COLOR_SURFACE_LINEAR,
        SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
        kWidth, kHeight, gxmPitch, g_probeColorBuffer2);
    if (frontendHighColorResult2 < 0) {
        char line[78];
        std::snprintf(
            line, sizeof(line), "[FAIL] GXM FRONTEND 960X544 COLOR2 0X%08X",
            static_cast<unsigned int>(frontendHighColorResult2));
        failure(line);
        return;
    }

    if (sceGxmSyncObjectCreate(&g_probeSync2) < 0) {
        failure("[FAIL] GXM SYNC OBJECT 2");
        return;
    }

    status("[PASS] GXM COLOR SURFACES X2", 0xFF80E0FFu);

    constexpr unsigned int cinepakResolvePitch = 512u;
    constexpr unsigned int cinepakResolveWidth = kWidth / 2;
    constexpr unsigned int cinepakResolveHeight = kHeight / 2;
    constexpr unsigned int cinepakResolveBytes =
        cinepakResolvePitch * cinepakResolveHeight * sizeof(std::uint32_t);
    g_cinepakResolveColorBuffer = static_cast<std::uint32_t*>(
        probeCdramAlloc(
            cinepakResolveBytes,
            SCE_GXM_MEMORY_ATTRIB_READ | SCE_GXM_MEMORY_ATTRIB_WRITE,
            &g_cinepakResolveColorUid));
    if (!g_cinepakResolveColorBuffer) {
        failure("[FAIL] CINEPAK RESOLVE MEMORY");
        return;
    }
    std::memset(g_cinepakResolveColorBuffer, 0, cinepakResolveBytes);

    if (sceGxmColorSurfaceInit(
            &g_cinepakResolveColorSurface,
            SCE_GXM_COLOR_FORMAT_A8B8G8R8,
            SCE_GXM_COLOR_SURFACE_LINEAR,
            SCE_GXM_COLOR_SURFACE_SCALE_NONE,
            SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
            cinepakResolveWidth,
            cinepakResolveHeight,
            cinepakResolvePitch,
            g_cinepakResolveColorBuffer) < 0) {
        failure("[FAIL] CINEPAK RESOLVE SURFACE");
        return;
    }
    status("[PASS] CINEPAK RESOLVE SURFACE", 0xFF80E0FFu);

    constexpr unsigned int sceneRbg0Bytes =
        kSceneRbg0Pitch * kSceneRbg0Height * sizeof(std::uint32_t);
    g_sceneRbg0ColorBuffer = static_cast<std::uint32_t*>(
        probeCdramAlloc(
            sceneRbg0Bytes,
            SCE_GXM_MEMORY_ATTRIB_READ | SCE_GXM_MEMORY_ATTRIB_WRITE,
            &g_sceneRbg0ColorUid));
    if (!g_sceneRbg0ColorBuffer) {
        failure("[FAIL] RBG0 RESOLVE MEMORY");
        return;
    }
    std::memset(g_sceneRbg0ColorBuffer, 0, sceneRbg0Bytes);
    if (sceGxmColorSurfaceInit(
            &g_sceneRbg0ColorSurface,
            SCE_GXM_COLOR_FORMAT_A8B8G8R8,
            SCE_GXM_COLOR_SURFACE_LINEAR,
            SCE_GXM_COLOR_SURFACE_SCALE_NONE,
            SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,
            kSceneRbg0Width,
            kSceneRbg0Height,
            kSceneRbg0Pitch,
            g_sceneRbg0ColorBuffer) < 0 ||
        sceGxmTextureInitLinearStrided(
            &g_sceneRbg0ResolvedTexture,
            g_sceneRbg0ColorBuffer,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
            kSceneRbg0Width,
            kSceneRbg0Height,
            kSceneRbg0Pitch * sizeof(std::uint32_t)) < 0) {
        failure("[FAIL] RBG0 RESOLVE SURFACE");
        return;
    }
    sceGxmTextureSetMinFilter(
        &g_sceneRbg0ResolvedTexture, SCE_GXM_TEXTURE_FILTER_POINT);
    sceGxmTextureSetMagFilter(
        &g_sceneRbg0ResolvedTexture, SCE_GXM_TEXTURE_FILTER_POINT);
    status("[PASS] RBG0 RESOLVE SURFACE", 0xFF80E0FFu);

    const unsigned int alignedW =
        (kWidth + SCE_GXM_TILE_SIZEX - 1) & ~(SCE_GXM_TILE_SIZEX - 1);
    const unsigned int alignedH =
        (kHeight + SCE_GXM_TILE_SIZEY - 1) & ~(SCE_GXM_TILE_SIZEY - 1);
    // Single-sample depth/stencil storage matches the globally disabled MSAA
    // configuration.
    const unsigned int samples = alignedW * alignedH;

    g_probeDepth = probeGpuAlloc(
        4u * samples,
        SCE_GXM_MEMORY_ATTRIB_READ | SCE_GXM_MEMORY_ATTRIB_WRITE,
        &g_probeDepthUid);
    g_probeStencil = probeGpuAlloc(
        4u * samples,
        SCE_GXM_MEMORY_ATTRIB_READ | SCE_GXM_MEMORY_ATTRIB_WRITE,
        &g_probeStencilUid);
    if (!g_probeDepth || !g_probeStencil) {
        failure("[FAIL] GXM DEPTH MEMORY");
        return;
    }

    const int depthResult = sceGxmDepthStencilSurfaceInit(
        &g_probeDepthSurface,
        SCE_GXM_DEPTH_STENCIL_FORMAT_S8D24,
        SCE_GXM_DEPTH_STENCIL_SURFACE_TILED,
        alignedW,
        g_probeDepth,
        g_probeStencil);
    if (depthResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM DEPTH 0X%08X",
                      static_cast<unsigned int>(depthResult));
        failure(line);
        return;
    }

    const unsigned int halfAlignedW =
        ((kWidth / 2) + SCE_GXM_TILE_SIZEX - 1) &
        ~(SCE_GXM_TILE_SIZEX - 1);
    const int halfDepthResult = sceGxmDepthStencilSurfaceInit(
        &g_probeDepthSurfaceHalf,
        SCE_GXM_DEPTH_STENCIL_FORMAT_S8D24,
        SCE_GXM_DEPTH_STENCIL_SURFACE_TILED,
        halfAlignedW,
        g_probeDepth,
        g_probeStencil);
    if (halfDepthResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM HALF DEPTH 0X%08X",
                      static_cast<unsigned int>(halfDepthResult));
        failure(line);
        return;
    }

    status("[PASS] GXM DEPTH SURFACES", 0xFF80E0FFu);

    constexpr unsigned int patcherBufferSize = 256u * 1024u;
    constexpr unsigned int patcherVertexUsseSize = 64u * 1024u;
    // Native VDP2 resolvers and their blend/MSAA variants outgrew the original
    // bring-up pool. These are startup-resident programs, not per-frame memory.
    constexpr unsigned int patcherFragmentUsseSize = 512u * 1024u;

    g_probePatcherBuffer = probeGpuAlloc(
        patcherBufferSize,
        SCE_GXM_MEMORY_ATTRIB_READ | SCE_GXM_MEMORY_ATTRIB_WRITE,
        &g_probePatcherBufferUid);

    unsigned int patcherVertexUsseOffset = 0;
    g_probePatcherVertexUsse = probeVertexUsseAlloc(
        patcherVertexUsseSize,
        &g_probePatcherVertexUsseUid,
        &patcherVertexUsseOffset);

    unsigned int patcherFragmentUsseOffset = 0;
    g_probePatcherFragmentUsse = probeFragmentUsseAlloc(
        patcherFragmentUsseSize,
        &g_probePatcherFragmentUsseUid,
        &patcherFragmentUsseOffset);

    if (!g_probePatcherBuffer ||
        !g_probePatcherVertexUsse ||
        !g_probePatcherFragmentUsse) {
        failure("[FAIL] GXM PATCHER MEMORY");
        return;
    }

    status("[PASS] GXM PATCHER MEMORY", 0xFF80E0FFu);

    SceGxmShaderPatcherParams patcherParams{};
    patcherParams.userData = nullptr;
    patcherParams.hostAllocCallback = probePatcherHostAlloc;
    patcherParams.hostFreeCallback = probePatcherHostFree;
    patcherParams.bufferAllocCallback = nullptr;
    patcherParams.bufferFreeCallback = nullptr;
    patcherParams.bufferMem = g_probePatcherBuffer;
    patcherParams.bufferMemSize = patcherBufferSize;
    patcherParams.vertexUsseAllocCallback = nullptr;
    patcherParams.vertexUsseFreeCallback = nullptr;
    patcherParams.vertexUsseMem = g_probePatcherVertexUsse;
    patcherParams.vertexUsseMemSize = patcherVertexUsseSize;
    patcherParams.vertexUsseOffset = patcherVertexUsseOffset;
    patcherParams.fragmentUsseAllocCallback = nullptr;
    patcherParams.fragmentUsseFreeCallback = nullptr;
    patcherParams.fragmentUsseMem = g_probePatcherFragmentUsse;
    patcherParams.fragmentUsseMemSize = patcherFragmentUsseSize;
    patcherParams.fragmentUsseOffset = patcherFragmentUsseOffset;

    const int patcherResult =
        sceGxmShaderPatcherCreate(&patcherParams, &g_probeShaderPatcher);
    if (patcherResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM PATCHER 0X%08X",
                      static_cast<unsigned int>(patcherResult));
        failure(line);
        std::printf("[GXM] sceGxmShaderPatcherCreate failed: 0x%08X\n",
                    static_cast<unsigned int>(patcherResult));
        return;
    }

    status("[PASS] GXM SHADER PATCHER", 0xFF80E0FFu);

    const SceGxmProgram* vertexProgram =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_color_v_gxp_start);
    const SceGxmProgram* fragmentProgram =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_color_f_gxp_start);

    const int vertexCheck = sceGxmProgramCheck(vertexProgram);
    if (vertexCheck < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM VP CHECK 0X%08X",
                      static_cast<unsigned int>(vertexCheck));
        failure(line);
        return;
    }

    const int fragmentCheck = sceGxmProgramCheck(fragmentProgram);
    if (fragmentCheck < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM FP CHECK 0X%08X",
                      static_cast<unsigned int>(fragmentCheck));
        failure(line);
        return;
    }

    status("[PASS] GXM PROGRAM CHECK", 0xFF80E0FFu);

    const int vertexRegister = sceGxmShaderPatcherRegisterProgram(
        g_probeShaderPatcher, vertexProgram, &g_probeVertexProgramId);
    if (vertexRegister < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM VP REG 0X%08X",
                      static_cast<unsigned int>(vertexRegister));
        failure(line);
        return;
    }
    g_probeVertexRegistered = true;

    const int fragmentRegister = sceGxmShaderPatcherRegisterProgram(
        g_probeShaderPatcher, fragmentProgram, &g_probeFragmentProgramId);
    if (fragmentRegister < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM FP REG 0X%08X",
                      static_cast<unsigned int>(fragmentRegister));
        failure(line);
        return;
    }
    g_probeFragmentRegistered = true;

    status("[PASS] GXM PROGRAM REGISTER", 0xFF80E0FFu);

    const SceGxmProgramParameter* positionParam =
        sceGxmProgramFindParameterByName(vertexProgram, "aPosition");
    const SceGxmProgramParameter* colorParam =
        sceGxmProgramFindParameterByName(vertexProgram, "aColor");
    g_probeWvpParam =
        sceGxmProgramFindParameterByName(vertexProgram, "wvp");

    if (!positionParam || !colorParam || !g_probeWvpParam) {
        failure("[FAIL] GXM SHADER PARAMETERS");
        return;
    }

    status("[PASS] GXM SHADER PARAMETERS", 0xFF80E0FFu);

    SceGxmVertexAttribute attributes[2]{};

    attributes[0].streamIndex = 0;
    attributes[0].offset = 0;
    attributes[0].format = SCE_GXM_ATTRIBUTE_FORMAT_F32;
    attributes[0].componentCount = 3;
    attributes[0].regIndex =
        sceGxmProgramParameterGetResourceIndex(positionParam);

    attributes[1].streamIndex = 0;
    attributes[1].offset = 12;
    attributes[1].format = SCE_GXM_ATTRIBUTE_FORMAT_U8N;
    attributes[1].componentCount = 4;
    attributes[1].regIndex =
        sceGxmProgramParameterGetResourceIndex(colorParam);

    SceGxmVertexStream stream{};
    stream.stride = sizeof(azel::DebugColorVertex);
    stream.indexSource = SCE_GXM_INDEX_SOURCE_INDEX_16BIT;

    const int createVertexResult =
        sceGxmShaderPatcherCreateVertexProgram(
            g_probeShaderPatcher,
            g_probeVertexProgramId,
            attributes, 2,
            &stream, 1,
            &g_probeVertexProgram);

    if (createVertexResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM CREATE VP 0X%08X",
                      static_cast<unsigned int>(createVertexResult));
        failure(line);
        return;
    }

    status("[PASS] GXM CREATE VERTEX PROGRAM", 0xFF80E0FFu);

    const int createFragmentResult =
        sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_probeFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            vertexProgram,
            &g_probeFragmentProgram);

    if (createFragmentResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM CREATE FP 0X%08X",
                      static_cast<unsigned int>(createFragmentResult));
        failure(line);
        return;
    }

    status("[PASS] GXM CREATE FRAGMENT PROGRAM", 0xFF80E0FFu);

    const auto* solidMeshGxp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_color_mesh_f_gxp_start);
    if(sceGxmProgramCheck(solidMeshGxp)<0 || sceGxmShaderPatcherRegisterProgram(
        g_probeShaderPatcher,solidMeshGxp,&g_solidMeshFragmentProgramId)<0) {
        failure("[FAIL] SOLID MESH REGISTER");return;
    }
    g_solidMeshFragmentRegistered=true;
    if(sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_solidMeshFragmentProgramId,
        SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,kMultisampleMode,nullptr,vertexProgram,
        &g_solidMeshFragmentProgram)<0) {
        failure("[FAIL] SOLID MESH PROGRAM");return;
    }

    SceGxmBlendInfo fadeBlend{};
    fadeBlend.colorFunc = SCE_GXM_BLEND_FUNC_ADD;
    fadeBlend.alphaFunc = SCE_GXM_BLEND_FUNC_ADD;
    fadeBlend.colorSrc = SCE_GXM_BLEND_FACTOR_SRC_ALPHA;
    fadeBlend.colorDst = SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    fadeBlend.alphaSrc = SCE_GXM_BLEND_FACTOR_ZERO;
    fadeBlend.alphaDst = SCE_GXM_BLEND_FACTOR_ONE;
    fadeBlend.colorMask = SCE_GXM_COLOR_MASK_ALL;

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_probeFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            &fadeBlend,
            vertexProgram,
            &g_fadeFragmentProgram) < 0) {
        failure("[FAIL] CREATE FADE FP");
        return;
    }

    // Saturn VDP2 color offsets are signed additive RGB operations applied
    // after layer composition. Use GXM fixed-function blending directly:
    //   ADD              => dst + constant
    //   REVERSE_SUBTRACT => dst - constant
    // Alpha is preserved from the destination in both passes.
    SceGxmBlendInfo offsetAddBlend{};
    offsetAddBlend.colorFunc = SCE_GXM_BLEND_FUNC_ADD;
    offsetAddBlend.alphaFunc = SCE_GXM_BLEND_FUNC_ADD;
    offsetAddBlend.colorSrc = SCE_GXM_BLEND_FACTOR_ONE;
    offsetAddBlend.colorDst = SCE_GXM_BLEND_FACTOR_ONE;
    offsetAddBlend.alphaSrc = SCE_GXM_BLEND_FACTOR_ZERO;
    offsetAddBlend.alphaDst = SCE_GXM_BLEND_FACTOR_ONE;
    offsetAddBlend.colorMask = SCE_GXM_COLOR_MASK_ALL;

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_probeFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            SCE_GXM_MULTISAMPLE_NONE,
            &offsetAddBlend,
            vertexProgram,
            &g_colorOffsetAddFragmentProgram) < 0) {
        failure("[FAIL] CREATE COLOR OFFSET ADD FP");
        return;
    }

    SceGxmBlendInfo offsetSubtractBlend = offsetAddBlend;
    offsetSubtractBlend.colorFunc =
        SCE_GXM_BLEND_FUNC_REVERSE_SUBTRACT;

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_probeFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            SCE_GXM_MULTISAMPLE_NONE,
            &offsetSubtractBlend,
            vertexProgram,
            &g_colorOffsetSubtractFragmentProgram) < 0) {
        failure("[FAIL] CREATE COLOR OFFSET SUB FP");
        return;
    }

    const SceGxmProgram* textureVertexGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_texture_v_gxp_start);
    const SceGxmProgram* textureFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_texture_f_gxp_start);
    const SceGxmProgram* stochasticGxp = reinterpret_cast<const SceGxmProgram*>(_binary_lagi_stochastic_f_gxp_start);
    const SceGxmProgram* meshFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_mesh_f_gxp_start);
    const SceGxmProgram* cinepakFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_cinepak_f_gxp_start);
    const SceGxmProgram* vdp2NbgFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_vdp2_nbg_f_gxp_start);
    const SceGxmProgram* vdp2Rbg0FragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_vdp2_rbg0_f_gxp_start);

    if (sceGxmProgramCheck(textureVertexGxp) < 0 ||
        sceGxmProgramCheck(textureFragmentGxp) < 0 ||
        sceGxmProgramCheck(stochasticGxp) < 0 ||
        sceGxmProgramCheck(meshFragmentGxp) < 0 ||
        sceGxmProgramCheck(cinepakFragmentGxp) < 0 ||
        sceGxmProgramCheck(vdp2NbgFragmentGxp) < 0) {
        failure("[FAIL] GXP CHECK");
        return;
    }

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            textureVertexGxp,
            &g_textureVertexProgramId) < 0) {
        failure("[FAIL] TEXTURE VP REG");
        return;
    }
    g_textureVertexRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            textureFragmentGxp,
            &g_textureFragmentProgramId) < 0) {
        failure("[FAIL] TEXTURE FP REG");
        return;
    }
    g_textureFragmentRegistered = true;
    if (sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,stochasticGxp,&g_stochasticFragmentProgramId)<0) {
        failure("[FAIL] STOCHASTIC REGISTER");return;
    }
    g_stochasticFragmentRegistered=true;
    g_stochasticTextureSizeParam =
        sceGxmProgramFindParameterByName(stochasticGxp, "textureSize");
    if (!g_stochasticTextureSizeParam) {
        failure("[FAIL] STOCHASTIC UNIFORM");
        return;
    }
    if (!ensureDitherOffsetsTexture()) {
        failure("[FAIL] DITHER OFFSET TEXTURE");
        return;
    }

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            cinepakFragmentGxp,
            &g_cinepakFragmentProgramId) < 0) {
        failure("[FAIL] CINEPAK FP REG");
        return;
    }
    g_cinepakFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            vdp2NbgFragmentGxp,
            &g_vdp2NbgFragmentProgramId) < 0) {
        failure("[FAIL] VDP2 NBG FP REG");
        return;
    }
    g_vdp2NbgFragmentRegistered = true;

    const int rbg0Check = sceGxmProgramCheck(vdp2Rbg0FragmentGxp);
    if (rbg0Check >= 0) {
        const int rbg0Register = sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            vdp2Rbg0FragmentGxp,
            &g_vdp2Rbg0FragmentProgramId);
        if (rbg0Register >= 0) {
            g_vdp2Rbg0FragmentRegistered = true;
            g_vdp2Rbg0Available = true;
        } else {
            logging::writef(
                "[NeptuneVDP2] RBG0 register unavailable=0x%08X; "
                "continuing with NBG/Cinepak\n",
                static_cast<unsigned int>(rbg0Register));
        }
    } else {
        logging::writef(
            "[NeptuneVDP2] RBG0 program check unavailable=0x%08X; "
            "continuing with NBG/Cinepak\n",
            static_cast<unsigned int>(rbg0Check));
    }

    g_cinepakMovieInfoParam =
        sceGxmProgramFindParameterByName(cinepakFragmentGxp, "movieInfo");
    if (!g_cinepakMovieInfoParam) {
        failure("[FAIL] CINEPAK SHADER PARAMS");
        return;
    }

    g_vdp2InfoParam =
        sceGxmProgramFindParameterByName(vdp2NbgFragmentGxp, "vdp2Info");
    if (!g_vdp2InfoParam) {
        failure("[FAIL] VDP2 NBG SHADER PARAMS");
        return;
    }

    if (g_vdp2Rbg0Available) {
        static const char* kBNames[9] = {
            "rbg0BPlane0", "rbg0BPlane1", "rbg0BPlane2", "rbg0BPlane3",
            "rbg0BTransform0", "rbg0BTransform1", "rbg0BCoefficient",
            "rbg0BInfo", "rbg0BFormat"
        };
        for (unsigned i = 0; i < 9u; ++i) {
            g_vdp2Rbg0BParam[i] = sceGxmProgramFindParameterByName(
                vdp2Rbg0FragmentGxp, kBNames[i]);
            if (!g_vdp2Rbg0BParam[i]) g_vdp2Rbg0Available = false;
        }
        static const char* kRbg0PlaneNames[4] = {
            "rbg0Plane0", "rbg0Plane1", "rbg0Plane2", "rbg0Plane3"
        };
        for (unsigned int i = 0; i < 4u; ++i) {
            g_vdp2Rbg0PlaneParam[i] =
                sceGxmProgramFindParameterByName(
                    vdp2Rbg0FragmentGxp, kRbg0PlaneNames[i]);
            if (!g_vdp2Rbg0PlaneParam[i]) {
                logging::writef(
                    "[NeptuneVDP2] RBG0 plane uniform %u unavailable; "
                    "disabling RBG0\n", i);
                g_vdp2Rbg0Available = false;
                break;
            }
        }
        if (g_vdp2Rbg0Available) {
            g_vdp2Rbg0Transform0Param =
                sceGxmProgramFindParameterByName(
                    vdp2Rbg0FragmentGxp, "rbg0Transform0");
            g_vdp2Rbg0Transform1Param =
                sceGxmProgramFindParameterByName(
                    vdp2Rbg0FragmentGxp, "rbg0Transform1");
            g_vdp2Rbg0CoefficientParam =
                sceGxmProgramFindParameterByName(
                    vdp2Rbg0FragmentGxp, "rbg0Coefficient");
            g_vdp2Rbg0InfoParam =
                sceGxmProgramFindParameterByName(
                    vdp2Rbg0FragmentGxp, "rbg0Info");
            g_vdp2Rbg0FormatParam =
                sceGxmProgramFindParameterByName(
                    vdp2Rbg0FragmentGxp, "rbg0Format");
            g_vdp2Rbg0SwitchCoefficientParam = sceGxmProgramFindParameterByName(
                vdp2Rbg0FragmentGxp, "rbg0SwitchCoefficient");
            g_vdp2Rbg0SwitchInfoParam =
                sceGxmProgramFindParameterByName(
                    vdp2Rbg0FragmentGxp, "rbg0SwitchInfo");
            g_vdp2Rbg0LayerWindowParam = sceGxmProgramFindParameterByName(
                vdp2Rbg0FragmentGxp, "rbg0LayerWindow");
            g_vdp2Rbg0LayerWindowInfoParam = sceGxmProgramFindParameterByName(
                vdp2Rbg0FragmentGxp, "rbg0LayerWindowInfo");
            g_vdp2Rbg0PatternBanksParam = sceGxmProgramFindParameterByName(
                vdp2Rbg0FragmentGxp,"rbg0PatternBanks");
            g_vdp2Rbg0CharacterBanksParam = sceGxmProgramFindParameterByName(
                vdp2Rbg0FragmentGxp,"rbg0CharacterBanks");
            if (!g_vdp2Rbg0Transform0Param ||
                !g_vdp2Rbg0Transform1Param ||
                !g_vdp2Rbg0CoefficientParam ||
                !g_vdp2Rbg0InfoParam ||
                !g_vdp2Rbg0SwitchCoefficientParam ||
                !g_vdp2Rbg0SwitchInfoParam ||
                !g_vdp2Rbg0FormatParam ||
                !g_vdp2Rbg0LayerWindowParam || !g_vdp2Rbg0LayerWindowInfoParam ||
                !g_vdp2Rbg0PatternBanksParam || !g_vdp2Rbg0CharacterBanksParam) {
                logging::writef(
                    "[NeptuneVDP2] RBG0 compact uniforms unavailable; "
                    "disabling RBG0\n");
                g_vdp2Rbg0Available = false;
            }
        }
    }

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            meshFragmentGxp,
            &g_meshFragmentProgramId) < 0) {
        failure("[FAIL] MESH FP REG");
        return;
    }
    g_meshFragmentRegistered = true;

    const SceGxmProgramParameter* texturePositionParam =
        sceGxmProgramFindParameterByName(
            textureVertexGxp, "aPosition");
    const SceGxmProgramParameter* textureUvParam =
        sceGxmProgramFindParameterByName(
            textureVertexGxp, "aTexcoord");
    g_textureWvpParam =
        sceGxmProgramFindParameterByName(textureVertexGxp, "wvp");

    if (!texturePositionParam || !textureUvParam ||
        !g_textureWvpParam) {
        failure("[FAIL] TEXTURE SHADER PARAMS");
        return;
    }

    SceGxmVertexAttribute textureAttributes[2]{};
    textureAttributes[0].streamIndex = 0;
    textureAttributes[0].offset = 0;
    textureAttributes[0].format = SCE_GXM_ATTRIBUTE_FORMAT_F32;
    textureAttributes[0].componentCount = 3;
    textureAttributes[0].regIndex =
        sceGxmProgramParameterGetResourceIndex(texturePositionParam);

    textureAttributes[1].streamIndex = 0;
    textureAttributes[1].offset = 12;
    textureAttributes[1].format = SCE_GXM_ATTRIBUTE_FORMAT_F32;
    textureAttributes[1].componentCount = 2;
    textureAttributes[1].regIndex =
        sceGxmProgramParameterGetResourceIndex(textureUvParam);

    SceGxmVertexStream textureStream{};
    textureStream.stride = sizeof(azel::DebugTextureVertex);
    textureStream.indexSource =
        SCE_GXM_INDEX_SOURCE_INDEX_16BIT;

    if (sceGxmShaderPatcherCreateVertexProgram(
            g_probeShaderPatcher,
            g_textureVertexProgramId,
            textureAttributes, 2,
            &textureStream, 1,
            &g_textureVertexProgram) < 0) {
        failure("[FAIL] CREATE TEXTURE VP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_textureFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            textureVertexGxp,
            &g_textureFragmentProgram) < 0) {
        failure("[FAIL] CREATE TEXTURE FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_stochasticFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,
            nullptr,textureVertexGxp,&g_stochasticFragmentProgram)<0) {
        failure("[FAIL] STOCHASTIC CREATE");return;
    }
    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_textureFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            SCE_GXM_MULTISAMPLE_NONE,
            nullptr,
            textureVertexGxp,
            &g_movieTextureFragmentProgram) < 0) {
        failure("[FAIL] CREATE MOVIE TEXTURE FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_cinepakFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            SCE_GXM_MULTISAMPLE_NONE,
            nullptr,
            textureVertexGxp,
            &g_cinepakFragmentProgram) < 0) {
        failure("[FAIL] CREATE CINEPAK FP NO-MSAA");
        return;
    }

    if (g_vdp2Rbg0Available) {
        SceGxmBlendInfo rbg0Blend{};
        rbg0Blend.colorFunc = SCE_GXM_BLEND_FUNC_ADD;
        rbg0Blend.alphaFunc = SCE_GXM_BLEND_FUNC_ADD;
        rbg0Blend.colorSrc = SCE_GXM_BLEND_FACTOR_SRC_ALPHA;
        rbg0Blend.colorDst = SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        rbg0Blend.alphaSrc = SCE_GXM_BLEND_FACTOR_ONE;
        rbg0Blend.alphaDst = SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        rbg0Blend.colorMask = SCE_GXM_COLOR_MASK_ALL;

        const int rbg0Create = sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_vdp2Rbg0FragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            SCE_GXM_MULTISAMPLE_NONE,
            &rbg0Blend,
            textureVertexGxp,
            &g_vdp2Rbg0FragmentProgram);
        if (rbg0Create < 0) {
            g_vdp2Rbg0FragmentProgram = nullptr;
            g_vdp2Rbg0Available = false;
            logging::writef(
                "[NeptuneVDP2] RBG0 fragment creation unavailable=0x%08X; "
                "continuing with NBG/Cinepak\n",
                static_cast<unsigned int>(rbg0Create));
        }
    }

    SceGxmBlendInfo vdp2NbgBlend{};
    vdp2NbgBlend.colorFunc = SCE_GXM_BLEND_FUNC_ADD;
    vdp2NbgBlend.alphaFunc = SCE_GXM_BLEND_FUNC_ADD;
    vdp2NbgBlend.colorSrc = SCE_GXM_BLEND_FACTOR_SRC_ALPHA;
    vdp2NbgBlend.colorDst = SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    vdp2NbgBlend.alphaSrc = SCE_GXM_BLEND_FACTOR_ONE;
    vdp2NbgBlend.alphaDst = SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    vdp2NbgBlend.colorMask = SCE_GXM_COLOR_MASK_ALL;

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_vdp2NbgFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            SCE_GXM_MULTISAMPLE_NONE,
            &vdp2NbgBlend,
            textureVertexGxp,
            &g_vdp2NbgFragmentProgram) < 0) {
        failure("[FAIL] CREATE VDP2 NBG FP NO-MSAA");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_meshFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            textureVertexGxp,
            &g_meshTextureFragmentProgram) < 0) {
        failure("[FAIL] CREATE MESH TEXTURE FP");
        return;
    }

    const SceGxmProgram* gouraudPayloadVertexGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_gouraud_payload_v_gxp_start);
    const SceGxmProgram* gouraudSubdivVertexGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_gouraud_subdiv_v_gxp_start);
    const SceGxmProgram* texturedGouraudSubdivFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_gouraud_subdiv_f_gxp_start);
    const SceGxmProgram* stochasticGouraudFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_stochastic_gouraud_f_gxp_start);
    const SceGxmProgram* gouraudSubdivGrayFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_gouraud_subdiv_gray_f_gxp_start);
    const SceGxmProgram* gouraudDebugFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_gouraud_debug_f_gxp_start);
    const SceGxmProgram* texturedLitFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_lit_f_gxp_start);
    const SceGxmProgram* texturedLitOpaqueFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_lit_opaque_f_gxp_start);
    const SceGxmProgram* texturedLitHalfFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_lit_half_f_gxp_start);
    const SceGxmProgram* texturedLitNewtonFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_lit_newton_f_gxp_start);
    const SceGxmProgram* texturedPayloadProbeFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_payload_probe_f_gxp_start);
    const SceGxmProgram* texturedGouraudNoInverseFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_gouraud_noinverse_f_gxp_start);
    const SceGxmProgram* texturedGouraudNoQuantFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_gouraud_noquant_f_gxp_start);
    const SceGxmProgram* texturedRgb555NoGouraudFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_rgb555_nogouraud_f_gxp_start);
    const SceGxmProgram* texturedGouraudFinalQuantFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_gouraud_finalquant_f_gxp_start);
    const SceGxmProgram* texturedGouraudScanlineFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_textured_gouraud_scanline_f_gxp_start);
    const SceGxmProgram* gouraudScanlineGrayFragmentGxp =
        reinterpret_cast<const SceGxmProgram*>(
            _binary_lagi_gouraud_scanline_gray_f_gxp_start);

    if (sceGxmProgramCheck(gouraudPayloadVertexGxp) < 0 ||
        sceGxmProgramCheck(gouraudSubdivVertexGxp) < 0 ||
        sceGxmProgramCheck(texturedGouraudSubdivFragmentGxp) < 0 ||
        sceGxmProgramCheck(stochasticGouraudFragmentGxp) < 0 ||
        sceGxmProgramCheck(gouraudSubdivGrayFragmentGxp) < 0 ||
        sceGxmProgramCheck(gouraudDebugFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedLitFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedLitOpaqueFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedLitHalfFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedLitNewtonFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedPayloadProbeFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedGouraudNoInverseFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedGouraudNoQuantFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedRgb555NoGouraudFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedGouraudFinalQuantFragmentGxp) < 0 ||
        sceGxmProgramCheck(texturedGouraudScanlineFragmentGxp) < 0 ||
        sceGxmProgramCheck(gouraudScanlineGrayFragmentGxp) < 0) {
        failure("[FAIL] GOURAUD PAYLOAD GXP CHECK");
        return;
    }

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            gouraudPayloadVertexGxp,
            &g_gouraudPayloadVertexProgramId) < 0) {
        failure("[FAIL] GOURAUD PAYLOAD VP REG");
        return;
    }
    g_gouraudPayloadVertexRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            gouraudSubdivVertexGxp,
            &g_gouraudSubdivVertexProgramId) < 0) {
        failure("[FAIL] GOURAUD SUBDIV VP REG");
        return;
    }
    g_gouraudSubdivVertexRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedGouraudSubdivFragmentGxp,
            &g_texturedGouraudSubdivFragmentProgramId) < 0) {
        failure("[FAIL] GOURAUD SUBDIV FP REG");
        return;
    }
    g_texturedGouraudSubdivFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            stochasticGouraudFragmentGxp,
            &g_stochasticGouraudFragmentProgramId) < 0) {
        failure("[FAIL] STOCHASTIC GOURAUD FP REG");
        return;
    }
    g_stochasticGouraudFragmentRegistered = true;
    g_stochasticGouraudTextureSizeParam =
        sceGxmProgramFindParameterByName(
            stochasticGouraudFragmentGxp, "textureSize");
    if (!g_stochasticGouraudTextureSizeParam) {
        failure("[FAIL] STOCHASTIC GOURAUD UNIFORM");
        return;
    }

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            gouraudSubdivGrayFragmentGxp,
            &g_gouraudSubdivGrayFragmentProgramId) < 0) {
        failure("[FAIL] GOURAUD SUBDIV GRAY FP REG");
        return;
    }
    g_gouraudSubdivGrayFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            gouraudDebugFragmentGxp,
            &g_gouraudDebugFragmentProgramId) < 0) {
        failure("[FAIL] GOURAUD DEBUG FP REG");
        return;
    }
    g_gouraudDebugFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedLitFragmentGxp,
            &g_texturedLitFragmentProgramId) < 0) {
        failure("[FAIL] TEXTURED LIT PROGRAM REG");
        return;
    }
    g_texturedLitFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedLitOpaqueFragmentGxp,
            &g_texturedLitOpaqueFragmentProgramId) < 0) {
        failure("[FAIL] OPAQUE TEXTURED LIT PROGRAM REG");
        return;
    }
    g_texturedLitOpaqueFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedLitHalfFragmentGxp,
            &g_texturedLitHalfFragmentProgramId) < 0) {
        failure("[FAIL] HALF TEXTURED LIT PROGRAM REG");
        return;
    }
    g_texturedLitHalfFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedLitNewtonFragmentGxp,
            &g_texturedLitNewtonFragmentProgramId) < 0) {
        failure("[FAIL] NEWTON LIT PROGRAM REG");
        return;
    }
    g_texturedLitNewtonFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedPayloadProbeFragmentGxp,
            &g_texturedPayloadProbeFragmentProgramId) < 0) {
        failure("[FAIL] PAYLOAD PROBE PROGRAM REG");
        return;
    }
    g_texturedPayloadProbeFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedGouraudNoInverseFragmentGxp,
            &g_texturedGouraudNoInverseFragmentProgramId) < 0) {
        failure("[FAIL] NO-INVERSE GOURAUD PROGRAM REG");
        return;
    }
    g_texturedGouraudNoInverseFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedGouraudNoQuantFragmentGxp,
            &g_texturedGouraudNoQuantFragmentProgramId) < 0) {
        failure("[FAIL] NO-QUANT GOURAUD PROGRAM REG");
        return;
    }
    g_texturedGouraudNoQuantFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedRgb555NoGouraudFragmentGxp,
            &g_texturedRgb555NoGouraudFragmentProgramId) < 0) {
        failure("[FAIL] RGB555 NO-GOURAUD PROGRAM REG");
        return;
    }
    g_texturedRgb555NoGouraudFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedGouraudFinalQuantFragmentGxp,
            &g_texturedGouraudFinalQuantFragmentProgramId) < 0) {
        failure("[FAIL] FINAL-QUANT GOURAUD PROGRAM REG");
        return;
    }
    g_texturedGouraudFinalQuantFragmentRegistered = true;

    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            texturedGouraudScanlineFragmentGxp,
            &g_texturedGouraudScanlineFragmentProgramId) < 0) {
        failure("[FAIL] SCANLINE GOURAUD PROGRAM REG");
        return;
    }
    g_texturedGouraudScanlineFragmentRegistered = true;
    if (sceGxmShaderPatcherRegisterProgram(
            g_probeShaderPatcher,
            gouraudScanlineGrayFragmentGxp,
            &g_gouraudScanlineGrayFragmentProgramId) < 0) {
        failure("[FAIL] SCANLINE GRAY PROGRAM REG");
        return;
    }
    g_gouraudScanlineGrayFragmentRegistered = true;


    const SceGxmProgramParameter* subdivPositionParam =
        sceGxmProgramFindParameterByName(gouraudSubdivVertexGxp, "aPosition");
    const SceGxmProgramParameter* subdivUvParam =
        sceGxmProgramFindParameterByName(gouraudSubdivVertexGxp, "aTexcoord");
    const SceGxmProgramParameter* subdivShadeParam =
        sceGxmProgramFindParameterByName(gouraudSubdivVertexGxp, "aShade");
    g_gouraudSubdivWvpParam =
        sceGxmProgramFindParameterByName(gouraudSubdivVertexGxp, "wvp");
    if (!subdivPositionParam || !subdivUvParam || !subdivShadeParam ||
        !g_gouraudSubdivWvpParam) {
        failure("[FAIL] GOURAUD SUBDIV VP PARAMS");
        return;
    }

    SceGxmVertexAttribute subdivAttributes[3]{};
    const SceGxmProgramParameter* subdivParams[3] = {
        subdivPositionParam, subdivUvParam, subdivShadeParam
    };
    const unsigned int subdivOffsets[3] = {0u, 12u, 20u};
    const unsigned int subdivComponents[3] = {3u, 2u, 3u};
    for (unsigned int i = 0; i < 3u; ++i) {
        subdivAttributes[i].streamIndex = 0;
        subdivAttributes[i].offset = subdivOffsets[i];
        subdivAttributes[i].format = SCE_GXM_ATTRIBUTE_FORMAT_F32;
        subdivAttributes[i].componentCount = subdivComponents[i];
        subdivAttributes[i].regIndex =
            sceGxmProgramParameterGetResourceIndex(subdivParams[i]);
    }
    SceGxmVertexStream subdivStream{};
    subdivStream.stride = sizeof(SubdivGouraudVertex);
    subdivStream.indexSource = SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
    if (sceGxmShaderPatcherCreateVertexProgram(
            g_probeShaderPatcher,
            g_gouraudSubdivVertexProgramId,
            subdivAttributes, 3,
            &subdivStream, 1,
            &g_gouraudSubdivVertexProgram) < 0) {
        failure("[FAIL] CREATE GOURAUD SUBDIV VP");
        return;
    }
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
    SceGxmVertexStream splitStreams[2]{};
    splitStreams[0].stride=sizeof(neptune::SubdivisionGeometryVertex);
    splitStreams[1].stride=sizeof(neptune::SubdivisionShadeVertex);
    splitStreams[0].indexSource=splitStreams[1].indexSource=SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
    subdivAttributes[2].streamIndex=1;
    subdivAttributes[2].offset=0;
    const int splitResult=sceGxmShaderPatcherCreateVertexProgram(
        g_probeShaderPatcher,g_gouraudSubdivVertexProgramId,
        subdivAttributes,3,splitStreams,2,&g_splitSubdivVertexProgram);
    if(splitResult<0) g_splitSubdivVertexProgram=nullptr;
    logging::writef("[NeptuneSplitProgram] ready=%u result=0x%08X\n",
        unsigned(g_splitSubdivVertexProgram!=nullptr),unsigned(splitResult));
#endif
    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedGouraudSubdivFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudSubdivVertexGxp,
            &g_texturedGouraudSubdivFragmentProgram) < 0) {
        failure("[FAIL] CREATE GOURAUD SUBDIV FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_stochasticGouraudFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            SCE_GXM_MULTISAMPLE_NONE,
            nullptr,
            gouraudSubdivVertexGxp,
            &g_stochasticGouraudFragmentProgram) < 0) {
        failure("[FAIL] CREATE STOCHASTIC GOURAUD FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_meshFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudSubdivVertexGxp,
            &g_meshSubdivFragmentProgram) < 0) {
        failure("[FAIL] CREATE MESH SUBDIV FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_gouraudSubdivGrayFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudSubdivVertexGxp,
            &g_gouraudSubdivGrayFragmentProgram) < 0) {
        failure("[FAIL] CREATE GOURAUD SUBDIV GRAY FP");
        return;
    }

    const SceGxmProgramParameter* gouraudPositionParam =
        sceGxmProgramFindParameterByName(
            gouraudPayloadVertexGxp, "aPosition");
    const SceGxmProgramParameter* gouraudUvParam =
        sceGxmProgramFindParameterByName(
            gouraudPayloadVertexGxp, "aTexcoord");
    const SceGxmProgramParameter* gouraudQuad01Param =
        sceGxmProgramFindParameterByName(
            gouraudPayloadVertexGxp, "aQuadScreen01");
    const SceGxmProgramParameter* gouraudQuad23Param =
        sceGxmProgramFindParameterByName(
            gouraudPayloadVertexGxp, "aQuadScreen23");
    const SceGxmProgramParameter* gouraudRParam =
        sceGxmProgramFindParameterByName(
            gouraudPayloadVertexGxp, "aGouraudR");
    const SceGxmProgramParameter* gouraudGParam =
        sceGxmProgramFindParameterByName(
            gouraudPayloadVertexGxp, "aGouraudG");
    const SceGxmProgramParameter* gouraudBParam =
        sceGxmProgramFindParameterByName(
            gouraudPayloadVertexGxp, "aGouraudB");
    g_gouraudPayloadWvpParam =
        sceGxmProgramFindParameterByName(
            gouraudPayloadVertexGxp, "wvp");

    if (!gouraudPositionParam ||
        !gouraudUvParam ||
        !gouraudQuad01Param ||
        !gouraudQuad23Param ||
        !gouraudRParam ||
        !gouraudGParam ||
        !gouraudBParam ||
        !g_gouraudPayloadWvpParam) {
        failure("[FAIL] GOURAUD PAYLOAD VP PARAMS");
        return;
    }

    SceGxmVertexAttribute gouraudAttributes[7]{};
    const SceGxmProgramParameter* gouraudParams[7] = {
        gouraudPositionParam,
        gouraudUvParam,
        gouraudQuad01Param,
        gouraudQuad23Param,
        gouraudRParam,
        gouraudGParam,
        gouraudBParam
    };
    const unsigned int gouraudOffsets[7] = {
        0u, 12u, 20u, 36u, 52u, 68u, 84u
    };
    const unsigned int gouraudComponents[7] = {
        3u, 2u, 4u, 4u, 4u, 4u, 4u
    };

    for (unsigned int i = 0; i < 7u; ++i) {
        gouraudAttributes[i].streamIndex = 0;
        gouraudAttributes[i].offset = gouraudOffsets[i];
        gouraudAttributes[i].format =
            SCE_GXM_ATTRIBUTE_FORMAT_F32;
        gouraudAttributes[i].componentCount =
            gouraudComponents[i];
        gouraudAttributes[i].regIndex =
            sceGxmProgramParameterGetResourceIndex(
                gouraudParams[i]);
    }

    SceGxmVertexStream gouraudStream{};
    gouraudStream.stride =
        sizeof(azel::DebugGouraudPayloadVertex);
    gouraudStream.indexSource =
        SCE_GXM_INDEX_SOURCE_INDEX_16BIT;

    if (sceGxmShaderPatcherCreateVertexProgram(
            g_probeShaderPatcher,
            g_gouraudPayloadVertexProgramId,
            gouraudAttributes, 7,
            &gouraudStream, 1,
            &g_gouraudPayloadVertexProgram) < 0) {
        failure("[FAIL] CREATE GOURAUD PAYLOAD VP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_gouraudDebugFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_gouraudDebugFragmentProgram) < 0) {
        failure("[FAIL] CREATE GOURAUD DEBUG FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedLitFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedLitFragmentProgram) < 0) {
        failure("[FAIL] CREATE TEXTURED LIT FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedLitOpaqueFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedLitOpaqueFragmentProgram) < 0) {
        failure("[FAIL] CREATE OPAQUE TEXTURED LIT FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedLitHalfFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedLitHalfFragmentProgram) < 0) {
        failure("[FAIL] CREATE HALF TEXTURED LIT FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedLitNewtonFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedLitNewtonFragmentProgram) < 0) {
        failure("[FAIL] CREATE NEWTON LIT FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedPayloadProbeFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedPayloadProbeFragmentProgram) < 0) {
        failure("[FAIL] CREATE PAYLOAD PROBE FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedGouraudNoInverseFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedGouraudNoInverseFragmentProgram) < 0) {
        failure("[FAIL] CREATE NO-INVERSE GOURAUD FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedGouraudNoQuantFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedGouraudNoQuantFragmentProgram) < 0) {
        failure("[FAIL] CREATE NO-QUANT GOURAUD FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedRgb555NoGouraudFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedRgb555NoGouraudFragmentProgram) < 0) {
        failure("[FAIL] CREATE RGB555 NO-GOURAUD FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedGouraudFinalQuantFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedGouraudFinalQuantFragmentProgram) < 0) {
        failure("[FAIL] CREATE FINAL-QUANT GOURAUD FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_texturedGouraudScanlineFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_texturedGouraudScanlineFragmentProgram) < 0) {
        failure("[FAIL] CREATE SCANLINE GOURAUD FP");
        return;
    }

    if (sceGxmShaderPatcherCreateFragmentProgram(
            g_probeShaderPatcher,
            g_gouraudScanlineGrayFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
            kMultisampleMode,
            nullptr,
            gouraudPayloadVertexGxp,
            &g_gouraudScanlineGrayFragmentProgram) < 0) {
        failure("[FAIL] CREATE SCANLINE GRAY FP");
        return;
    }

    // Separate blend variants keep the opaque/cutout fast path unchanged.
    const auto* sceneNbgGxp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_scene_nbg0_f_gxp_start);
    if(sceGxmProgramCheck(sceneNbgGxp)<0 || sceGxmShaderPatcherRegisterProgram(
        g_probeShaderPatcher,sceneNbgGxp,&g_sceneNbg0Id)<0) {
        failure("[FAIL] SCENE NBG0 REGISTER");return;
    }
    g_sceneNbg0Registered=true;
    g_sceneNbg0Param=sceGxmProgramFindParameterByName(sceneNbgGxp,"nbg0State");
    if(!g_sceneNbg0Param || sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,
        g_sceneNbg0Id,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,
        &vdp2NbgBlend,textureVertexGxp,&g_sceneNbg0ResolveProgram)<0) {
        failure("[FAIL] SCENE NBG0 RESOLVE PROGRAM");return;
    }
    const auto* rgbaGxp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_rgba_present_f_gxp_start);
    if(sceGxmProgramCheck(rgbaGxp)<0 || sceGxmShaderPatcherRegisterProgram(
        g_probeShaderPatcher,rgbaGxp,&g_rgbaPresentId)<0) {
        failure("[FAIL] RGBA PRESENT REGISTER");return;
    }
    g_rgbaPresentRegistered=true;
    g_rgbaPresentInfo=sceGxmProgramFindParameterByName(rgbaGxp,"presentInfo");
    if(!g_rgbaPresentInfo){failure("[FAIL] RGBA PRESENT PARAM");return;}
    SceGxmBlendInfo nbgAdd{};
    nbgAdd.colorFunc=SCE_GXM_BLEND_FUNC_ADD;nbgAdd.alphaFunc=SCE_GXM_BLEND_FUNC_ADD;
    nbgAdd.colorSrc=SCE_GXM_BLEND_FACTOR_ONE;nbgAdd.colorDst=SCE_GXM_BLEND_FACTOR_ONE;
    nbgAdd.alphaSrc=SCE_GXM_BLEND_FACTOR_ONE;nbgAdd.alphaDst=SCE_GXM_BLEND_FACTOR_ZERO;
    nbgAdd.colorMask=SCE_GXM_COLOR_MASK_ALL;
    if(sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,
        g_rgbaPresentId,
        SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,kMultisampleMode,&nbgAdd,textureVertexGxp,
        &g_sceneNbg0AddProgram)<0) {failure("[FAIL] NBG0 ADD PROGRAM");return;}
    nbgAdd.colorDst=SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    nbgAdd.alphaDst=SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    const int nbgOverResult=sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_rgbaPresentId,
        SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,kMultisampleMode,&nbgAdd,textureVertexGxp,
        &g_sceneNbg0OverProgram);
    if(nbgOverResult<0) {
        logging::writef("[GxmPatcher] NBG0 over error=0x%08X buffer=%u/%u fragment=%u/%u\n",
            unsigned(nbgOverResult),sceGxmShaderPatcherGetBufferMemAllocated(g_probeShaderPatcher),
            patcherBufferSize,sceGxmShaderPatcherGetFragmentUsseMemAllocated(g_probeShaderPatcher),
            patcherFragmentUsseSize);
        failure("[FAIL] NBG0 OVER PROGRAM");return;
    }
    const auto createNativeBlend = [&](NativeBlendProgram slot,SceGxmShaderPatcherId id,
        const SceGxmProgram* vertex,SceGxmMultisampleMode samples) {
        return sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,id,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,samples,&fadeBlend,vertex,
            &g_nativeBlendPrograms[slot])>=0;
    };
    // Native half-transparency produces a new RGB framebuffer pixel. Retain
    // its reserved RGB selector instead of the overwritten destination's bank.
    if (LAGI_VDP2_SPRITE_COMPOSITE) {
        fadeBlend.alphaSrc = SCE_GXM_BLEND_FACTOR_ONE;
        fadeBlend.alphaDst = SCE_GXM_BLEND_FACTOR_ZERO;
    }
    if (!createNativeBlend(BlendTexture,g_textureFragmentProgramId,textureVertexGxp,kMultisampleMode) ||
        !createNativeBlend(BlendStochastic,g_stochasticFragmentProgramId,textureVertexGxp,SCE_GXM_MULTISAMPLE_NONE) ||
        !createNativeBlend(BlendSubdiv,g_texturedGouraudSubdivFragmentProgramId,gouraudSubdivVertexGxp,kMultisampleMode) ||
        !createNativeBlend(BlendStochasticGouraud,g_stochasticGouraudFragmentProgramId,gouraudSubdivVertexGxp,SCE_GXM_MULTISAMPLE_NONE) ||
        !createNativeBlend(BlendMesh,g_meshFragmentProgramId,textureVertexGxp,kMultisampleMode) ||
        !createNativeBlend(BlendMeshSubdiv,g_meshFragmentProgramId,gouraudSubdivVertexGxp,kMultisampleMode) ||
        !createNativeBlend(BlendLitHalf,g_texturedLitHalfFragmentProgramId,gouraudPayloadVertexGxp,kMultisampleMode) ||
        !createNativeBlend(BlendSolidMesh,g_solidMeshFragmentProgramId,vertexProgram,kMultisampleMode) ||
        (LAGI_VDP2_SPRITE_COMPOSITE && !createNativeBlend(BlendSolid,g_probeFragmentProgramId,vertexProgram,kMultisampleMode))) {
        failure("[FAIL] NATIVE VDP1 BLEND PROGRAMS"); return;
    }
    const SceGxmProgram* meshGxp[2]={
        reinterpret_cast<const SceGxmProgram*>(_binary_lagi_textured_gouraud_subdiv_mesh_f_gxp_start),
        reinterpret_cast<const SceGxmProgram*>(_binary_lagi_stochastic_gouraud_mesh_f_gxp_start)};
    for(unsigned i=0;i<2;++i) {
        if(sceGxmProgramCheck(meshGxp[i])<0 || sceGxmShaderPatcherRegisterProgram(
                g_probeShaderPatcher,meshGxp[i],&g_gouraudMeshProgramIds[i])<0) {
            failure("[FAIL] REGISTER GOURAUD MESH SHADER");return;
        }
        g_gouraudMeshRegistered[i]=true;
        for(unsigned blend=0;blend<2;++blend)
            if(sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_gouraudMeshProgramIds[i],
                SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,i?SCE_GXM_MULTISAMPLE_NONE:kMultisampleMode,
                blend?&fadeBlend:nullptr,gouraudSubdivVertexGxp,&g_gouraudMeshPrograms[i*2+blend])<0) {
                failure("[FAIL] CREATE GOURAUD MESH SHADER");return;
            }
    }
    g_meshStochasticTextureSizeParam=sceGxmProgramFindParameterByName(meshGxp[1],"textureSize");
    if(!g_meshStochasticTextureSizeParam) {failure("[FAIL] MESH TEXTURE SIZE");return;}
    status("[PASS] GXM GOURAUD VERTEX PAYLOAD", 0xFF80E0FFu);
    status("[PASS] GXM GOURAUD SUBDIV PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM GOURAUD SUBDIV GRAY", 0xFF80E0FFu);
    status("[PASS] GXM TEXTURED LIGHTING PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM OPAQUE LIGHTING PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM HALF EXACT LIGHTING PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM NEWTON LIGHTING PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM PAYLOAD PROBE PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM NO-INVERSE GOURAUD PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM NO-QUANT GOURAUD PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM RGB555 NO-GOURAUD PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM FINAL-QUANT GOURAUD PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM SCANLINE GOURAUD PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM SCANLINE GRAY PIPELINE", 0xFF80E0FFu);
    status("[PASS] GXM TEXTURE PIPELINE", 0xFF80E0FFu);

    // Stage 9: begin/end one empty scene. Bind the patched programs and
    // conservative default state, but submit no vertex/index buffers and
    // issue no draw call.
    std::memset(g_probeDepth, 0xFF,
                ((kWidth + SCE_GXM_TILE_SIZEX - 1) & ~(SCE_GXM_TILE_SIZEX - 1)) *
                ((kHeight + SCE_GXM_TILE_SIZEY - 1) & ~(SCE_GXM_TILE_SIZEY - 1)) * 4u);
    std::memset(g_probeStencil, 0,
                ((kWidth + SCE_GXM_TILE_SIZEX - 1) & ~(SCE_GXM_TILE_SIZEX - 1)) *
                ((kHeight + SCE_GXM_TILE_SIZEY - 1) & ~(SCE_GXM_TILE_SIZEY - 1)) * 4u);

    g_fadeVertices = static_cast<azel::DebugColorVertex*>(
        probeGpuAlloc(
            6u * kOverlayVertexSlots * sizeof(azel::DebugColorVertex),
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_fadeVertexUid));
    g_fadeIndices = static_cast<std::uint16_t*>(
        probeGpuAlloc(
            6u * sizeof(std::uint16_t),
            SCE_GXM_MEMORY_ATTRIB_READ,
            &g_fadeIndexUid));
    if (!g_fadeVertices || !g_fadeIndices) {
        failure("[FAIL] FADE GPU BUFFER");
        return;
    }
    static const float xy[6][2] = {
        {-1.0f,-1.0f}, { 1.0f,-1.0f}, { 1.0f, 1.0f},
        {-1.0f,-1.0f}, { 1.0f, 1.0f}, {-1.0f, 1.0f}
    };
    for (unsigned i = 0; i < 6u; ++i) {
        g_fadeVertices[i].x = xy[i][0];
        g_fadeVertices[i].y = xy[i][1];
        g_fadeVertices[i].z = 0.0f;
        g_fadeVertices[i].r = 0u;
        g_fadeVertices[i].g = 0u;
        g_fadeVertices[i].b = 0u;
        g_fadeVertices[i].a = 255u;
        g_fadeIndices[i] = static_cast<std::uint16_t>(i);
    }

    g_overlayVertexSlot = 0;
    const int beginResult = sceGxmBeginScene(
        g_probeContext,
        0,
        g_probeRenderTarget,
        nullptr,
        nullptr,
        g_probeSync,
        &g_probeColorSurface,
        &g_probeDepthSurface);

    if (beginResult < 0) {
        char line[78];
        std::snprintf(line, sizeof(line), "[FAIL] GXM BEGIN SCENE 0X%08X",
                      static_cast<unsigned int>(beginResult));
        failure(line);
        return;
    }

    status("[PASS] GXM BEGIN SCENE", 0xFF80E0FFu);

    sceGxmSetVertexProgram(g_probeContext, g_probeVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext, g_probeFragmentProgram);
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetDefaultRegionClipAndViewport(
        g_probeContext, kWidth - 1, kHeight - 1);
    sceGxmSetFrontDepthFunc(
        g_probeContext, SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
    sceGxmSetBackDepthFunc(
        g_probeContext, SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);

    sceGxmEndScene(g_probeContext, nullptr, nullptr);
    sceGxmFinish(g_probeContext);

    g_probeScenePassed = true;
    status("[PASS] GXM END SCENE", 0xFF80E0FFu);
#if LAGI_VDP1_RETAIN_COLOR_PROBE
    // No live presentation/history yet; probe owns all of its surfaces.
    runVdp1RetainedColorProbe();
#endif

    // Basic Wing is retained only as an optional renderer regression path.
    // Native 0.040 boot can enter the title movie before that debug asset has
    // been prepared, so it must not gate display ownership or movie output.
    if (g_basicWingCpuReady && !g_basicWingCpuMesh.vertices.empty()) {
        const Vdp1ModelSource vdp1Source = basicWingVdp1Source();
        if (prepare_vdp1_model(vdp1Source)) {
            g_residentVdp1Model = ResidentVdp1Model::BasicWing;
            status("[PASS] GXM BASIC WING VDP1 PREPARE", 0xFF80E0FFu);
        } else {
            status("[INFO] BASIC WING VDP1 REGRESSION PATH UNAVAILABLE",
                   0xFFB0B0B0u);
        }
    }

    // Mapping requires initialized GXM. Reserve only after essential backend
    // allocations succeeded, but before native gameplay presentation is ready.
    if (!std::any_of(g_fieldTextureSlabs.begin(), g_fieldTextureSlabs.end(),
            [](const auto& slab) { return slab.startupArena; })) {
        FieldTextureSlab arena{};
        arena.bytes = 8u * 1024u * 1024u;
        arena.startupArena = true;
        const auto arenaStartUs = sceKernelGetProcessTimeWide();
        arena.data = probeCdramAlloc(static_cast<unsigned>(arena.bytes),
            SCE_GXM_MEMORY_ATTRIB_READ, &arena.uid);
        const bool arenaCdram = arena.data != nullptr;
        if (!arena.data)
            arena.data = probeGpuAlloc(static_cast<unsigned>(arena.bytes),
                SCE_GXM_MEMORY_ATTRIB_READ, &arena.uid);
        if (arena.data)
            g_fieldTextureSlabs.push_back(arena);
        logging::writef("[NativeTextureArena] bytes=%u ready=%u cdram=%u startupUs=%llu\n",
            static_cast<unsigned>(arena.bytes), arena.data ? 1u : 0u,
            arenaCdram ? 1u : 0u,
            static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - arenaStartUs));
        // Optional reservation failure retains normal upload allocation.
    }

    std::memset(
        g_probeColorBuffer,
        0,
        static_cast<std::size_t>(gxmPitch) * kHeight *
            sizeof(std::uint32_t));

    SceDisplayFrameBuf gxmFb{};
    gxmFb.size = sizeof(gxmFb);
    gxmFb.base = g_probeColorBuffer;
    gxmFb.pitch = gxmPitch;
    gxmFb.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    gxmFb.width = kWidth;
    gxmFb.height = kHeight;

    const int displayResult =
        g_preserveLoadingScanout ? 0 : sceDisplaySetFrameBuf(&gxmFb, SCE_DISPLAY_SETBUF_NEXTFRAME);
    if (displayResult < 0) {
        char line[78];
        std::snprintf(
            line, sizeof(line),
            "[FAIL] GXM DISPLAY 0X%08X",
            static_cast<unsigned int>(displayResult));
        failure(line);
        return;
    }

    sceDisplayWaitVblankStart();

    // Renderer readiness belongs to the completed Neptune/GXM backend, not to
    // any optional regression asset. Authentic boot reaches native scenes
    // without ever calling load_basic_wing_viewer().
    g_viewerReady = true;
    g_probeDisplayingGxm = true;
    g_gxmDrawBuffer = 1;
    g_debugVisible = false;
    logging::writef("[GxmPatcher] ready buffer=%u/%u vertex=%u/%u fragment=%u/%u\n",
        sceGxmShaderPatcherGetBufferMemAllocated(g_probeShaderPatcher),patcherBufferSize,
        sceGxmShaderPatcherGetVertexUsseMemAllocated(g_probeShaderPatcher),patcherVertexUsseSize,
        sceGxmShaderPatcherGetFragmentUsseMemAllocated(g_probeShaderPatcher),patcherFragmentUsseSize);
    g_suppressGxmInitPassStatus = false;
    status("[PASS] GXM INITIALIZATION + VDP1 READY", 0xFF80E0FFu);
    std::printf("[GXM] black town boot framebuffer queued for display\n");
}

bool debug_console_visible()
{
    return g_debugVisible;
}

bool load_edge_idle_model(azel::BasicWingDebugMesh&& mesh)
{
    if (mesh.vertices.empty() ||
        mesh.vertices.size() != mesh.polygons * 6u ||
        mesh.polygonRecords.size() != mesh.polygons ||
        mesh.gouraud555.size() != mesh.polygons ||
        !mesh.mode1DecodeFullyResolved)
        return false;

    const unsigned models = mesh.models;
    const unsigned polygons = mesh.polygons;
    const unsigned decodedTextures = mesh.decodedTextures;
    g_edgeIdleCpuMesh = std::move(mesh);
    g_edgeIdleCpuReady = true;

    char line[78];
    std::snprintf(
        line, sizeof(line),
        "[PASS] EDGE IDLE %u MODELS / %u POLYS / %u TEX",
        models, polygons, decodedTextures);
    status(line, 0xFF70E0A0u);
    return true;
}

bool load_static_room_viewer(const azel::StaticRoomDebugMesh& mesh)
{
    if (mesh.vertices.empty() ||
        mesh.vertices.size() != mesh.polygons * 6u ||
        mesh.polygonRecords.size() != mesh.polygons ||
        mesh.gouraud555.size() != mesh.polygons)
        return false;

#if LAGI_FIELD_CRAM_REVERSE_INDEX
    resetCramUsers();
#endif
    g_staticRoomCpuMesh = mesh;
    g_liveTownMaterialCache.clear();
#if LAGI_FIELD_PLACEMENT_CACHE
    g_staticPrefixPlacements.clear();
#endif
    g_fieldTextureIndices.clear();
    g_fieldTextureIndexedCount = 0u;
    g_staticRoomCpuReady = true;
    g_viewMode = 7; // Full
    g_pendingViewMode = 7;

    g_townPlayerReady =
        mesh.cameraValid &&
        mesh.edgeTransformValid;
    if (g_townPlayerReady) {
        std::memcpy(
            g_townPlayerPosition,
            mesh.edgePosition,
            sizeof(g_townPlayerPosition));

        // edgeRotation[] is stored in turns. Y is the town heading.
        constexpr float kTau =
            6.28318530717958647692f;
        g_townPlayerYaw =
            mesh.edgeRotation[1] * kTau;
        std::memcpy(
            g_townCameraPosition,
            mesh.cameraPosition,
            sizeof(g_townCameraPosition));
        std::memcpy(
            g_townCameraRawPosition,
            mesh.cameraPosition,
            sizeof(g_townCameraRawPosition));
        std::memcpy(
            g_townCameraTarget,
            mesh.cameraTarget,
            sizeof(g_townCameraTarget));
        std::memcpy(
            g_townCameraUp,
            mesh.cameraUp,
            sizeof(g_townCameraUp));

        const float anchorY =
            mesh.edgePosition[1] +
            static_cast<float>(0x1800) / 65536.0f;
        const float ox =
            mesh.cameraPosition[0] - mesh.edgePosition[0];
        const float oy =
            mesh.cameraPosition[1] - anchorY;
        const float oz =
            mesh.cameraPosition[2] - mesh.edgePosition[2];
        g_townCameraDistance =
            std::sqrt(ox*ox + oy*oy + oz*oz);
        g_townCameraYaw = std::atan2(ox, oz);
        g_townCameraPitch =
            std::atan2(oy, std::sqrt(ox*ox + oz*oz));

        std::memcpy(
            g_pendingTownPlayerPosition,
            g_townPlayerPosition,
            sizeof(g_townPlayerPosition));
        g_pendingTownPlayerYaw = g_townPlayerYaw;
        std::memcpy(
            g_pendingTownCameraPosition,
            g_townCameraPosition,
            sizeof(g_townCameraPosition));
        std::memcpy(
            g_pendingTownCameraRawPosition,
            g_townCameraRawPosition,
            sizeof(g_townCameraRawPosition));
        std::memcpy(
            g_pendingTownCameraTarget,
            g_townCameraTarget,
            sizeof(g_townCameraTarget));
        std::memcpy(
            g_pendingTownCameraUp,
            g_townCameraUp,
            sizeof(g_townCameraUp));
        g_pendingTownCameraYaw = g_townCameraYaw;
        g_pendingTownCameraPitch = g_townCameraPitch;
        g_pendingTownCameraDistance = g_townCameraDistance;
        g_pendingTownPresentationValid = true;

        status(
            "[PASS] RUIN LIVE EDGE/FOLLOW STATE",
            0xFF70E0A0u);
    }

    if (g_edgeIdleCpuReady) {
        g_edgeFirstVertex =
            g_staticRoomCpuMesh.worldVertices.size();
        g_edgeFirstPolygon =
            g_staticRoomCpuMesh.polygonRecords.size();

        const std::uint16_t textureBase =
            static_cast<std::uint16_t>(
                g_staticRoomCpuMesh.decodedTextureData.size());

        g_staticRoomCpuMesh.worldVertices.insert(
            g_staticRoomCpuMesh.worldVertices.end(),
            g_edgeIdleCpuMesh.vertices.begin(),
            g_edgeIdleCpuMesh.vertices.end());
        g_staticRoomCpuMesh.worldLightingVertices.insert(
            g_staticRoomCpuMesh.worldLightingVertices.end(),
            g_edgeIdleCpuMesh.lightingVertices.begin(),
            g_edgeIdleCpuMesh.lightingVertices.end());
        g_staticRoomCpuMesh.vertices.insert(
            g_staticRoomCpuMesh.vertices.end(),
            g_edgeIdleCpuMesh.vertices.begin(),
            g_edgeIdleCpuMesh.vertices.end());
        g_staticRoomCpuMesh.lightingVertices.insert(
            g_staticRoomCpuMesh.lightingVertices.end(),
            g_edgeIdleCpuMesh.lightingVertices.begin(),
            g_edgeIdleCpuMesh.lightingVertices.end());
        g_staticRoomCpuMesh.polygonRecords.insert(
            g_staticRoomCpuMesh.polygonRecords.end(),
            g_edgeIdleCpuMesh.polygonRecords.begin(),
            g_edgeIdleCpuMesh.polygonRecords.end());
        g_staticRoomCpuMesh.gouraud555.insert(
            g_staticRoomCpuMesh.gouraud555.end(),
            g_edgeIdleCpuMesh.gouraud555.begin(),
            g_edgeIdleCpuMesh.gouraud555.end());
        g_staticRoomCpuMesh.decodedTextureData.insert(
            g_staticRoomCpuMesh.decodedTextureData.end(),
            g_edgeIdleCpuMesh.decodedTextureData.begin(),
            g_edgeIdleCpuMesh.decodedTextureData.end());

        for (const auto index : g_edgeIdleCpuMesh.polygonTextureIndices) {
            g_staticRoomCpuMesh.polygonTextureIndices.push_back(
                static_cast<std::uint16_t>(textureBase + index));
        }

        g_edgeShadowTownTextureIndices.clear();
        if (g_edgeShadowCpuReady &&
            !g_edgeShadowCpuMesh.decodedTextureData.empty()) {
            const std::uint16_t shadowTextureBase =
                static_cast<std::uint16_t>(
                    g_staticRoomCpuMesh.decodedTextureData.size());
            g_staticRoomCpuMesh.decodedTextureData.insert(
                g_staticRoomCpuMesh.decodedTextureData.end(),
                g_edgeShadowCpuMesh.decodedTextureData.begin(),
                g_edgeShadowCpuMesh.decodedTextureData.end());
            g_edgeShadowTownTextureIndices.reserve(
                g_edgeShadowCpuMesh.polygonTextureIndices.size());
            for (const auto index :
                 g_edgeShadowCpuMesh.polygonTextureIndices) {
                g_edgeShadowTownTextureIndices.push_back(
                    static_cast<std::uint16_t>(
                        shadowTextureBase + index));
            }
        }

        g_staticRoomCpuMesh.polygons +=
            g_edgeIdleCpuMesh.polygons;
        g_staticRoomCpuMesh.models +=
            g_edgeIdleCpuMesh.models;
        g_staticRoomCpuMesh.decodedTextures =
            static_cast<unsigned>(
                g_staticRoomCpuMesh.decodedTextureData.size());

        transformTownEdgeVertices();
        status(
            "[PASS] EDGE VISUAL MERGED INTO RUIN",
            0xFF70E0A0u);
    }

    computeDebugFrame(
        g_staticRoomCpuMesh.vertices,
        g_staticRoomViewCenter,
        g_staticRoomFitDistance);

    char line[78];
    std::snprintf(
        line, sizeof(line),
        "[PASS] RUIN ROOM %u OBJ / %u POLYS",
        mesh.objects,
        mesh.polygons);
    status(line, 0xFF70E0A0u);

    if (mesh.texturesFullyResolved) {
        char textureLine[78];
        std::snprintf(
            textureLine, sizeof(textureLine),
            "[PASS] RUIN ROOM %u TEXTURES",
            mesh.decodedTextures);
        status(textureLine, 0xFF80E0FFu);

        if (mesh.lightingValid) {
            status(
                "[PASS] RUIN SCENE LIGHTING DATA",
                0xFF80E0FFu);
        }
        if (mesh.cameraValid) {
            status(
                "[PASS] RUIN INITIAL TOWN CAMERA",
                0xFF80E0FFu);
        }
        if (!mesh.objectStates.empty() &&
            mesh.cellRadius > 0.0f) {
            status(
                "[PASS] RUIN AZEL GRID CULL + LOD",
                0xFF80E0FFu);
        }
    } else if (mesh.texturesValid) {
        status("[INFO] RUIN ROOM TEXTURES NEED CRAM", 0xFF80C0FFu);
    } else {
        status("[INFO] RUIN ROOM POLYGON COLOR FALLBACK", 0xFFB0B0B0u);
    }

    return true;
}

bool load_basic_wing_viewer()
{
    g_basicWingCpuMesh = {};
    if (!azel::build_basic_wing_debug_mesh(g_basicWingCpuMesh) ||
        g_basicWingCpuMesh.vertices.empty() ||
        g_basicWingCpuMesh.lightingVertices.size() !=
            g_basicWingCpuMesh.vertices.size() ||
        g_basicWingCpuMesh.vertices.size() > 65535) {
        g_basicWingCpuReady = false;
        g_viewerReady = false;
        return false;
    }

    if (g_basicWingCpuMesh.polygonRecords.size() !=
        g_basicWingCpuMesh.polygons) {
        g_basicWingCpuReady = false;
        g_viewerReady = false;
        return false;
    }

    // Basic Wing vertices and every animation frame remain in native Azel
    // game space. The debug viewer fits the model by camera distance only.
    computeDebugFrame(
        g_basicWingCpuMesh.vertices,
        g_basicWingViewCenter,
        g_basicWingFitDistance);

    g_viewYaw = 0.60f;
    g_viewPitch = -0.30f;
    g_viewDistance = g_basicWingFitDistance;
    g_viewMode = 0;
    g_basicWingAnimationFrame = 0;
    g_presentClockInitialized = false;
    g_lastPresentVcount = 0;
    g_basicWingCpuReady = true;
    g_viewerReady = true;

    lagi::platform::logging::writef(
        "[Viewer] Basic Wing game-space center=(%.5f,%.5f,%.5f) fit=%.5f AzelFOV=80\n",
        g_basicWingViewCenter[0],
        g_basicWingViewCenter[1],
        g_basicWingViewCenter[2],
        g_basicWingFitDistance);

    status("[PASS] DRAGON0 VDP1 212 RECORDS", 0xFF80E0FFu);
    if (g_basicWingCpuMesh.lightingPayloadValid)
        status("[PASS] DRAGON0 LIGHTING DATA", 0xFF80E0FFu);
    else
        failure("[FAIL] DRAGON0 LIGHTING DATA");

    if (g_basicWingCpuMesh.cgbReferencesValid)
        status("[PASS] DRAGON0 CGB REFERENCES", 0xFF80E0FFu);
    else
        failure("[FAIL] DRAGON0 CGB REFERENCES");

    if (g_basicWingCpuMesh.animationValid) {
        status("[PASS] DRAGON0 MORPH FLAP ANIM", 0xFF80E0FFu);
    } else {
        status("[INFO] DRAGON0 MORPH ANIM STATIC", 0xFF80C0FFu);
    }

    if (g_basicWingCpuMesh.mode1DecodeFullyResolved) {
        status("[PASS] DRAGON0 MODE1 TEXTURES", 0xFF80E0FFu);
    } else if (g_basicWingCpuMesh.mode1DecodeValid) {
        status("[INFO] DRAGON0 MODE1 NEEDS CRAM", 0xFF80C0FFu);
    } else {
        failure("[FAIL] DRAGON0 MODE1 DECODE");
    }
    return true;
}

bool load_edge_shadow_model(azel::BasicWingDebugMesh&& mesh)
{
    if (mesh.vertices.empty() ||
        mesh.vertices.size() != mesh.polygons * 6u ||
        mesh.polygonRecords.size() != mesh.polygons ||
        !mesh.mode1DecodeFullyResolved ||
        mesh.polygonTextureIndices.size() != mesh.polygons)
        return false;

    g_edgeShadowCpuMesh = std::move(mesh);
    g_edgeShadowCpuReady = true;

    char line[78];
    std::snprintf(
        line, sizeof(line),
        "[PASS] EDGE SHADOW %u POLYS / VDP1 MESH",
        g_edgeShadowCpuMesh.polygons);
    status(line, 0xFF70E0A0u);
    return true;
}


bool submit_vdp1_model(
    const Vdp1ModelSource& model,
    const Vdp1DrawState& drawState)
{
    g_liveTownCanonicalSubdivFull = false;
    if (!model.valid() || !g_probeContext ||
        !g_vdp1Vertices || !g_vdp1LightingVertices ||
        !g_vdp1Indices)
        return false;

    // Auditing the _visible materials_ is necessary before splitting VDP1
    // layers. The final combined VDP1 framebuffer cannot recover a higher-
    // priority pixel that an overlapping lower-priority draw replaced.
    // Only report when a native compositor is active; no per-frame texel walk.
    if (lagi::rbgLayerCompositeSupported(g_spriteColor) &&
        g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
        model.polygonTextureIndices != nullptr) {
        static unsigned traceBudget=3;
        static std::uint64_t lastKey=~std::uint64_t(0);
        const std::uint64_t key=(std::uint64_t(g_spriteColor.ccctl)<<48) |
            (std::uint64_t(g_spriteColor.spctl)<<32) |
            (std::uint64_t(g_spriteColor.priority[0])<<16) |
            std::uint64_t(g_nativeTextureGeneration&0xffffu);
        if(traceBudget && key!=lastKey) {
            lastKey=key;--traceBudget;
            unsigned counts[3][3]{};
            unsigned reported=0;
            std::vector<std::uint8_t> visited(g_vdp1GpuTextures.size()*3u,0u);
            for(std::size_t polygon=0;polygon<model.polygonCount;++polygon) {
                const unsigned textureIndex=model.polygonTextureIndices[polygon];
                if(textureIndex>=g_vdp1GpuTextures.size())continue;
                const bool shadow=g_liveTownShadowPolygonCount &&
                    polygon>=g_liveTownShadowFirstPolygon &&
                    polygon<g_liveTownShadowFirstPolygon+g_liveTownShadowPolygonCount;
                const bool edge=g_liveTownEdgePolygonCount &&
                    polygon>=g_liveTownEdgeFirstPolygon &&
                    polygon<g_liveTownEdgeFirstPolygon+g_liveTownEdgePolygonCount;
                const unsigned phase=edge?2u:(shadow?1u:0u);
                if(visited[phase*g_vdp1GpuTextures.size()+textureIndex])continue;
                visited[phase*g_vdp1GpuTextures.size()+textureIndex]=1u;
                const auto& t=g_vdp1GpuTextures[textureIndex];
                const auto coverage=lagi::vdp1PriorityCoverage(
                    t.nativeSelectorMask,g_spriteColor,g_spriteColor.prir&7);
                if(coverage.below)++counts[phase][0];
                if(coverage.above)++counts[phase][1];
                if(coverage.below && coverage.above)++counts[phase][2];
                if(coverage.below && reported<24u) {
                    ++reported;
                    logging::writef("[NativePriorityMaterial] phase=%u texture=%u selectorMask=%02X below=%u above=%u PMOD=%04X COLR=%04X SRCA=%04X SIZE=%04X\n",
                        phase,textureIndex,unsigned(t.nativeSelectorMask),
                        unsigned(coverage.below),unsigned(coverage.above),
                        t.cmdPmod,t.cmdColr,t.cmdSrca,t.cmdSize);
                }
            }
            logging::writef("[NativePriorityCoverage] CCCTL=%04X SPCTL=%04X PRISA=%04X PRISB=%04X PRIR=%04X world=%u/%u/%u shadow=%u/%u/%u edge=%u/%u/%u (below/above/mixed RBG)\n",
                g_spriteColor.ccctl,g_spriteColor.spctl,
                g_spriteColor.priority[0],g_spriteColor.priority[1],g_spriteColor.prir,
                counts[0][0],counts[0][1],counts[0][2],
                counts[1][0],counts[1][1],counts[1][2],
                counts[2][0],counts[2][1],counts[2][2]);
        }
    }

    const bool textured =
        drawState.mode == Vdp1RenderMode::Textured &&
        g_vdp1TexturedReady && model.texturesValid() &&
        g_vdp1TextureVertices && g_vdp1TextureIndices;
    const bool texturedLit =
        drawState.mode == Vdp1RenderMode::TexturedGouraud &&
        g_vdp1TexturedReady && model.texturesValid() &&
        g_vdp1GouraudVertices && g_vdp1TextureIndices;
    const bool gouraudGray =
        drawState.mode == Vdp1RenderMode::GouraudGrayscale &&
        g_vdp1GouraudVertices && g_vdp1TextureIndices;
    const bool wireframe =
        drawState.mode == Vdp1RenderMode::Wireframe;
    const bool subdividedTexturedLit =
        texturedLit &&
        (g_viewMode == 7 || g_viewMode == 13 || g_viewMode == 14 || g_viewMode == 15 || g_viewMode == 16 || g_viewMode == 17 || g_viewMode == 18 || g_viewMode == 19 || g_viewMode == 20 || g_viewMode == 21 || g_viewMode == 22 || g_viewMode == 23 || g_viewMode == 24) &&
        liveSubdivisionBuffersReady(model) &&
        g_texturedGouraudSubdivFragmentProgram;
    const bool subdividedGouraudGray =
        gouraudGray &&
        (g_viewMode == 10 || g_viewMode == 12) &&
        g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
        g_vdp1SubdivVertices && g_vdp1SubdivIndices &&
        g_vdp1SubdivVertexCapacity >= model.polygonCount * 9u &&
        g_vdp1SubdivIndexCapacity >= model.polygonCount * 24u &&
        g_gouraudSubdivVertexProgram &&
        g_gouraudSubdivGrayFragmentProgram;
    const bool subdividedGouraud =
        subdividedTexturedLit || subdividedGouraudGray;
    const bool gouraudPath =
        texturedLit || gouraudGray;
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
    bool useSplitStreams=subdividedTexturedLit &&
        g_residentVdp1Model==ResidentVdp1Model::LiveTown &&
        g_splitSubdivVertexProgram && g_splitMirrorsReady &&
        model.polygonCount<=neptune::kSubdivisionMaxQuads;
    if(useSplitStreams) {
        sceGxmSetVertexProgram(g_probeContext,g_splitSubdivVertexProgram);
        if(sceGxmSetVertexStream(g_probeContext,0,g_splitGeometry)<0 ||
           sceGxmSetVertexStream(g_probeContext,1,g_splitShade)<0)
            useSplitStreams=false;
    }
    if(!useSplitStreams)
#endif
    sceGxmSetVertexProgram(
        g_probeContext,
        subdividedGouraud
            ? g_gouraudSubdivVertexProgram
            : (gouraudPath
            ? g_gouraudPayloadVertexProgram
            : (textured
                ? g_textureVertexProgram
                : g_probeVertexProgram)));

    sceGxmSetFragmentProgram(
        g_probeContext,
        subdividedGouraud
            ? (subdividedTexturedLit
                ? g_texturedGouraudSubdivFragmentProgram
                : g_gouraudSubdivGrayFragmentProgram)
            : (texturedLit
            // Same edge selection and RGB555 result as the reference path;
            // shade/color arithmetic is FP16 to reduce SGX fragment pressure.
            ? g_texturedLitHalfFragmentProgram
            : (gouraudGray
                ? g_gouraudDebugFragmentProgram
                : (textured
                    ? g_textureFragmentProgram
                    : g_probeFragmentProgram))));

    // Winding compensation follows the projection actually used by the
    // current draw state. Field mode no longer receives the town X mirror,
    // so it does not need an extra rasterizer-side inversion.
    const SceGxmCullMode cullMode =
        wireframe
            ? SCE_GXM_CULL_NONE
            : (drawState.reverseCullWinding
                ? SCE_GXM_CULL_CCW
                : SCE_GXM_CULL_CW);
    sceGxmSetCullMode(g_probeContext, cullMode);
    sceGxmSetDefaultRegionClipAndViewport(
        g_probeContext,
        viewerRenderWidth() - 1,
        viewerRenderHeight() - 1);

    const SceGxmDepthFunc depthFunc =
        wireframe ? SCE_GXM_DEPTH_FUNC_LESS
                  : SCE_GXM_DEPTH_FUNC_LESS_EQUAL;
    sceGxmSetFrontDepthFunc(g_probeContext, depthFunc);
    sceGxmSetBackDepthFunc(g_probeContext, depthFunc);
#if LAGI_NATIVE_OCCLUSION_AUDIT
    if(g_nativeOcclusionReady &&
        g_nativeOcclusionPublication==azel_bridge::published_frame_number())
        logging::writef("[NativeOcclusionRasterState] publication=%llu cull=%u reverse=%u depth=%u viewport=%dx%d subdiv=%u certified=0\n",
            static_cast<unsigned long long>(g_nativeOcclusionPublication),
            unsigned(cullMode),unsigned(drawState.reverseCullWinding),unsigned(depthFunc),
            viewerRenderWidth(),viewerRenderHeight(),unsigned(subdividedTexturedLit));
#endif
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);

    const SceGxmPolygonMode polygonMode =
        wireframe ? SCE_GXM_POLYGON_MODE_LINE
                  : SCE_GXM_POLYGON_MODE_TRIANGLE_FILL;
    sceGxmSetFrontPolygonMode(g_probeContext, polygonMode);
    sceGxmSetBackPolygonMode(g_probeContext, polygonMode);

    void* uniformBuffer = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniformBuffer) < 0 || !uniformBuffer)
        return false;

    sceGxmSetUniformDataF(
        uniformBuffer,
        subdividedGouraud
            ? g_gouraudSubdivWvpParam
            : (gouraudPath
                ? g_gouraudPayloadWvpParam
                : (textured ? g_textureWvpParam : g_probeWvpParam)),
        0, 16, drawState.wvp);

    const void* vertexStream =
        subdividedGouraud
            ? static_cast<const void*>(g_vdp1SubdivVertices)
            : (gouraudPath
            ? static_cast<const void*>(g_vdp1GouraudVertices)
            : (textured
                ? static_cast<const void*>(g_vdp1TextureVertices)
                : static_cast<const void*>(g_vdp1Vertices)));

    #if NEPTUNE_SPLIT_SUBDIV_STREAMS
    if(!useSplitStreams)
    #endif
    if (sceGxmSetVertexStream(g_probeContext, 0, vertexStream) < 0)
        return false;

    if (textured) {
        const bool liveVisibility =
            g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
            g_liveTownGouraudPrepValid &&
            g_liveTownGouraudPrepPolygonCount == model.polygonCount &&
            g_liveTownGouraudPrep.size() == model.polygonCount;

        const unsigned int bucketCount =
            static_cast<unsigned int>(g_vdp1GpuTextures.size());
        if (!bucketCount)
            return false;

        static std::vector<unsigned int> counts;
        static std::vector<unsigned int> writes;
        counts.resize(bucketCount);
        writes.resize(bucketCount);

        const auto polygonVisible = [&](unsigned int p) {
            return !liveVisibility || g_liveTownGouraudPrep[p].visible;
        };

        const auto submitRange = [&](std::size_t first,
                                     std::size_t count,
                                     bool orderedShadow) -> bool {
            if (!count)
                return true;

            const std::size_t end =
                std::min(first + count, model.polygonCount);
            if (first >= end)
                return true;

            std::fill(counts.begin(), counts.end(), 0u);
            std::fill(writes.begin(), writes.end(), 0u);

            for (std::size_t p = first; p < end; ++p) {
                if (!polygonVisible(static_cast<unsigned int>(p)))
                    continue;
                const std::uint16_t textureIndex =
                    model.polygonTextureIndices[p];
                if (textureIndex < bucketCount)
                    counts[textureIndex] += 6u;
            }

            // Each ordered phase gets an immutable slice of the mapped
            // index buffer. GXM consumes draws asynchronously, so reusing
            // offset zero for world -> shadow -> Edge would let later CPU
            // writes corrupt indices still referenced by earlier draws.
            const unsigned int phaseBase =
                static_cast<unsigned int>(first * 6u);
            const unsigned int phaseCapacity =
                static_cast<unsigned int>((end - first) * 6u);
            unsigned int total = 0u;
            if (g_vdp1TextureBatches.size() < bucketCount)
                g_vdp1TextureBatches.resize(bucketCount);
            for (unsigned int t = 0; t < bucketCount; ++t) {
                g_vdp1TextureBatches[t].firstIndex =
                    phaseBase + total;
                g_vdp1TextureBatches[t].indexCount = counts[t];
                writes[t] = phaseBase + total;
                total += counts[t];
            }
            if (total > phaseCapacity ||
                phaseBase + total > model.vertexCount)
                return false;

            for (std::size_t p = first; p < end; ++p) {
                if (!polygonVisible(static_cast<unsigned int>(p)))
                    continue;
                const std::uint16_t textureIndex =
                    model.polygonTextureIndices[p];
                if (textureIndex >= bucketCount)
                    continue;
                unsigned int& write = writes[textureIndex];
                for (unsigned int k = 0; k < 6u; ++k)
                    g_vdp1TextureIndices[write++] =
                        static_cast<std::uint16_t>(p * 6u + k);
            }

            for (unsigned int t = 0; t < bucketCount; ++t) {
                const TextureBatch& batch = g_vdp1TextureBatches[t];
                if (!batch.indexCount)
                    continue;

                const bool mesh =
                    g_vdp1GpuTextures[t].mesh;
                if (orderedShadow) {
                    static unsigned int orderedShadowTraceBudget = 8u;
                    if (orderedShadowTraceBudget != 0u) {
                        logging::writef(
                            "[PresentationTrace][MeshDraw] tex=%u indices=%u "
                            "mesh=%u\n",
                            t,
                            batch.indexCount,
                            mesh ? 1u : 0u);
                        --orderedShadowTraceBudget;
                    }
                    // Preserve the native mesh phase, but field meshes are
                    // scene geometry (including waterfalls), not unconditional
                    // HUD overdraw. Field meshes compare/write scene depth;
                    // discarded stipple texels still leave holes. Keep town
                    // shadow overdraw semantics unchanged.
                    sceGxmSetFrontPolygonMode(
                        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
                    sceGxmSetBackPolygonMode(
                        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
                    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
                    sceGxmSetFrontDepthFunc(
                        g_probeContext, lagi::native_scene_depth_mode(g_sceneGameMode) ? depthFunc : SCE_GXM_DEPTH_FUNC_ALWAYS);
                    sceGxmSetBackDepthFunc(
                        g_probeContext, lagi::native_scene_depth_mode(g_sceneGameMode) ? depthFunc : SCE_GXM_DEPTH_FUNC_ALWAYS);
                    sceGxmSetFrontDepthWriteEnable(
                        g_probeContext, lagi::native_scene_depth_mode(g_sceneGameMode) ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED);
                    sceGxmSetBackDepthWriteEnable(
                        g_probeContext, lagi::native_scene_depth_mode(g_sceneGameMode) ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED);
                }

                const bool blended = lagi::vdp1_half_transparent(g_vdp1GpuTextures[t].cmdPmod);
                sceGxmSetFragmentProgram(
                    g_probeContext,
                    blended ? g_nativeBlendPrograms[mesh ? BlendMesh : BlendTexture] :
                    (mesh ? g_meshTextureFragmentProgram : g_textureFragmentProgram));
                sceGxmSetFragmentTexture(
                    g_probeContext, 0, &g_vdp1GpuTextures[t].texture);
                if (blended) {
                    sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
                    sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
                }
                sceGxmDraw(
                    g_probeContext,
                    SCE_GXM_PRIMITIVE_TRIANGLES,
                    SCE_GXM_INDEX_FORMAT_U16,
                    g_vdp1TextureIndices + batch.firstIndex,
                    batch.indexCount);

                if (blended && !orderedShadow) {
                    sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_ENABLED);
                    sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_ENABLED);
                }

                if (orderedShadow) {
                    sceGxmSetCullMode(g_probeContext, cullMode);
                    sceGxmSetFrontDepthFunc(g_probeContext, depthFunc);
                    sceGxmSetBackDepthFunc(g_probeContext, depthFunc);
                    sceGxmSetFrontDepthWriteEnable(
                        g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);
                    sceGxmSetBackDepthWriteEnable(
                        g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);
                    sceGxmSetFrontPolygonMode(g_probeContext, polygonMode);
                    sceGxmSetBackPolygonMode(g_probeContext, polygonMode);
                }
            }
            return true;
        };

        if (g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
            !g_sceneSubmissionRanges.empty()) {
            for(const auto& range:g_sceneSubmissionRanges) {
                const std::size_t end=std::min(range.first+range.count,model.polygonCount);
                for(std::size_t p=range.first;p<end;) {
                    const unsigned texture=model.polygonTextureIndices[p];
                    const bool ordered=(model.polygons[p].cmdPmod&0x0100u) ||
                        lagi::vdp1_half_transparent(model.polygons[p].cmdPmod);
                    std::size_t next=p+1;
                    if(ordered) {
                        // Preserve Saturn submission order for mesh and
                        // half-transparency, including the source material.
                        while(next<end &&
                            model.polygonTextureIndices[next]==texture &&
                            ((model.polygons[next].cmdPmod&0x0100u) ||
                             lagi::vdp1_half_transparent(model.polygons[next].cmdPmod)))
                            ++next;
                    } else {
                        // Ordinary opaque geometry is depth-tested. Bucket
                        // the entire contiguous opaque phase by texture,
                        // rather than issuing one draw and scanning every
                        // texture bucket for each consecutive material run.
                        // This matches FULL's draw batching without moving
                        // any mesh/blended polygons across an opaque phase.
                        while(next<end &&
                            !(model.polygons[next].cmdPmod&0x0100u) &&
                            !lagi::vdp1_half_transparent(model.polygons[next].cmdPmod))
                            ++next;
                    }
                    if(!submitRange(p,next-p,ordered))return false;
                    p=next;
                }
            }
            if(g_liveTownShadowPolygonCount &&
                !submitRange(g_liveTownShadowFirstPolygon,g_liveTownShadowPolygonCount,true))return false;
            if(g_liveTownEdgePolygonCount &&
                !submitRange(g_liveTownEdgeFirstPolygon,g_liveTownEdgePolygonCount,false))return false;
            const std::size_t tail=g_liveTownEdgeFirstPolygon+g_liveTownEdgePolygonCount;
            if(g_liveTownEdgePolygonCount && tail<model.polygonCount &&
                !submitRange(tail,model.polygonCount-tail,false))return false;
            return true;
        }

        return submitRange(0u, model.polygonCount, false);
    }

    if (subdividedGouraud) {
        const bool useLiveTownPrep =
            g_liveTownGouraudPrepValid &&
            model.vertices == g_liveTownGouraudPrepVertices &&
            model.polygonCount == g_liveTownGouraudPrepPolygonCount &&
            g_liveTownGouraudPrep.size() == model.polygonCount;
        if (!useLiveTownPrep)
            return false;

        g_profileGouraudProjectUs = 0u;
        g_profileGouraudPayloadUs = 0u;
        g_profileGouraudBucketUs = 0u;
        g_profileGouraudIndexUs = 0u;
        g_profileGouraudDrawUs = 0u;

        static const unsigned int cornerVertex[4] = {0u, 1u, 2u, 5u};

        const unsigned int bucketCount =
            subdividedTexturedLit
                ? static_cast<unsigned int>(g_vdp1GpuTextures.size())
                : 1u;
        if (!bucketCount)
            return false;

        static std::vector<unsigned int> batchCounts;
        static std::vector<unsigned int> batchWrite;
        static std::vector<unsigned int> activeBuckets;
        static std::vector<std::uint8_t> visibleQuads;
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
        const bool nativeOrdered=subdividedTexturedLit &&
            g_residentVdp1Model==ResidentVdp1Model::LiveTown;
        // The ordered path never reads or writes fallback texture buckets.
        if(!nativeOrdered) {
#endif
        batchCounts.assign(bucketCount, 0u);
        batchWrite.assign(bucketCount, 0u);
        activeBuckets.reserve(bucketCount);
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
        }
#endif
        visibleQuads.assign(model.polygonCount, 0u);

        const std::uint64_t tPayload = sceKernelGetProcessTimeWide();
        // Use the existing ordered timing cadence to attribute residency
        // exclusions before payload generation, without GPU serialization.
        static unsigned nativeOrderedSample=0;
        const bool sampleOrderedPerf=subdividedTexturedLit &&
            g_residentVdp1Model==ResidentVdp1Model::LiveTown &&
            g_viewMode==7 && (g_sceneGameMode==1u || g_sceneGameMode==2u) &&
            nativeOrderedSample++%60u==0u;
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
        struct OrderedResidencySample {
            unsigned ranges=0,invalid=0,noModel=0,billboard=0,dynamic=0,
                animatedColor=0,localOrigin=0,partialVisibility=0,
                badTexture=0,overlap=0,resource=0,eligible=0,
                acquireMiss=0,certified=0;
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
            unsigned partialCandidates=0,partialHits=0,partialMisses=0,
                partialResourceRejected=0,hiddenRanges=0,
                partialDraws=0,partialQuads=0;
#endif
            unsigned residentQuads=0,noBinding=0,noGeometry=0,
                proofBlocked=0,crossRange=0,forced=0,bindFailed=0,
                fallbackQuads=0;
        } residencySample;
#endif
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
        const bool primary=splitSubdivisionPrimary();
#endif
        const bool sceneStaticPositions =
            model.vertices == g_sceneCpuMesh.vertices.data();
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
        if (sceneStaticPositions && g_liveTownRetainedSubdivPolygons &&
            primary != g_liveTownCanonicalSubdivPrimary) {
            g_sceneSubdivPositionValid.clear();
            g_liveTownRetainedSubdivPolygons = 0;
        }
#endif
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ && LAGI_FIELD_SUBDIV_CACHE
        const auto pendingUv=[&](std::size_t p) {
            return p<g_sceneSubdivUvStates.size() && g_sceneSubdivUvStates[p].pending;
        };
        const auto restoreUv=[&](std::size_t p) {
            if(!pendingUv(p)) return;
            auto& uv=g_sceneSubdivUvStates[p];
            bool hit=false;
            const auto& grid=g_fieldSubdivUvCache.get(
                uv.width,uv.height,uv.flip,fillMidpointGrid3x3,hit);
            const auto first=p*neptune::kSubdivisionVerticesPerQuad;
            for(unsigned i=0;i<neptune::kSubdivisionVerticesPerQuad;++i) {
                if(!primary) {
                    g_vdp1SubdivVertices[first+i].u=grid.u[i];
                    g_vdp1SubdivVertices[first+i].v=grid.v[i];
                }
                if(g_splitMirrorsReady) {
                    g_splitGeometry[first+i].u=grid.u[i];
                    g_splitGeometry[first+i].v=grid.v[i];
                }
            }
            if(g_splitMirrorsReady) g_modelGeometryRevisions.wrote(p);
            uv.pending=false;
            ++g_modelRestoredUVQuads;
        };
#endif
        if (sceneStaticPositions && g_sceneSubdivPositionValid.size() !=
                g_liveTownStaticPolygonCount) {
            if (g_liveTownRetainedSubdivPolygons)
                g_sceneSubdivPositionValid.resize(g_liveTownStaticPolygonCount, 0u);
            else
                g_sceneSubdivPositionValid.assign(g_liveTownStaticPolygonCount, 0u);
        }
        g_sceneSubdivShadeStates.resize(model.polygonCount);
#if LAGI_FIELD_SUBDIV_CACHE
        const bool fieldSlotReuse=sceneStaticPositions && g_sceneGameMode==3u &&
            g_viewMode==7 && !g_fieldProbeActive;
        if(fieldSlotReuse)g_fieldSubdivPositionSlots.resize(model.polygonCount);
        else g_fieldSubdivPositionSlots.clear();
#if LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
        // Only the canonical split stream in FULL native rendering is
        // eligible. Reset on any static/dynamic boundary change so a
        // former static slot can never carry an old dynamic certificate.
        const bool dynamicSlotReuse=sceneStaticPositions && primary &&
            useSplitStreams && g_splitMirrorsReady && g_viewMode==7 &&
            !g_fieldProbeActive &&
            g_residentVdp1Model==ResidentVdp1Model::LiveTown;
        static std::size_t dynamicSlotPrefix=0;
        if(!dynamicSlotReuse || dynamicSlotPrefix!=g_liveTownStaticPolygonCount)
            g_nativeDynamicSubdivSlots.clear();
        dynamicSlotPrefix=g_liveTownStaticPolygonCount;
        if(dynamicSlotReuse)g_nativeDynamicSubdivSlots.resize(
            model.polygonCount>dynamicSlotPrefix?model.polygonCount-dynamicSlotPrefix:0);
        unsigned dynamicCandidates=0,dynamicHits=0,dynamicWrites=0;
#endif
#endif
        // GPU-only vertical-position experiment. Never modify Azel's
        // authoritative CPU model or the production FULL view.
        const unsigned circleHeightMode=(g_viewMode>=21 && g_viewMode<=23)
            ? unsigned(g_viewMode) : 0u;
        const float circleHeightOffset=circleHeightMode==21u ? -0.01514f :
            (circleHeightMode==22u ? -0.03014f :
            (circleHeightMode==23u ? -0.04514f : 0.0f));
        unsigned circleMaterialMatches=0u;
        if(model.polygonCount>637u) {
            for(unsigned p=626u;p<=637u;++p)
                circleMaterialMatches+=unsigned(model.polygons[p].cmdColr==0x2100u);
        }
        const bool circleIdentified=circleMaterialMatches>=2u;
        static unsigned previousCircleHeightMode=~0u;
        if(previousCircleHeightMode!=circleHeightMode) {
            previousCircleHeightMode=circleHeightMode;
            // Invalidate cached static GPU coordinates on transitions,
            // including when returning from a diagnostic to FULL.
            if(sceneStaticPositions && circleIdentified) {
                for(unsigned p=626u;p<=637u && p<g_sceneSubdivPositionValid.size();++p)
                    g_sceneSubdivPositionValid[p]=0u;
            }
            logging::writef("[VDP1CircleHeight] view=%u offsetY=%.5f identified=%u matches=%u restoredOnExit=1 gpuOnly=1\n",
                g_viewMode,double(circleHeightOffset),unsigned(circleIdentified),
                circleMaterialMatches);
        }
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
        // Transaction-local descriptors are built once, before any XYZ
        // generation. Do not retain naked GPU pointers across frames.
        struct ResidentModelBinding {
            std::size_t first=0,count=0;
            const neptune::SubdivisionGeometryVertex* geometry=nullptr;
            const neptune::SubdivisionGeometryVertex* auditGeometry=nullptr;
            neptune::GeometryRepresentationKey key{};
            std::weak_ptr<const void> owner;
            neptune::ResidentGeometryDependencies dependencies;
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
            bool partialCertified=false;
#endif
        };
        static std::vector<ResidentModelBinding> residentBindings;
        static std::vector<int> residentPolygonBinding;
        residentBindings.clear();
        residentPolygonBinding.clear();
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
        // Only slots whose canonical XYZ was actually omitted are marked.
        // A deferred slot must never be treated as valid flattened storage.
        static std::vector<std::uint8_t> deferredXYZ;
        deferredXYZ.clear();
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
        // Conservative transaction-local certificate: once set, keep it
        // true even if a later fallback restores every outstanding slot.
        bool canonicalRestorePending=false;
#endif
#endif
        const auto residentSerial=g_geometrySubmissionEpoch.active();
        const bool auditResident=residentSerial%120u==1u;
        const bool tryResidentModels=primary && useSplitStreams &&
            subdividedTexturedLit && g_residentVdp1Model==ResidentVdp1Model::LiveTown &&
            g_residentTopology && model.polygonCount<=neptune::kSubdivisionMaxQuads &&
            sceneStaticPositions && g_viewMode==7 && !g_fieldProbeActive &&
            residentSerial && g_geometryPhysicalRanges;
        if(tryResidentModels) {
            const auto started=sceKernelGetProcessTimeWide();
            auto& arena=*g_geometryPhysicalRanges;
            auto* base=static_cast<unsigned char*>(g_geometryArenaMemory);
            if(auditResident)g_residentModelGeometry.sweep(arena,residentSerial);
            residentPolygonBinding.assign(model.polygonCount,-1);
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
            deferredXYZ.assign(model.polygonCount,0u);
#endif
            const auto& sources=azel_bridge::published_submissions();
            for(const auto& range:g_sceneSubmissionRanges) {
                ++g_modelResidentCandidates;
                if(sampleOrderedPerf) ++residencySample.ranges;
                if(!range.count || range.first>=model.polygonCount ||
                    range.count>model.polygonCount-range.first ||
                    range.azelOrder>=sources.size()) {
                    if(sampleOrderedPerf) ++residencySample.invalid;
                    continue;
                }
                const auto& source=sources[range.azelOrder];
                const auto& state=source.state;
                if(source.adaptedModelIndex<0 || !state.hasModelMatrix) {
                    if(sampleOrderedPerf) ++residencySample.noModel;
                    continue;
                }
                if(state.billboard) {
                    if(sampleOrderedPerf) ++residencySample.billboard;
                    continue;
                }
                if(liveTownSubmissionIsDynamic(source)) {
                    if(sampleOrderedPerf) ++residencySample.dynamic;
                    continue;
                }
                if(state.animatedColorCount) {
                    if(sampleOrderedPerf) ++residencySample.animatedColor;
                    continue;
                }
                if(state.localCoordinatesX!=176 || state.localCoordinatesY!=112) {
                    if(sampleOrderedPerf) ++residencySample.localOrigin;
                    continue;
                }
                const bool staticRange=range.first<g_liveTownStaticPolygonCount &&
                    range.count<=g_liveTownStaticPolygonCount-range.first;
                // Check pending canonical position work during the existing
                // visibility walk instead of traversing the range again.
                const bool retainedRange = staticRange &&
                    range.first + range.count <= g_liveTownRetainedSubdivPolygons;
                bool needsCertificate = auditResident ||
                    (g_liveTownStaticRebuilt && !retainedRange);
                const bool checkPositionValidity=staticRange && !needsCertificate;
                bool full=true;
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                // Only an already-certified immutable static range may
                // bypass the fully-visible gate. On byte-audit frames the
                // original canonical policy remains authoritative.
                const bool partialAllowed=staticRange && !auditResident;
#if NEPTUNE_RESIDENT_HIDDEN_FAST_REJECT
                // Visibility has already been computed. All-hidden ranges
                // cannot contribute a draw; avoid visiting texture, binding
                // and canonical-validity arrays for each hidden quad.
                if(partialAllowed && !g_liveTownGouraudPrep[range.first].visible &&
                    std::none_of(g_liveTownGouraudPrep.begin()+range.first+1,
                        g_liveTownGouraudPrep.begin()+range.first+range.count,
                        [](const auto& prep){return prep.visible;})) {
                    ++g_modelResidentVisibilityRejected;
                    if(sampleOrderedPerf) {
                        ++residencySample.partialVisibility;
                        ++residencySample.hiddenRanges;
                    }
                    continue;
                }
#endif
                bool partial=false,anyVisible=false;
#endif
                for(std::size_t p=range.first;p<range.first+range.count;++p) {
                    const bool visible=g_liveTownGouraudPrep[p].visible;
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                    anyVisible=anyVisible||visible;
                    if(!visible && partialAllowed) partial=true;
                    const bool rejectVisibility=!visible&&!partialAllowed;
#else
                    const bool rejectVisibility=!visible;
#endif
                    if(rejectVisibility ||
                        model.polygonTextureIndices[p]>=bucketCount ||
                        residentPolygonBinding[p]>=0) {
                        if(sampleOrderedPerf) {
                            if(rejectVisibility)
                                ++residencySample.partialVisibility;
                            else if(model.polygonTextureIndices[p]>=bucketCount)
                                ++residencySample.badTexture;
                            else ++residencySample.overlap;
                        }
                        full=false;break;
                    }
                    if(checkPositionValidity && (!g_sceneSubdivPositionValid[p]
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ && LAGI_FIELD_SUBDIV_CACHE
                        || pendingUv(p)
#endif
                        ))
                        needsCertificate=true;
                }
                if(!full) { ++g_modelResidentVisibilityRejected;continue; }
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                if(partial && !anyVisible) {
                    ++g_modelResidentVisibilityRejected;
                    if(sampleOrderedPerf) {
                        ++residencySample.partialVisibility;
                        ++residencySample.hiddenRanges;
                    }
                    continue;
                }
                if(partial) {
                    // Even a valid canonical slot cannot stand in for an
                    // exact resident certificate on this path.
                    needsCertificate=true;
                    if(sampleOrderedPerf) ++residencySample.partialCandidates;
                }
#endif
                const auto index=static_cast<std::uint32_t>(source.adaptedModelIndex);
                ++g_modelResidentOwnerLookups;
                const auto resource=azel_bridge::published_geometry_resource(index,source.modelGeneration);
                const auto* snapshot=resource.model;
                if(!resource.key.valid() || !snapshot || snapshot->polygons.size()!=range.count ||
                    (snapshot->polygons.size()==6u && snapshot->vertices.size()==36u)) {
                    if(sampleOrderedPerf) {
                        ++residencySample.resource;
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                        if(partial) ++residencySample.partialResourceRejected;
#endif
                    }
                    continue;
                }
                ResidentModelBinding binding{};
                binding.first=range.first;binding.count=range.count;
                binding.key.source=resource.key;
                binding.key.layout=2u;
                binding.key.coordinateConvention=1u;
                binding.key.space=neptune::GeometrySpace::Transformed;
                std::copy_n(state.modelMatrix,12,binding.key.transform.begin());
                binding.owner=resource.owner;
                // Certificates initially target the static prefix on rebuilds
                // or outstanding invalid slots. Audits force canonical writes.
                if(staticRange && needsCertificate &&
                    !g_residentModelGeometry.proofFailed() &&
                    !g_residentModelGeometry.certificateFailed()) {
                    ++g_modelPreflightCandidates;
                    const auto readDependency=[&](std::size_t p,
                        neptune::ResidentQuadDependency& dep) {
                        const auto textureIndex=model.polygonTextureIndices[p];
                        if(textureIndex>=model.textureCount ||
                            p>=g_sceneSubdivUvStates.size()) return false;
                        const auto& texture=model.textures[textureIndex];
                        const auto& uv=g_sceneSubdivUvStates[p];
                        const unsigned flip=model.polygons[p].textureFlip()&3u;
                        if(!texture.width || !texture.height ||
                            uv.width!=texture.width || uv.height!=texture.height ||
                            uv.flip!=flip) return false;
                        dep.width=texture.width;dep.height=texture.height;dep.flip=flip;
                        for(unsigned c=0;c<4;++c) {
                            const auto& v=model.vertices[p*6u+cornerVertex[c]];
                            dep.xyz[c*3u]=v.x;dep.xyz[c*3u+1u]=v.y;dep.xyz[c*3u+2u]=v.z;
                        }
                        return true;
                    };
                    const auto bytes=range.count*neptune::kSubdivisionVerticesPerQuad*
                        sizeof(neptune::SubdivisionGeometryVertex);
                    const auto allocation=g_residentModelGeometry.findCertified(arena,
                        binding.key,binding.owner,range.count,bytes,residentSerial,
                        [&](std::size_t i,const neptune::ResidentQuadDependency& expected) {
                            neptune::ResidentQuadDependency current{};
                            return readDependency(range.first+i,current) && current==expected;
                        });
                    if(allocation) {
                        if(sampleOrderedPerf) ++residencySample.certified;
                        const auto* resident=reinterpret_cast<const neptune::SubdivisionGeometryVertex*>(
                            base+allocation.offset);
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
                        // Never omit canonical writes on audit frames.
                        if(!auditResident) binding.geometry=resident;
                        else binding.auditGeometry=resident;
#else
                        binding.auditGeometry=resident;
#endif
                    } else {
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                        // Invisible canonical slots were not generated.
                        // Never acquire, upload, or certify such a range.
                        if(!partial) {
#endif
                        // Only misses need a certificate candidate after canonical generation.
                        binding.dependencies.reserve(range.count);
                        for(std::size_t i=0;i<range.count;++i) {
                            neptune::ResidentQuadDependency dep{};
                            if(!readDependency(range.first+i,dep)) {
                                binding.dependencies.clear();
                                break;
                            }
                            binding.dependencies.push_back(dep);
                        }
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                        }
#endif
                    }
                }
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                if(partial) {
                    // A failed or disabled proof is a normal canonical
                    // fallback, not permission to use uninitialized XYZ/UV.
                    if(!binding.geometry) {
                        ++g_modelResidentVisibilityRejected;
                        if(sampleOrderedPerf) {
                            ++residencySample.partialVisibility;
                            ++residencySample.partialMisses;
                        }
                        continue;
                    }
                    binding.partialCertified=true;
                    if(sampleOrderedPerf) ++residencySample.partialHits;
                }
#endif
                if(sampleOrderedPerf) ++residencySample.eligible;
                ++g_modelResidentEligible;
                const auto bindingIndex=static_cast<int>(residentBindings.size());
                residentBindings.push_back(std::move(binding));
                for(std::size_t p=range.first;p<range.first+range.count;++p)
                    residentPolygonBinding[p]=bindingIndex;
            }
            const auto elapsed=sceKernelGetProcessTimeWide()-started;
            g_modelPreflightUs+=elapsed;
            g_modelResidentPrepareUs+=elapsed;
        }
#endif
        for (unsigned int p = 0;
             p < static_cast<unsigned int>(model.polygonCount); ++p) {
            if (!g_liveTownGouraudPrep[p].visible)
                continue;
            if (subdividedGouraudGray &&
                (model.polygons[p].cmdPmod & 0x0100u))
                continue;

            const std::uint16_t textureIndex =
                subdividedTexturedLit ? model.polygonTextureIndices[p] : 0u;
            if (textureIndex >= bucketCount)
                continue;

#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ && LAGI_FIELD_SUBDIV_CACHE
            if(pendingUv(p)) {
                const int binding=tryResidentModels?residentPolygonBinding[p]:-1;
                if(binding<0 || !residentBindings[static_cast<std::size_t>(binding)].geometry)
                    restoreUv(p);
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
                else canonicalRestorePending=true;
#endif
            }
#endif
            const auto& a =
                model.vertices[p * 6u + cornerVertex[0]];
            const auto& b =
                model.vertices[p * 6u + cornerVertex[1]];
            const auto& c =
                model.vertices[p * 6u + cornerVertex[2]];
            const auto& d =
                model.vertices[p * 6u + cornerVertex[3]];
            const auto& shade = model.gouraud555[p];

            const bool heightTarget=circleIdentified &&
                p>=626u && p<=637u && model.polygons[p].cmdColr==0x2100u;
            bool updatePosition =
                (heightTarget && circleHeightMode!=0u) ||
                (g_liveTownStaticRebuilt &&
                    (!sceneStaticPositions || p >= g_liveTownRetainedSubdivPolygons)) ||
                p >= static_cast<unsigned int>(
                    g_liveTownStaticPolygonCount) ||
                (sceneStaticPositions && !g_sceneSubdivPositionValid[p]);
#if LAGI_FIELD_SUBDIV_CACHE
            if (!updatePosition && sceneStaticPositions && g_liveTownStaticRebuilt &&
                p < g_liveTownRetainedSubdivPolygons)
                LAGI_SUBDIV_COUNT(positionPrefixReused);
            // Reassigned slots lose validity. A physical slot can
            // nevertheless still contain exactly the right XYZ.
            // Never read the mapped buffer to decide, and never use stale
            // tags for a dynamic overwrite or a diagnostic height offset.
            if(fieldSlotReuse && updatePosition) {
                auto& slot=g_fieldSubdivPositionSlots[p];
                if(p<g_liveTownStaticPolygonCount) {
                    LAGI_SUBDIV_COUNT(positionCandidates);
                    const std::array<float,12> corners={
                        a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z,d.x,d.y,d.z};
                    if(slot.matches(corners)) {
                        updatePosition=false;
                        LAGI_SUBDIV_COUNT(positionReused);
                    } else {
                        slot.remember(corners);
                        LAGI_SUBDIV_COUNT(positionWrites);
                    }
                } else slot.invalidate();
            }
#if LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
            lagi::FieldSubdivPositionSlot* dynamicSlot=nullptr;
            std::array<float,12> dynamicCorners{};
            if(dynamicSlotReuse && p>=dynamicSlotPrefix) {
                dynamicSlot=&g_nativeDynamicSubdivSlots[p-dynamicSlotPrefix];
                dynamicCorners={a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z,d.x,d.y,d.z};
                ++dynamicCandidates;
                if(dynamicSlot->matches(dynamicCorners)) {
                    updatePosition=false;
                    ++dynamicHits;
                } else dynamicSlot->invalidate();
            }
#endif
#endif

#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
            if(tryResidentModels && updatePosition && !auditResident) {
                const auto index=residentPolygonBinding[p];
                if(index>=0 && residentBindings[static_cast<std::size_t>(index)].geometry) {
                    updatePosition=false;
                    deferredXYZ[p]=1u;
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
                    canonicalRestorePending=true;
#endif
                    ++g_modelDeferredXYZQuads;
                    // Existing field-slot bookkeeping may have remembered the
                    // new corners above. They are NOT present in this slot.
#if LAGI_FIELD_SUBDIV_CACHE
                    if(p<g_fieldSubdivPositionSlots.size())
                        g_fieldSubdivPositionSlots[p].invalidate();
#endif
                    g_sceneSubdivPositionValid[p]=0u;
                }
            }
#endif
            // Compare authored corner bits in CPU memory. Identical inputs
            // produce identical midpoint shade payloads; avoid reading the
            // GPU-mapped stream merely to decide whether to write it again.
            std::array<std::uint32_t,12> shadeBits{};
            static_assert(sizeof(shade.corner)==sizeof(shadeBits));
            std::memcpy(shadeBits.data(),shade.corner,sizeof(shade.corner));
            auto& shadeState=g_sceneSubdivShadeStates[p];
            const bool updateShade=!shadeState.valid ||
                shadeState.cornerBits!=shadeBits;
            float gridR[9], gridG[9], gridB[9];
#if LAGI_NATIVE_COARSE_AUDIT
            if(g_coarse.capture && p<g_coarse.writes.size())
                g_coarse.writes[p]=std::uint8_t(unsigned(updatePosition)+2u*unsigned(updateShade));
#endif
            if (updateShade || g_fieldProbeActive) {
#if LAGI_NATIVE_NEON_SHADE_GRID
                // Native FULL only. Unusual inputs and diagnostic views
                // retain the original scalar per-channel operation order.
                if(!(lagi::g_nativeNeonShadeGridReady && sceneStaticPositions &&
                    g_viewMode==7 && !g_fieldProbeActive &&
                    lagi::native_neon_shade_grid(shade.corner,gridR,gridG,gridB)))
#endif
                {
                    fillMidpointGrid3x3(
                        shade.corner[0][0], shade.corner[1][0],
                        shade.corner[2][0], shade.corner[3][0], gridR);
                    fillMidpointGrid3x3(
                        shade.corner[0][1], shade.corner[1][1],
                        shade.corner[2][1], shade.corner[3][1], gridG);
                    fillMidpointGrid3x3(
                        shade.corner[0][2], shade.corner[1][2],
                        shade.corner[2][2], shade.corner[3][2], gridB);
                }
            }

            float gridX[9], gridY[9], gridZ[9];
            if (updatePosition) {
                fillMidpointGrid3x3(a.x, b.x, c.x, d.x, gridX);
                fillMidpointGrid3x3(a.y, b.y, c.y, d.y, gridY);
                fillMidpointGrid3x3(a.z, b.z, c.z, d.z, gridZ);
                if(heightTarget && circleHeightMode!=0u)
                    for(float& y : gridY)y+=circleHeightOffset;
            }

            const unsigned int baseVertex = p * 9u;
            // Diagnose the actual stale XYZ payload before repairing a quad
            // first revealed on a cache-hit frame. Bounded independently of
            // the earlier probe window so a return flight can still report it.
            static unsigned int positionRepairBudget = 0u;
            if (sceneStaticPositions && updatePosition &&
                !g_liveTownStaticRebuilt && p < g_liveTownStaticPolygonCount &&
                positionRepairBudget != 0u) {
                unsigned int mismatches = 0u;
                for (unsigned int i = 0; i < 9u; ++i) {
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                    const auto dst=primary?readPrimarySubdivisionVertex(baseVertex+i):g_vdp1SubdivVertices[baseVertex+i];
#else
                    const auto& dst = g_vdp1SubdivVertices[baseVertex + i];
#endif
                    if (dst.x != gridX[i] || dst.y != gridY[i] || dst.z != gridZ[i])
                        ++mismatches;
                }
                if (mismatches != 0u) {
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                    const auto old=primary?readPrimarySubdivisionVertex(baseVertex):g_vdp1SubdivVertices[baseVertex];
#else
                    const auto& old = g_vdp1SubdivVertices[baseVertex];
#endif
                    logging::writef(
                        "[FieldPositionRepair] p=%u modelBase=%u local=%u "
                        "texture=%u staleVertices=%u/9 old=%.5f,%.5f,%.5f "
                        "current=%.5f,%.5f,%.5f\n",
                        p, model.polygons[p].model, model.polygons[p].polygonInModel,
                        model.polygonTextureIndices[p], mismatches,
                        old.x, old.y, old.z, gridX[0], gridY[0], gridZ[0]);
                    --positionRepairBudget;
                }
            }
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
            if(primary) {
                if(useSplitStreams) g_splitAvoidedBytes+=9u*(unsigned(updatePosition)*12u+unsigned(updateShade)*12u);
                else g_splitFallbackBytes+=9u*sizeof(SubdivGouraudVertex);
            }
#endif
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
            // Nothing in the nine-vertex loop writes unless an input changed
            // or the split-primary path must repack legacy AoS for this draw.
            if(updatePosition || updateShade
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                || (primary && !useSplitStreams)
#endif
                )
#endif
            for (unsigned int i = 0; i < 9u; ++i) {
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                if(!primary) {
#endif
                auto& dst = g_vdp1SubdivVertices[baseVertex + i];
                if (updatePosition) {
                    dst.x = gridX[i];
                    dst.y = gridY[i];
                    dst.z = gridZ[i];
                }
                if (updateShade) {
                    dst.shadeR = gridR[i];
                    dst.shadeG = gridG[i];
                    dst.shadeB = gridB[i];
                }
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                }
#endif
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
                if(g_splitMirrorsReady) {
                    if(updatePosition) {
                        auto& geom=g_splitGeometry[baseVertex+i];
                        geom.x=gridX[i]; geom.y=gridY[i]; geom.z=gridZ[i];
                    }
                    if(updateShade) g_splitShade[baseVertex+i]={gridR[i],gridG[i],gridB[i]};
                }
#endif
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                // Only visible quads are submitted. Repack every visible quad
                // on the legacy route, not just those whose inputs changed.
                if(primary && !useSplitStreams)
                    g_vdp1SubdivVertices[baseVertex+i]=readPrimarySubdivisionVertex(baseVertex+i);
#endif
            }
#if NEPTUNE_RESIDENT_GEOMETRY_PROOFS
            if(g_splitMirrorsReady && updatePosition) g_modelGeometryRevisions.wrote(p);
#endif
#if LAGI_FIELD_SUBDIV_CACHE && LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
            // Publish a tag only after writing actual canonical XYZ.
            // Deferral, diagnostics and legacy paths never establish it.
            if(dynamicSlot && updatePosition) {
                dynamicSlot->remember(dynamicCorners);
                ++dynamicWrites;
            }
#endif
            if (updateShade) {
                shadeState.cornerBits=shadeBits;
                shadeState.valid=true;
                ++g_profileSubdivShadeWrittenQuads;
            } else {
                ++g_profileSubdivShadeReusedQuads;
            }
            if (sceneStaticPositions && p < g_sceneSubdivPositionValid.size()
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
                && (!tryResidentModels || !deferredXYZ[p])
#endif
            ) g_sceneSubdivPositionValid[p] = 1u;

            if (g_fieldProbeActive && model.vertices ==
                    g_sceneCpuMesh.vertices.data()) {
                for (const auto& probe : g_fieldPolygonProbes) {
                    if (probe.polygon != p) continue;
                    std::uint32_t hash = 2166136261u;
                    unsigned int mismatch = 0u;
                    for (unsigned int i = 0; i < 9u; ++i) {
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
                        const auto dst=primary?readPrimarySubdivisionVertex(baseVertex+i):g_vdp1SubdivVertices[baseVertex+i];
#else
                        const auto& dst = g_vdp1SubdivVertices[baseVertex + i];
#endif
                        const float actual[3] = {dst.shadeR, dst.shadeG, dst.shadeB};
                        const float expected[3] = {gridR[i], gridG[i], gridB[i]};
                        for (unsigned int a = 0; a < 3u; ++a) {
                            std::uint32_t bits;
                            std::memcpy(&bits, &actual[a], sizeof(bits));
                            hash = (hash ^ bits) * 16777619u;
                            if (actual[a] != expected[a]) ++mismatch;
                        }
                    }
                    logging::writef(
                        "[FieldPolygonPayload] frame=%u p=%u baseVertex=%u "
                        "texture=%u hash=%08X mismatch=%u\n",
                        g_fieldProbeFrames, p, baseVertex,
                        model.polygonTextureIndices[p], hash, mismatch);
                }
            }

            visibleQuads[p] = 1u;
        }
        g_profileGouraudPayloadUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - tPayload);

        const std::uint64_t tBucket = sceKernelGetProcessTimeWide();
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
        if (!nativeOrdered && g_vdp1TextureBatches.size() < bucketCount)
#else
        if (g_vdp1TextureBatches.size() < bucketCount)
#endif
            g_vdp1TextureBatches.resize(bucketCount);
        g_profileGouraudBucketUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - tBucket);

        // Native Saturn VDP1 draws are an ordered command stream. Batching
        // everything by texture permutes overlapping polygons from different
        // materials; preserve the published polygon sequence instead.
        // Coalesce only adjacent visible polygons with the same texture and
        // effective draw policy. Non-native diagnostics keep their old path.
        if(subdividedTexturedLit &&
            g_residentVdp1Model==ResidentVdp1Model::LiveTown) {
            // Distinguish run planning, residual setup and CPU draw time.
            // No sceGxmFinish or additional GPU dependency is introduced.
            const auto orderedPlanStart=sampleOrderedPerf?sceKernelGetProcessTimeWide():0u;
            struct NativeOrderedRun {
                unsigned texture,firstIndex,count;
                bool ordered,blended,groundBias;
            };
            static std::vector<NativeOrderedRun> orderedRuns;
            orderedRuns.clear();
            orderedRuns.reserve(model.polygonCount);
            const bool depthScene=lagi::native_scene_depth_mode(g_sceneGameMode);
            // Only recognized Camp circle materials qualify. Count once per
            // world submission (not per draw run), alternating A/B frames.
            unsigned circleDepthMatches=0u;
            if(g_viewMode==24 && depthScene && model.polygonCount>637u &&
               model.polygons) {
                for(unsigned p=626u;p<=637u;++p)
                    circleDepthMatches+=unsigned(visibleQuads[p] &&
                        model.polygons[p].cmdColr==0x2100u);
            }
            // Wait for the complete twelve-polygon effect, not an early
            // partial submission while the Camp scene is being populated.
            const bool circleDepthCompare=circleDepthMatches==12u;
            if(g_viewMode!=24) {
                g_circleDepthCompareActive=false;
                g_circleDepthCompareFrame=0;
            } else if(circleDepthCompare) {
                g_circleDepthCompareActive=true;
                g_circleDepthCompareScene=g_sceneGameMode;
                // Four A/B pairs, then hold production depth while the
                // user remains in this diagnostic view.
                g_circleDepthComparePhase=g_circleDepthCompareFrame<8u ?
                    (g_circleDepthCompareFrame&1u) : 0u;
                ++g_circleDepthCompareFrame;
                static unsigned traceBudget=16u;
                if(traceBudget) {
                    --traceBudget;
                    logging::writef("[CampCircleDepthAB] frame=%u phase=%c circlePolys=%u scene=%u policy=%s\n",
                        g_circleDepthCompareFrame,
                        g_circleDepthComparePhase?'B':'A',
                        circleDepthMatches,g_sceneGameMode,
                        g_circleDepthComparePhase?"ALWAYS_NO_WRITE":"LEQUAL_WRITE");
                }
            } else {
                g_circleDepthCompareActive=false;
            }
            const bool cliffDepthBypass = g_viewMode == 18;
            unsigned visibleCount=0u,orderedCount=0u;
            unsigned replayedSubmissions=0u,unrangedPolygons=0u;
            unsigned textureTransitions=0u,blendStateSplits=0u;
            unsigned materialPmodMismatches=0u;
            unsigned lastTexture=~0u;
            const std::size_t shadowStart=g_liveTownShadowFirstPolygon;
            const std::size_t shadowEnd=shadowStart+g_liveTownShadowPolygonCount;
#if LAGI_NATIVE_ORDERED_RANGE_INDEX
            // Physical slot membership, independent of Azel replay order.
            // Rebuild from the current ranges, never retain a stale prefix.
            static std::vector<std::uint8_t> orderedRangeIndex;
            lagi::buildNativeOrderedRangeIndex(orderedRangeIndex,
                model.polygonCount,g_liveTownMeshRanges);
#endif
            // Garil A5 cliff models are 20-quads each. Match the model table
            // across all four open-desert cells. Identify
            // their original Azel submission ranges, not material indices,
            // so other field geometry keeps its existing raster state.
            static std::vector<std::uint8_t> garilCliffPolygon;
            garilCliffPolygon.assign(model.polygonCount,0u);
            unsigned garilCliffObjects=0u;
            if(g_sceneGameMode==3u &&
               g_residentVdp1Model==ResidentVdp1Model::LiveTown) {
                const auto& sources=azel_bridge::published_submissions();
                for(const auto& range:g_sceneSubmissionRanges) {
                    if(range.azelOrder>=sources.size() ||
                       range.count!=20u || range.first>=model.polygonCount)
                        continue;
                    const auto& source=sources[range.azelOrder];
                    const unsigned obj=unsigned(source.objectIndex);
                    const unsigned table=unsigned(source.modelTableOffset);
                    if(obj<0x0608D7ECu || obj>=0x0608E23Cu ||
                       table<0x4A0u || table>0x4C0u || (table&3u)!=0u)
                        continue;
                    const std::size_t last=std::min(
                        range.first+range.count,model.polygonCount);
                    for(std::size_t p=range.first;p<last;++p)
                        garilCliffPolygon[p]=1u;
                    ++garilCliffObjects;
                }
            }
            // Static-prefix caching changes storage order, not Azel's
            // native VDP1 submission order. Preserve the latter here.
#if NEPTUNE_RESIDENT_SUBDIV_INDICES
            const bool useResidentIndices=g_residentTopology &&
                model.polygonCount<=neptune::kSubdivisionMaxQuads;
#else
            constexpr bool useResidentIndices=false;
#endif
            const auto appendPolygon=[&](std::size_t p)->bool {
                if(!visibleQuads[p])return true;
                const unsigned texture=model.polygonTextureIndices[p];
                if(texture>=bucketCount)return false;
                // Polygon IDs are not monotonic after the Azel-order replay.
#if LAGI_NATIVE_ORDERED_RANGE_INDEX
                const bool meshRange=orderedRangeIndex[p]!=0u;
#else
                bool meshRange=false;
                for(const auto& range:g_liveTownMeshRanges) {
                    if(p>=range.first && p-range.first<range.count) {
                        meshRange=true;break;
                    }
                }
#endif
                const bool shadowRange=g_liveTownShadowPolygonCount &&
                    p>=shadowStart && p<shadowEnd;
                const bool ordered=meshRange||shadowRange;
                bool groundBias=false;
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
                groundBias=depthScene && g_viewMode==7 &&
                    p<g_groundEffectBiasPolygons.size() &&
                    g_sceneSubmissionPolygonPrefix && p<*g_sceneSubmissionPolygonPrefix &&
                    g_groundEffectBiasPolygons[p]!=0;
#endif
                // The texture cache is not the authority for VDP1 color
                // calculation: the originating command's PMOD is. Two
                // consecutive polygons can reuse an uploaded texture while
                // requiring distinct blend programs and depth-write policy.
                const bool blended=lagi::vdp1_half_transparent(
                    g_sceneCpuMesh.polygonRecords[p].cmdPmod);
                if(blended!=lagi::vdp1_half_transparent(
                    g_vdp1GpuTextures[texture].cmdPmod))
                    ++materialPmodMismatches;
                const unsigned index=static_cast<unsigned>(p*24u);
                if(index+24u>g_vdp1SubdivIndexCapacity)return false;
                if(!useResidentIndices)
                    std::memcpy(g_vdp1SubdivIndices+index,
                        g_vdp1SubdivQuadIndices.data()+index,
                        24u*sizeof(std::uint16_t));
                if(texture!=lastTexture)++textureTransitions;
                lastTexture=texture;
                // In mode 24 the circle must have its own draw runs;
                // otherwise a coalesced run would change unrelated polygons.
                const bool circleRunBoundary=circleDepthCompare &&
                    ((p>=626u && p<=637u) ||
                     (!orderedRuns.empty() &&
                      (orderedRuns.back().firstIndex+
                       orderedRuns.back().count-24u)/24u>=626u &&
                      (orderedRuns.back().firstIndex+
                       orderedRuns.back().count-24u)/24u<=637u));
                // Do not coalesce a cliff quad with ordinary scene geometry:
                // their culling policies differ in this A/B experiment.
                const bool cliffRunBoundary=!orderedRuns.empty() &&
                    garilCliffPolygon[p]!=garilCliffPolygon[
                        (orderedRuns.back().firstIndex+
                         orderedRuns.back().count-24u)/24u];
#if LAGI_NATIVE_COARSE_AUDIT
                if(g_coarse.capture)g_coarse.commands.push_back({unsigned(p),texture,
                    unsigned(ordered)+2u*unsigned(blended)+4u*unsigned(groundBias)});
#endif
                if(!circleRunBoundary && !cliffRunBoundary &&
                   !orderedRuns.empty() &&
                    orderedRuns.back().texture==texture &&
                    orderedRuns.back().ordered==ordered &&
                    orderedRuns.back().blended==blended &&
                    orderedRuns.back().groundBias==groundBias &&
                    orderedRuns.back().firstIndex+orderedRuns.back().count==index)
                    orderedRuns.back().count+=24u;
                else {
                    if(!orderedRuns.empty() &&
                        orderedRuns.back().texture==texture &&
                        orderedRuns.back().ordered==ordered &&
                        orderedRuns.back().blended!=blended)
                        ++blendStateSplits;
                    orderedRuns.push_back({texture,index,24u,ordered,blended,groundBias});
                }
                ++visibleCount;
                if(ordered)++orderedCount;
                return true;
            };
            // The static/dynamic cache is intentionally flattened by
            // lifetime. Replay its original Azel submission descriptors.
            // Index writes still address the original per-polygon slots.
            const bool exactRangeReplay = g_sceneSubmissionPolygonPrefix &&
                model.polygons == g_sceneCpuMesh.polygonRecords.data() &&
                model.polygonCount == g_sceneCpuMesh.polygonRecords.size() &&
                *g_sceneSubmissionPolygonPrefix <= model.polygonCount;
            if (exactRangeReplay) {
                for (const auto& range : g_sceneSubmissionRanges) {
                    ++replayedSubmissions;
                    const auto end = range.first + range.count;
                    for (std::size_t p = range.first; p < end; ++p)
                        if (!appendPolygon(p)) return false;
                }
                // Edge and shadow polygons synthesized after assembly.
                for (std::size_t p = *g_sceneSubmissionPolygonPrefix; p < model.polygonCount; ++p) {
                    ++unrangedPolygons;
                    if (!appendPolygon(p)) return false;
                }
            } else {
                static std::vector<std::uint8_t> replayed;
                replayed.assign(model.polygonCount,0u);
                for(const auto& range:g_sceneSubmissionRanges) {
                    if(range.first>=model.polygonCount)continue;
                    const std::size_t end=range.first+
                        std::min(range.count,model.polygonCount-range.first);
                    ++replayedSubmissions;
                    for(std::size_t p=range.first;p<end;++p) {
                        if(replayed[p])continue;
                        replayed[p]=1u;
                        if(!appendPolygon(p))return false;
                    }
                }
                for(std::size_t p=0;p<model.polygonCount;++p) {
                    if(replayed[p])continue;
                    ++unrangedPolygons;
                    if(!appendPolygon(p))return false;
                }
            }
            // Controlled order experiment only (view 20). Reuse the exact
            // visible quads, index slots, textures, shading, and draw policy.
            // Split native runs into individual quads so no unrelated polygon
            // moves with a coalesced texture/material run. Move the identified
            // capture group to the front, then replay all other polygons in
            // their original relative Azel order. FULL is untouched.
            if(g_viewMode==20 && model.polygonCount>637u && model.polygons) {
                unsigned matching=0u;
                for(std::size_t p=626u;p<=637u;++p)
                    matching+=unsigned(visibleQuads[p] &&
                        model.polygons[p].cmdColr==0x2100u);
                if(matching>=2u) {
                    static std::vector<NativeOrderedRun> reordered;
                    reordered.clear();
                    reordered.reserve(model.polygonCount);
                    const auto append=[&](const NativeOrderedRun& parent,
                        unsigned index) {
                        if(!reordered.empty() &&
                           reordered.back().texture==parent.texture &&
                           reordered.back().ordered==parent.ordered &&
                           reordered.back().blended==parent.blended &&
                           reordered.back().groundBias==parent.groundBias &&
                           reordered.back().firstIndex+reordered.back().count==index)
                            reordered.back().count+=24u;
                        else
                            reordered.push_back({parent.texture,index,24u,
                                parent.ordered,parent.blended,parent.groundBias});
                    };
                    unsigned moved=0u;
                    for(unsigned phase=0u;phase<2u;++phase) {
                        for(const auto& run:orderedRuns) {
                            for(unsigned offset=0u;offset<run.count;offset+=24u) {
                                const unsigned index=run.firstIndex+offset;
                                const std::size_t p=index/24u;
                                const bool circle=p>=626u&&p<=637u &&
                                    model.polygons[p].cmdColr==0x2100u;
                                if(circle==(phase==0u)) {
                                    append(run,index);
                                    if(circle)++moved;
                                }
                            }
                        }
                    }
                    orderedRuns.swap(reordered);
                    static int lastMove=-1;
                    if(lastMove!=int(moved)) {
                        lastMove=int(moved);
                        logging::writef("[VDP1OrderExperiment] view=20 mode=CIRCLE_FIRST moved=%u total=%u firstOrdinal=0 productionOrderUnchanged=1\n",
                            moved,visibleCount);
                    }
                } else {
                    static bool warned=false;
                    if(!warned) {
                        warned=true;
                        logging::writef("[VDP1OrderExperiment] view=20 inactive: expected material group absent\n");
                    }
                }
            }
            const auto orderedPlanEnd=sampleOrderedPerf?sceKernelGetProcessTimeWide():0u;
            // Diagnostic only: replay-order / vertical-position audit of the
            // previously identified large floor-effect polygon group. These
            // indices select log subjects, never change their draw behavior.
            // Do not confuse flattened storage order with actual draw order.
            static unsigned overlapTraceBudget=2u;
            // The polygon IDs are frame-local. Avoid exhausting the
            // finite capture on a different room with >=638 polygons.
            unsigned recognizedCircle=0u;
            if(model.polygonCount>637u && model.polygons) {
                for(std::size_t p=626u;p<=637u;++p)
                    recognizedCircle+=unsigned(model.polygons[p].cmdColr==0x2100u);
            }
            // The overlap logger has a tiny lifetime budget. Mode 24 must
            // still refresh its projected circle rectangle every A/B frame,
            // even if that earlier log-only budget was already exhausted.
            const bool depthCoverageBounds=g_circleDepthCompareActive &&
                g_viewMode==24 && g_circleDepthCompareFrame<=8u;
            if((overlapTraceBudget || depthCoverageBounds) &&
                recognizedCircle>=2u &&
                model.vertices && model.polygons &&
                model.vertexCount>=model.polygonCount*6u &&
                g_sceneGameMode>=1u && g_sceneGameMode<=2u) {
                if(overlapTraceBudget)--overlapTraceBudget;
                struct TraceBounds {
                    float minX=1e9f,minY=1e9f,maxX=-1e9f,maxY=-1e9f;
                    float minWorldY=1e9f,maxWorldY=-1e9f;
                    float centerWorldX=0.f,centerWorldY=0.f,centerWorldZ=0.f;
                    float meanDepth=0.f;
                    bool valid=false;
                };
                const auto projection=[&](std::size_t p) {
                    TraceBounds b{};
                    constexpr unsigned corners[4]={0u,1u,2u,5u};
                    if(p>=model.polygonCount)return b;
                    for(unsigned k:corners) {
                        const auto& v=model.vertices[p*6u+k];
                        b.minWorldY=std::min(b.minWorldY,v.y);
                        b.maxWorldY=std::max(b.maxWorldY,v.y);
                        b.centerWorldX+=v.x*0.25f;
                        b.centerWorldY+=v.y*0.25f;
                        b.centerWorldZ+=v.z*0.25f;
                        const float x=v.x*drawState.wvp[0]+v.y*drawState.wvp[4]+
                            v.z*drawState.wvp[8]+drawState.wvp[12];
                        const float y=v.x*drawState.wvp[1]+v.y*drawState.wvp[5]+
                            v.z*drawState.wvp[9]+drawState.wvp[13];
                        const float z=v.x*drawState.wvp[2]+v.y*drawState.wvp[6]+
                            v.z*drawState.wvp[10]+drawState.wvp[14];
                        const float w=v.x*drawState.wvp[3]+v.y*drawState.wvp[7]+
                            v.z*drawState.wvp[11]+drawState.wvp[15];
                        if(w<=0.00001f)return TraceBounds{};
                        const float sx=(x/w*0.5f+0.5f)*viewerRenderWidth();
                        const float sy=(0.5f-y/w*0.5f)*viewerRenderHeight();
                        b.minX=std::min(b.minX,sx);b.maxX=std::max(b.maxX,sx);
                        b.minY=std::min(b.minY,sy);b.maxY=std::max(b.maxY,sy);
                        b.meanDepth+=(z/w)*0.25f;
                    }
                    b.valid=true;
                    return b;
                };
                std::vector<int> drawOrdinal(model.polygonCount,-1);
                unsigned ordinal=0u;
                for(const auto& run:orderedRuns) {
                    for(unsigned at=0;at<run.count;at+=24u) {
                        const std::size_t p=(run.firstIndex+at)/24u;
                        if(p<drawOrdinal.size())drawOrdinal[p]=int(ordinal++);
                    }
                }
                float effectLeft=1e9f,effectTop=1e9f,effectRight=-1e9f,
                    effectBottom=-1e9f,effectY=0.f;
                unsigned effectCount=0u;
                for(std::size_t p=626u;p<=637u;++p) {
                    const auto b=projection(p);
                    const auto& rec=model.polygons[p];
                    if(!b.valid || drawOrdinal[p]<0)continue;
                    effectLeft=std::min(effectLeft,b.minX);
                    effectTop=std::min(effectTop,b.minY);
                    effectRight=std::max(effectRight,b.maxX);
                    effectBottom=std::max(effectBottom,b.maxY);
                    effectY+=b.centerWorldY;
                    ++effectCount;
                    logging::writef("[VDP1CircleOrder] p=%u drawOrdinal=%d visible=%u sourceModel=%u local=%u PMOD=%04X COLR=%04X xyz=(%.5f,%.5f,%.5f) worldY=%.5f..%.5f screen=(%.1f,%.1f)-(%.1f,%.1f) depth=%.5f\n",
                        unsigned(p),drawOrdinal[p],unsigned(visibleQuads[p]),
                        unsigned(rec.model),unsigned(rec.polygonInModel),
                        rec.cmdPmod,rec.cmdColr,
                        b.centerWorldX,b.centerWorldY,b.centerWorldZ,
                        b.minWorldY,b.maxWorldY,b.minX,b.minY,b.maxX,b.maxY,b.meanDepth);
                }
                if(effectCount) {
                    effectY/=effectCount;
                    if(g_circleDepthCompareActive) {
                        g_circleDepthCompareRect[0]=effectLeft;
                        g_circleDepthCompareRect[1]=effectTop;
                        g_circleDepthCompareRect[2]=effectRight;
                        g_circleDepthCompareRect[3]=effectBottom;
                    }
                    g_vdp1CircleAuditCount=0;
                    g_vdp1CircleAuditScene=g_sceneGameMode;
                    const auto addProbe=[&](float x,float y,unsigned other) {
                        if(g_vdp1CircleAuditCount>=12u)return;
                        const int ix=int(std::floor(x)),iy=int(std::floor(y));
                        if(ix<0||iy<0||ix>=kWidth||iy>=kHeight)return;
                        g_vdp1CircleAuditPoints[g_vdp1CircleAuditCount++] =
                            {ix,iy,626u,other};
                    };
                    addProbe((effectLeft+effectRight)*0.5f,
                        (effectTop+effectBottom)*0.5f,~0u);
                    struct Overlap {std::size_t p;float area;TraceBounds b;};
                    std::vector<Overlap> overlaps;
                    overlaps.reserve(model.polygonCount);
                    for(std::size_t p=0;p<model.polygonCount;++p) {
                        if((p>=626u&&p<=637u)||drawOrdinal[p]<0)continue;
                        const auto b=projection(p);
                        if(!b.valid)continue;
                        const float w=std::min(effectRight,b.maxX)-
                            std::max(effectLeft,b.minX);
                        const float h=std::min(effectBottom,b.maxY)-
                            std::max(effectTop,b.minY);
                        if(w>0.f&&h>0.f)overlaps.push_back({p,w*h,b});
                    }
                    std::sort(overlaps.begin(),overlaps.end(),
                        [](const Overlap&a,const Overlap&b) {
                            return a.area==b.area?a.p<b.p:a.area>b.area;
                        });
                    logging::writef("[VDP1CircleOverlap] effectPolys=%u effectCenterY=%.5f bbox=(%.1f,%.1f)-(%.1f,%.1f) overlapping=%u shadowRange=%u/%u edgeRange=%u/%u drawCount=%u\n",
                        effectCount,effectY,effectLeft,effectTop,
                        effectRight,effectBottom,unsigned(overlaps.size()),
                        unsigned(g_liveTownShadowFirstPolygon),
                        unsigned(g_liveTownShadowPolygonCount),
                        unsigned(g_liveTownEdgeFirstPolygon),
                        unsigned(g_liveTownEdgePolygonCount),ordinal);
                    const auto reportOverlap=[&](std::size_t p,float area,
                        const TraceBounds& b,const char* label) {
                        const auto& rec=model.polygons[p];
                        logging::writef("[VDP1CircleOther] type=%s p=%u drawOrdinal=%d PMOD=%04X COLR=%04X model=%u local=%u area=%.1f xyz=(%.5f,%.5f,%.5f) worldY=%.5f..%.5f deltaY=%.5f screen=(%.1f,%.1f)-(%.1f,%.1f) depth=%.5f\n",
                            label,unsigned(p),drawOrdinal[p],rec.cmdPmod,
                            rec.cmdColr,unsigned(rec.model),
                            unsigned(rec.polygonInModel),area,
                            b.centerWorldX,b.centerWorldY,b.centerWorldZ,
                            b.minWorldY,b.maxWorldY,
                            effectY-b.centerWorldY,
                            b.minX,b.minY,b.maxX,b.maxY,b.meanDepth);
                    };
                    for(std::size_t i=0;i<std::min(std::size_t(16),overlaps.size());++i) {
                        reportOverlap(overlaps[i].p,overlaps[i].area,
                            overlaps[i].b,"largest-overlap");
                        if(i<10u) {
                            const auto& b=overlaps[i].b;
                            addProbe((std::max(effectLeft,b.minX)+
                                std::min(effectRight,b.maxX))*0.5f,
                                (std::max(effectTop,b.minY)+
                                std::min(effectBottom,b.maxY))*0.5f,
                                unsigned(overlaps[i].p));
                        }
                    }
                    const auto shadowEnd=std::min(model.polygonCount,
                        g_liveTownShadowFirstPolygon+g_liveTownShadowPolygonCount);
                    for(std::size_t p=g_liveTownShadowFirstPolygon,
                        n=0;p<shadowEnd&&n<8;++p) {
                        if(drawOrdinal[p]<0)continue;
                        const auto b=projection(p);
                        if(!b.valid)continue;
                        reportOverlap(p,0.f,b,"edge-shadow");
                        ++n;
                    }
                }
            }
            static unsigned garilCliffCullTraceBudget=2u;
            if(garilCliffObjects && garilCliffCullTraceBudget) {
                --garilCliffCullTraceBudget;
                logging::writef(
                    "[GarilCliffCullAB] view=%d scene=%u objects=%u "
                    "policy=UNCULL_KNOWN_CLIFFS_ONLY otherPolys=UNCHANGED\n",
                    g_viewMode,unsigned(g_sceneGameMode),garilCliffObjects);
            }
            unsigned cliffRuns=0u, cliffQuads=0u;
#if NEPTUNE_SPLIT_SUBDIV_STREAMS
            if(useSplitStreams) ++g_splitDrawFrames;
            else ++g_splitFallbackFrames;
#endif
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
            // The same transaction-local bindings were selected before
            // subdivision. Complete any canonical misses after payload prep.
            if(tryResidentModels) {
                const auto start=sceKernelGetProcessTimeWide();
                auto& arena=*g_geometryPhysicalRanges;
                auto* base=static_cast<unsigned char*>(g_geometryArenaMemory);
                for(auto& binding:residentBindings) {
                    if(binding.geometry) continue;
                    const auto* canonical=g_splitGeometry+
                        binding.first*neptune::kSubdivisionVerticesPerQuad;
                    const auto bytes=binding.count*neptune::kSubdivisionVerticesPerQuad*
                        sizeof(neptune::SubdivisionGeometryVertex);
                    if(binding.auditGeometry) {
                        ++g_modelPreflightAudits;
                        if(std::memcmp(binding.auditGeometry,canonical,bytes)) {
                            ++g_modelPreflightFaults;
                            g_residentModelGeometry.disableCertificates();
                        }
                    }
                    const auto allocation=g_residentModelGeometry.acquire(arena,base,
                        binding.key,binding.owner,canonical,bytes,residentSerial,
                        g_modelGeometryRevisions.proof(binding.first,binding.count),auditResident);
                    if(!allocation) {
                        if(sampleOrderedPerf) ++residencySample.acquireMiss;
                        continue;
                    }
                    binding.geometry=reinterpret_cast<const neptune::SubdivisionGeometryVertex*>(
                        base+allocation.offset);
                    if(!binding.dependencies.empty())
                        g_residentModelGeometry.certify(binding.key,allocation,base,
                            binding.dependencies,fillMidpointGrid3x3);
                }
                g_modelResidentPrepareUs+=sceKernelGetProcessTimeWide()-start;
            }
#elif NEPTUNE_RESIDENT_MODEL_GEOMETRY
            // Validation checkpoint: retain the canonical *fully visible*
            // static model XYZ/UV bytes. Do not change the existing preparation,
            // visibility, order, shade evaluation, or run coalescing.
            struct ResidentModelBinding {
                std::size_t first,count;
                const neptune::SubdivisionGeometryVertex* geometry;
            };
            static std::vector<ResidentModelBinding> residentBindings;
            static std::vector<int> residentPolygonBinding;
            residentBindings.clear();
            residentPolygonBinding.clear();
            const auto residentSerial=g_geometrySubmissionEpoch.active();
            const bool tryResidentModels=primary && useSplitStreams &&
                useResidentIndices && sceneStaticPositions && g_viewMode==7 &&
                !g_fieldProbeActive && residentSerial && g_geometryPhysicalRanges;
            if(tryResidentModels) {
                const auto start=sceKernelGetProcessTimeWide();
                auto& arena=*g_geometryPhysicalRanges;
                auto* base=static_cast<unsigned char*>(g_geometryArenaMemory);
                if(residentSerial%120u==1u)
                    g_residentModelGeometry.sweep(arena,residentSerial);
                residentPolygonBinding.assign(model.polygonCount,-1);
                const auto& sources=azel_bridge::published_submissions();
                for(const auto& range:g_sceneSubmissionRanges) {
                    ++g_modelResidentCandidates;
                    if(!range.count || range.first>=model.polygonCount ||
                        range.count>model.polygonCount-range.first ||
                        range.azelOrder>=sources.size()) continue;
                    const auto& source=sources[range.azelOrder];
                    const auto& state=source.state;
                    if(source.adaptedModelIndex<0 || !state.hasModelMatrix ||
                        state.billboard || liveTownSubmissionIsDynamic(source) ||
                        state.animatedColorCount || state.localCoordinatesX!=176 ||
                        state.localCoordinatesY!=112) continue;
                    // Visibility is a cheap rejection gate. Do not acquire
                    // snapshot ownership for a model we cannot draw resident.
                    bool full=true;
#if NEPTUNE_RESIDENT_GEOMETRY_PROOFS
                    std::uint64_t newest=0;
                    bool stamped=true;
#endif
                    for(std::size_t p=range.first;p<range.first+range.count;++p) {
                        if(!visibleQuads[p] || residentPolygonBinding[p]>=0) {
                            full=false; break;
                        }
#if NEPTUNE_RESIDENT_GEOMETRY_PROOFS
                        const auto stamp=g_modelGeometryRevisions.stamp(p);
                        stamped=stamped && stamp!=0;
                        newest=std::max(newest,stamp);
#endif
                    }
                    if(!full) { ++g_modelResidentVisibilityRejected; continue; }
                    const auto index=static_cast<std::uint32_t>(source.adaptedModelIndex);
                    ++g_modelResidentOwnerLookups;
                    const auto resource=azel_bridge::published_geometry_resource(index,
                        source.modelGeneration);
                    const auto* snapshot=resource.model;
                    if(!resource.key.valid() || !snapshot || snapshot->polygons.size()!=range.count ||
                        (snapshot->polygons.size()==6u && snapshot->vertices.size()==36u))
                        continue;
                    ++g_modelResidentEligible;
                    neptune::GeometryRepresentationKey key{};
                    key.source=resource.key;
                    key.layout=2u; // canonical subdivided XYZ/UV, exact compare
                    key.coordinateConvention=1u;
                    key.space=neptune::GeometrySpace::Transformed;
                    std::copy_n(state.modelMatrix,12,key.transform.begin());
                    const auto bytes=range.count*neptune::kSubdivisionVerticesPerQuad*
                        sizeof(neptune::SubdivisionGeometryVertex);
                    const auto allocation=g_residentModelGeometry.acquire(arena,base,key,
                        resource.owner,g_splitGeometry+range.first*neptune::kSubdivisionVerticesPerQuad,
                        bytes,residentSerial
#if NEPTUNE_RESIDENT_GEOMETRY_PROOFS
                        ,neptune::GeometryPayloadProof{range.first,range.count,stamped?newest:0u},
                        residentSerial%120u==1u
#endif
                    );
                    if(!allocation) continue;
                    const auto bindingIndex=static_cast<int>(residentBindings.size());
                    residentBindings.push_back({range.first,range.count,
                        reinterpret_cast<const neptune::SubdivisionGeometryVertex*>(base+allocation.offset)});
                    for(std::size_t p=range.first;p<range.first+range.count;++p)
                        residentPolygonBinding[p]=bindingIndex;
                }
                g_modelResidentPrepareUs+=sceKernelGetProcessTimeWide()-start;
            }
#endif
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
            // Both streams must use the same local index domain. On any
            // resident binding failure, restore BOTH original streams before
            // issuing the unchanged absolute-index fallback draw.
            const void* boundGeometry=g_splitGeometry;
            const void* boundShade=g_splitShade;
            const auto bindModelStreams=[&](const void* geom,const void* shade)->bool {
                if(boundGeometry==geom && boundShade==shade) return true;
                // Do not add two process-clock calls to every ordered run.
                // Sample a different phase from the periodic byte audit.
                const bool sampleBind=residentSerial%120u==61u;
                const auto start=sampleBind?sceKernelGetProcessTimeWide():0u;
                ++g_modelResidentStreamChanges;
                const bool ok=sceGxmSetVertexStream(g_probeContext,0,geom)>=0 &&
                    sceGxmSetVertexStream(g_probeContext,1,shade)>=0;
                if(sampleBind) {
                    ++g_modelResidentBindSamples;
                    g_modelResidentBindUs+=sceKernelGetProcessTimeWide()-start;
                }
                if(!ok) {
                    boundGeometry=boundShade=nullptr;
                    return false;
                }
                boundGeometry=geom; boundShade=shade;
                return true;
            };
#endif
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
            // Ordered runs may cross a model boundary or fail a stream bind.
            // Regenerate only the omitted canonical slots of that fallback
            // run, from authoritative CPU corners, before its absolute draw.
            // Each replayed polygon appears once; previously queued draws
            // never reference these omitted flattened slots.
            const auto restoreDeferredRun=[&](unsigned firstIndex,unsigned count) {
                if(!tryResidentModels)return;
#if LAGI_NATIVE_SUBDIV_PREP_OPTIMIZE
                if(!canonicalRestorePending)return;
#endif
                const auto first=firstIndex/neptune::kSubdivisionIndicesPerQuad;
                const auto end=first+count/neptune::kSubdivisionIndicesPerQuad;
                bool restored=false;
                std::uint64_t started=0;
                for(std::size_t p=first;p<end;++p) {
#if LAGI_FIELD_SUBDIV_CACHE
                    restoreUv(p);
#endif
                    if(!deferredXYZ[p])continue;
                    if(!restored) {
                        started=sceKernelGetProcessTimeWide();
                        restored=true;
                    }
                    std::array<float,12> corners{};
                    for(unsigned c=0;c<4;++c) {
                        const auto& v=model.vertices[p*6u+cornerVertex[c]];
                        corners[c*3u]=v.x;corners[c*3u+1u]=v.y;corners[c*3u+2u]=v.z;
                    }
                    neptune::restoreSubdivisionXYZ(
                        g_splitGeometry+p*neptune::kSubdivisionVerticesPerQuad,
                        corners,fillMidpointGrid3x3);
                    g_modelGeometryRevisions.wrote(p);
                    g_sceneSubdivPositionValid[p]=1u;
                    deferredXYZ[p]=0u;
                    ++g_modelRestoredXYZQuads;
                }
                if(restored)g_modelRestoreXYZUs+=sceKernelGetProcessTimeWide()-started;
            };
#endif
            const std::uint64_t drawStart=sceKernelGetProcessTimeWide();
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
            const auto residentDrawsBefore=g_modelResidentDraws;
            const auto residentFallbackBefore=g_modelResidentFallbackRuns;
            const auto streamChangesBefore=g_modelResidentStreamChanges;
#endif
            // Track only state written by this ordered loop. Its first run
            // establishes state independently of the preceding draw path.
            bool firstRun=true;
            bool orderedPolygonModeSet=false;
            auto lastCull=cullMode;
            auto lastDepth=depthFunc;
            auto lastWrites=SCE_GXM_DEPTH_WRITE_ENABLED;
            const SceGxmFragmentProgram* lastProgram=nullptr;
            unsigned boundRunTexture=~0u;
#if LAGI_NATIVE_SHADOW_TRACE
            // Inspect actual replay runs, not the legacy Edge/shadow append
            // counters. Build physical slot attribution only when sampling.
            const bool auditShadow=g_gpuPassSample && g_viewMode==7 &&
                (g_sceneGameMode==1u || g_sceneGameMode==2u) &&
                g_sceneSubmissionPolygonPrefix && model.vertices && model.polygons &&
                model.vertexCount/6u>=model.polygonCount &&
                model.polygons==g_sceneCpuMesh.polygonRecords.data();
            static std::vector<unsigned> shadowOffsets;
            struct AuditQuad {unsigned polygon; lagi::NativeAuditBounds bounds;};
            std::array<AuditQuad,48> shadowBounds{},groundBounds{};
            unsigned shadowCount=0,groundCount=0,shadowDrawn=0,groundDrawn=0,shadowSources=0,drawOrdinal=0;
            if(auditShadow) {
                g_nativeShadowPublication=azel_bridge::published_frame_number();
                shadowOffsets.assign(model.polygonCount,0);
                const auto& sources=azel_bridge::published_submissions();
                for(const auto& range:g_sceneSubmissionRanges) {
                    if(range.azelOrder>=sources.size() || range.first>=shadowOffsets.size() ||
                        range.count>shadowOffsets.size()-range.first)continue;
                    const auto& sub=sources[range.azelOrder];
                    if(!sub.nativeTownShadow)continue;
                    ++shadowSources;
                    std::fill_n(shadowOffsets.begin()+range.first,range.count,
                        unsigned(sub.nativeTownShadowOffset)+1u);
                    logging::writef("[NativeShadowSource] publication=%llu azelOrder=%u offset=%04X first=%u count=%u worldY=%d\n",
                        static_cast<unsigned long long>(g_nativeShadowPublication),
                        unsigned(range.azelOrder),unsigned(sub.nativeTownShadowOffset),
                        unsigned(range.first),unsigned(range.count),int(sub.state.modelMatrix[7]));
                }
            }
#endif
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
            // Restore both faces even if a stream bind or draw returns early.
            struct ScopedGroundBias {
                bool active=false;
                void set(bool enable) {
                    if(active==enable)return;
                    const int units=enable?lagi::nativeGroundEffectBiasUnits:0;
                    sceGxmSetFrontDepthBias(g_probeContext,0,units);
                    sceGxmSetBackDepthBias(g_probeContext,0,units);
                    active=enable;
                }
                ~ScopedGroundBias(){set(false);}
            } groundBiasState;
            unsigned groundBiasQuads=0;
#endif
            for(const auto& run:orderedRuns) {
                const unsigned texture=run.texture;
                const bool mesh=g_vdp1GpuTextures[texture].mesh;
                const bool blended=run.blended;
                // Ordered mesh commands previously used unculled two-sided
                // polygons. Preserve that state, as well as normal scene
                // depth comparison for genuine 3D world intersections.
                const unsigned runPolygon=run.firstIndex/24u;
                const bool garilCliff=runPolygon<garilCliffPolygon.size() &&
                    garilCliffPolygon[runPolygon]!=0u;
                const bool bypassDepth=cliffDepthBypass && garilCliff;
                if(run.ordered && !orderedPolygonModeSet) {
                    sceGxmSetFrontPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
                    sceGxmSetBackPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
                    orderedPolygonModeSet=true;
                }
                const bool circleOverride=circleDepthCompare &&
                    g_circleDepthComparePhase==1u && run.count==24u &&
                    runPolygon>=626u && runPolygon<=637u;
                const auto cull=(run.ordered || garilCliff)?SCE_GXM_CULL_NONE:cullMode;
                if(firstRun || cull!=lastCull) {
                    sceGxmSetCullMode(g_probeContext,cull);
                    lastCull=cull;
                }
                const auto depth=(bypassDepth || circleOverride || (run.ordered && !depthScene))
                    ?SCE_GXM_DEPTH_FUNC_ALWAYS:depthFunc;
                if(firstRun || depth!=lastDepth) {
                    sceGxmSetFrontDepthFunc(g_probeContext,depth);
                    sceGxmSetBackDepthFunc(g_probeContext,depth);
                    lastDepth=depth;
                }
                const auto writes=!bypassDepth && !circleOverride && !blended &&
                    (!run.ordered||depthScene) ?
                    SCE_GXM_DEPTH_WRITE_ENABLED:SCE_GXM_DEPTH_WRITE_DISABLED;
                if(firstRun || writes!=lastWrites) {
                    sceGxmSetFrontDepthWriteEnable(g_probeContext,writes);
                    sceGxmSetBackDepthWriteEnable(g_probeContext,writes);
                    lastWrites=writes;
                }
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
                groundBiasState.set(run.groundBias && !bypassDepth && !circleOverride);
                if(groundBiasState.active)groundBiasQuads+=run.count/24u;
#endif
#if LAGI_NATIVE_SHADOW_TRACE
                if(auditShadow) {
                    for(unsigned j=0;j<run.count/24u;++j) {
                        const unsigned p=runPolygon+j;
                        if(p>=shadowOffsets.size())continue;
                        const bool shadow=shadowOffsets[p]!=0;
                        if(!shadow&&!run.groundBias)continue;
                        auto& drawn=shadow?shadowDrawn:groundDrawn;
                        ++drawn;
                        auto& count=shadow?shadowCount:groundCount;
                        auto& bounds=shadow?shadowBounds:groundBounds;
                        float xyz[4][3]{};
                        constexpr unsigned corners[]={0,1,2,5};
                        for(unsigned k=0;k<4;++k){
                            const auto& v=model.vertices[p*6u+corners[k]];
                            xyz[k][0]=v.x;xyz[k][1]=v.y;xyz[k][2]=v.z;
                        }
                        const auto box=lagi::nativeAuditProject(xyz,drawState.wvp,viewerRenderWidth(),viewerRenderHeight());
                        if(box.valid&&count<bounds.size())bounds[count++]={p,box};
                        if(drawn<=48) {
                            const auto& rec=model.polygons[p];
                            logging::writef("[NativeShadowDraw] publication=%llu role=%s p=%u ordinal=%u offset=%04X PMOD=%04X COLR=%04X SRCA=%04X depthFunc=%u write=%u mesh=%u blend=%u bias=%u valid=%u y=%.7f..%.7f z=%.7f..%.7f bbox=%.1f,%.1f,%.1f,%.1f\n",
                                static_cast<unsigned long long>(g_nativeShadowPublication),
                                shadow?"shadow":"ground",p,drawOrdinal+j,shadow?shadowOffsets[p]-1u:0u,
                                unsigned(rec.cmdPmod),unsigned(rec.cmdColr),unsigned(rec.cmdSrca),
                                unsigned(depth),unsigned(writes==SCE_GXM_DEPTH_WRITE_ENABLED),
                                unsigned(mesh),unsigned(blended),
                                unsigned(run.groundBias&&!bypassDepth&&!circleOverride),unsigned(box.valid),
                                double(box.minY),double(box.maxY),double(box.minDepth),double(box.maxDepth),
                                double(box.left),double(box.top),double(box.right),double(box.bottom));
                        }
                    }
                    drawOrdinal+=run.count/24u;
                }
#endif
                const auto* program=blended?g_nativeBlendPrograms[mesh?BlendMeshSubdiv:BlendSubdiv]:
                    (mesh?g_meshSubdivFragmentProgram:g_texturedGouraudSubdivFragmentProgram);
                const bool programChanged=firstRun || program!=lastProgram;
                if(programChanged) {
                    sceGxmSetFragmentProgram(g_probeContext,program);
                    lastProgram=program;
                }
                // Rebind after a program change as well as a texture change.
                if(programChanged || texture!=boundRunTexture) {
                    boundRunTexture=sceGxmSetFragmentTexture(g_probeContext,0,
                        &g_vdp1GpuTextures[texture].texture)>=0 ? texture : ~0u;
                }
                firstRun=false;
                const std::uint16_t* indices=g_vdp1SubdivIndices+run.firstIndex;
#if NEPTUNE_RESIDENT_SUBDIV_INDICES
                if(useResidentIndices) {
                    indices=g_residentTopology+run.firstIndex;
                }
#endif
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
                bool residentDraw=false;
                if(tryResidentModels) {
                    const auto bindingIndex=residentPolygonBinding[runPolygon];
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
                    // Attribute each fallback to its first failed draw gate.
                    // Do not re-run the certificate or local-offset proof.
                    unsigned* fallbackReason=&residencySample.noBinding;
#endif
                    if(bindingIndex>=0) {
                        const auto& binding=residentBindings[static_cast<std::size_t>(bindingIndex)];
                        std::size_t localIndex=0;
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
                        if(sampleOrderedPerf) {
                            fallbackReason=&residencySample.noGeometry;
                            if(binding.geometry) {
                                fallbackReason=&residencySample.crossRange;
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
                                if(g_residentModelGeometry.certificateFailed() ||
                                    g_residentModelGeometry.proofFailed())
                                    fallbackReason=&residencySample.proofBlocked;
#endif
                            }
                        }
#endif
                        if(binding.geometry
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
                            && !g_residentModelGeometry.certificateFailed()
                            && !g_residentModelGeometry.proofFailed()
#endif
                            && neptune::localSubdivisionIndexOffset(binding.first,binding.count,
                            run.firstIndex,run.count,localIndex)) {
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
                            // Exercise reconstruction on real hardware without
                            // requiring a GXM failure. A separate low-frequency
                            // sample from proof audit and binding timing.
                            const auto runEnd=runPolygon+run.count/neptune::kSubdivisionIndicesPerQuad;
                            bool forceFallback=residentSerial%120u==91u &&
                                std::any_of(deferredXYZ.begin()+runPolygon,
                                    deferredXYZ.begin()+runEnd,
                                    [](std::uint8_t v){return v!=0;});
#if LAGI_FIELD_SUBDIV_CACHE
                            if(residentSerial%120u==91u && !forceFallback)
                                for(auto p=runPolygon;p<runEnd;++p)
                                    if(pendingUv(p)) {forceFallback=true;break;}
#endif
                            if(forceFallback) {
                                ++g_modelForcedFallbackRuns;
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
                                if(sampleOrderedPerf) fallbackReason=&residencySample.forced;
#endif
                            } else
#endif
                            if(bindModelStreams(binding.geometry,
                                g_splitShade+binding.first*neptune::kSubdivisionVerticesPerQuad)) {
                                indices=g_residentTopology+localIndex;
                                residentDraw=true;
                            } else {
                                ++g_modelResidentBindFailures;
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
                                if(sampleOrderedPerf) fallbackReason=&residencySample.bindFailed;
#endif
                            }
                        }
                    }
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
                    if(sampleOrderedPerf) {
                        const auto quads=run.count/neptune::kSubdivisionIndicesPerQuad;
                        if(residentDraw) {
                            residencySample.residentQuads+=quads;
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                            if(residentBindings[static_cast<std::size_t>(bindingIndex)].partialCertified) {
                                ++residencySample.partialDraws;
                                residencySample.partialQuads+=quads;
                            }
#endif
                        } else {
                            ++*fallbackReason;
                            residencySample.fallbackQuads+=quads;
                        }
                    }
#endif
                    if(!residentDraw) {
                        ++g_modelResidentFallbackRuns;
#if NEPTUNE_RESIDENT_GEOMETRY_DEFER_XYZ
                        restoreDeferredRun(run.firstIndex,run.count);
#endif
                        if(!bindModelStreams(g_splitGeometry,g_splitShade)) {
                            ++g_modelResidentBindFailures;
                            faultGeometryEpoch();
                            return false;
                        }
                    }
                }
#endif
                if(sceGxmDraw(g_probeContext,SCE_GXM_PRIMITIVE_TRIANGLES,
                    SCE_GXM_INDEX_FORMAT_U16,indices,run.count)<0)return false;
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
                if(residentDraw) ++g_modelResidentDraws;
#endif
#if NEPTUNE_RESIDENT_SUBDIV_INDICES
                if(useResidentIndices) {
                    ++g_residentTopologyDraws;
                    g_residentTopologyIndices+=run.count;
                } else ++g_residentTopologyFallbacks;
#endif
                if(garilCliff) {
                    ++cliffRuns;
                    cliffQuads+=run.count/24u;
                }
            }
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
            if(tryResidentModels && !bindModelStreams(g_splitGeometry,g_splitShade)) {
                ++g_modelResidentBindFailures;
                faultGeometryEpoch();
                return false;
            }
#endif
#if LAGI_NATIVE_SHADOW_TRACE
            if(auditShadow) {
                unsigned pairs=0;
                for(unsigned s=0;s<shadowCount;++s)for(unsigned g=0;g<groundCount;++g) {
                    const auto box=lagi::nativeAuditOverlap(shadowBounds[s].bounds,groundBounds[g].bounds);
                    if(!box.valid)continue;
                    ++pairs;
                    if(g_nativeShadowProbeCount>=g_nativeShadowProbes.size())continue;
                    // Interior grid of conservative projected intersections.
                    // A sample can still belong to a third polygon or a mesh
                    // hole. Raw color/selector is not primitive attribution.
                    for(float fraction:{0.25f,0.5f,0.75f}) {
                        if(g_nativeShadowProbeCount>=g_nativeShadowProbes.size())break;
                        const unsigned x=unsigned(box.left+(box.right-box.left)*fraction);
                        const unsigned y=unsigned(box.top+(box.bottom-box.top)*fraction);
                        g_nativeShadowProbes[g_nativeShadowProbeCount++]={x,y,shadowBounds[s].polygon,groundBounds[g].polygon};
                    }
                }
                logging::writef("[NativeShadowAudit] publication=%llu BGON=%04X sources=%u shadowDrawn=%u groundDrawn=%u overlapPairs=%u probes=%u boundsOnly=1\n",
                    static_cast<unsigned long long>(g_nativeShadowPublication),unsigned(g_spriteColor.bgon),
                    shadowSources,shadowDrawn,groundDrawn,pairs,g_nativeShadowProbeCount);
            }
#endif
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
            groundBiasState.set(false);
            static unsigned groundBiasLogBudget=8;
            if(groundBiasQuads && groundBiasLogBudget) {
                --groundBiasLogBudget;
                logging::writef("[NativeGroundEffectBias] quads=%u factor=0 units=%d scene=%u\n",
                    groundBiasQuads,lagi::nativeGroundEffectBiasUnits,unsigned(g_sceneGameMode));
            }
#endif
            sceGxmSetCullMode(g_probeContext,cullMode);
            sceGxmSetFrontDepthFunc(g_probeContext,depthFunc);
            sceGxmSetBackDepthFunc(g_probeContext,depthFunc);
            sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_ENABLED);
            sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_ENABLED);
            sceGxmSetFrontPolygonMode(g_probeContext,polygonMode);
            sceGxmSetBackPolygonMode(g_probeContext,polygonMode);
            g_profileGouraudIndexUs=static_cast<unsigned>(
                sceKernelGetProcessTimeWide()-tPayload);
            g_profileGouraudDrawUs=static_cast<unsigned>(
                sceKernelGetProcessTimeWide()-drawStart);
            if(sampleOrderedPerf) {
#if NEPTUNE_RESIDENT_GEOMETRY_PREFLIGHT
                logging::writef("[NativeOrderedResidency] publication=%llu scene=%u active=%u ranges=%u invalid=%u noModel=%u billboard=%u dynamic=%u animatedColor=%u localOrigin=%u visibility=%u badTexture=%u overlap=%u resource=%u eligible=%u acquireMiss=%u certified=%u residentQuads=%u fallbackQuads=%u noBinding=%u noGeometry=%u proofBlocked=%u crossRange=%u forced=%u bindFailed=%u\n",
                    static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                    unsigned(g_sceneGameMode),unsigned(tryResidentModels),
                    residencySample.ranges,residencySample.invalid,residencySample.noModel,
                    residencySample.billboard,residencySample.dynamic,residencySample.animatedColor,
                    residencySample.localOrigin,residencySample.partialVisibility,
                    residencySample.badTexture,residencySample.overlap,residencySample.resource,
                    residencySample.eligible,residencySample.acquireMiss,residencySample.certified,
                    residencySample.residentQuads,residencySample.fallbackQuads,
                    residencySample.noBinding,residencySample.noGeometry,residencySample.proofBlocked,
                    residencySample.crossRange,residencySample.forced,residencySample.bindFailed);
#if NEPTUNE_RESIDENT_PARTIAL_CERTIFIED
                logging::writef("[NativePartialResidency] publication=%llu scene=%u candidates=%u hits=%u misses=%u resourceRejected=%u hidden=%u draws=%u quads=%u\n",
                    static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                    unsigned(g_sceneGameMode),residencySample.partialCandidates,
                    residencySample.partialHits,residencySample.partialMisses,
                    residencySample.partialResourceRejected,residencySample.hiddenRanges,
                    residencySample.partialDraws,residencySample.partialQuads);
#endif
#endif
#if LAGI_FIELD_SUBDIV_CACHE && LAGI_NATIVE_DYNAMIC_SUBDIV_REUSE && NEPTUNE_SPLIT_SUBDIV_PRIMARY
                logging::writef("[NativeDynamicSubdiv] publication=%llu scene=%u candidates=%u hits=%u writes=%u\n",
                    static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                    unsigned(g_sceneGameMode),dynamicCandidates,dynamicHits,dynamicWrites);
#endif
                logging::writef("[NativeOrderedPerf] publication=%llu scene=%u polys=%u visible=%u runs=%u textureChanges=%u payloadUs=%u planUs=%u setupUs=%u drawUs=%u residentDraws=%u fallbackRuns=%u streamChanges=%u\n",
                    static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                    unsigned(g_sceneGameMode),unsigned(model.polygonCount),visibleCount,
                    unsigned(orderedRuns.size()),textureTransitions,g_profileGouraudPayloadUs,
                    unsigned(orderedPlanEnd-orderedPlanStart),unsigned(drawStart-orderedPlanEnd),
                    g_profileGouraudDrawUs,
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
                    unsigned(g_modelResidentDraws-residentDrawsBefore),
                    unsigned(g_modelResidentFallbackRuns-residentFallbackBefore),
                    unsigned(g_modelResidentStreamChanges-streamChangesBefore)
#else
                    0u,0u,0u
#endif
                    );
            }
#if LAGI_NATIVE_OCCLUSION_AUDIT
            if(g_nativeOcclusionReady && exactRangeReplay && g_nativeModelWorkReady &&
                g_nativeOcclusionPublication==azel_bridge::published_frame_number() &&
                g_nativeModelWorkPublication==g_nativeOcclusionPublication &&
                g_nativeOcclusionMask.size()==model.polygonCount &&
                g_nativeModelWorkSlots.size()==model.polygonCount) {
                g_nativeOcclusionReady=false;
#if LAGI_NATIVE_COARSE_AUDIT
                unsigned coarseRuns=0;
                if(g_coarse.ready && g_coarse.mask.size()==model.polygonCount) {
                    for(const auto& run:orderedRuns) {
                        const auto first=run.firstIndex/24u,n=run.count/24u;
                        if(n && first<model.polygonCount && n<=model.polygonCount-first &&
                           std::all_of(g_coarse.mask.begin()+first,g_coarse.mask.begin()+first+n,
                               [](std::uint8_t v){return v!=0;}))++coarseRuns;
                    }
                }
                g_coarse.expectedRuns=unsigned(orderedRuns.size());
                reportCoarseModels(cullMode==SCE_GXM_CULL_CCW && drawState.reverseCullWinding &&
                    depthFunc==SCE_GXM_DEPTH_FUNC_LESS_EQUAL && subdividedTexturedLit &&
                    viewerRenderWidth()==960 && viewerRenderHeight()==544,coarseRuns);
#endif
                for(unsigned k=0;k<2;++k) {
                    if(LAGI_NATIVE_OCCLUSION_WINDING!=0 &&
                        LAGI_NATIVE_OCCLUSION_WINDING!=(k?1:-1))continue;
                    const auto bit=std::uint8_t(1u<<k);
                    unsigned staticQuads=0,dynamicQuads=0,requests=0,hits=0,
                        plannedQuads=0,removedRuns=0,touchedRuns=0;
                    for(std::size_t p=0;p<model.polygonCount;++p)
                        if(g_nativeOcclusionMask[p]&bit) {
                            if(p<g_liveTownStaticPolygonCount)++staticQuads;
                            else ++dynamicQuads;
                            requests+=g_nativeModelWorkSlots[p].requests;
                            hits+=g_nativeModelWorkSlots[p].hits;
                        }
                    for(const auto& run:orderedRuns) {
                        const auto first=run.firstIndex/24u;
                        const auto count=run.count/24u;
                        unsigned hidden=0;
                        for(auto p=first;p<first+count;++p)
                            hidden+=unsigned((g_nativeOcclusionMask[p]&bit)!=0u);
                        plannedQuads+=hidden;
                        touchedRuns+=unsigned(hidden!=0);
                        removedRuns+=unsigned(hidden==count);
                    }
                    logging::writef("[NativeOcclusionWork] publication=%llu scene=%u winding=%d staticHidden=%u dynamicHidden=%u requests=%u hits=%u misses=%u plannedHidden=%u fullRuns=%u touchedRuns=%u totalRuns=%u applied=0\n",
                        static_cast<unsigned long long>(g_nativeOcclusionPublication),
                        unsigned(g_sceneGameMode),k?1:-1,staticQuads,dynamicQuads,
                        requests,hits,requests-hits,plannedQuads,removedRuns,
                        touchedRuns,unsigned(orderedRuns.size()));
                    // Up to eight sampled ranges by hidden corner workload;
                    // no inference of skeletal actor identity from model IDs.
                    struct HiddenRange {
                        std::size_t index=0;
                        unsigned quads=0,requests=0;
                    };
                    std::array<HiddenRange,8> top{};
                    for(std::size_t i=0;i<g_sceneSubmissionRanges.size();++i) {
                        const auto& range=g_sceneSubmissionRanges[i];
                        if(range.first>model.polygonCount ||
                            range.count>model.polygonCount-range.first)continue;
                        HiddenRange h{i,0,0};
                        for(auto p=range.first;p<range.first+range.count;++p)
                            if(g_nativeOcclusionMask[p]&bit) {
                                ++h.quads;
                                h.requests+=g_nativeModelWorkSlots[p].requests;
                            }
                        if(!h.quads)continue;
                        for(auto& t:top)
                            if(h.requests>t.requests ||
                                (h.requests==t.requests && h.quads>t.quads))
                                std::swap(h,t);
                    }
                    const auto& sources=azel_bridge::published_submissions();
                    for(const auto& h:top)if(h.quads) {
                        const auto& range=g_sceneSubmissionRanges[h.index];
                        if(range.azelOrder>=sources.size())continue;
                        const auto& sub=sources[range.azelOrder];
                        logging::writef("[NativeOcclusionRange] publication=%llu winding=%d order=%u model=%08X generation=%llu first=%u polys=%u hidden=%u requests=%u\n",
                            static_cast<unsigned long long>(g_nativeOcclusionPublication),
                            k?1:-1,unsigned(range.azelOrder),
                            unsigned(reinterpret_cast<std::uintptr_t>(sub.model)),
                            static_cast<unsigned long long>(sub.modelGeneration),
                            unsigned(range.first),unsigned(range.count),h.quads,h.requests);
                    }
                }
            }
#endif
#if LAGI_NATIVE_MODEL_WORK_AUDIT
            if(g_nativeModelWorkReady && exactRangeReplay &&
                g_nativeModelWorkPublication==azel_bridge::published_frame_number() &&
                g_nativeModelWorkSlots.size()==model.polygonCount) {
                g_nativeModelWorkReady=false;
                struct Work {
                    unsigned polys=0,visible=0,requests=0,hits=0,quads=0,runs=0;
                    void add(const Work& b) {
                        polys+=b.polys;visible+=b.visible;requests+=b.requests;
                        hits+=b.hits;quads+=b.quads;runs+=b.runs;
                    }
                };
                const auto& sources=azel_bridge::published_submissions();
                const auto n=g_sceneSubmissionRanges.size();
                static std::vector<std::size_t> owner,ranking;
                static std::vector<Work> counts;
                static std::vector<unsigned> categories;
                owner.assign(model.polygonCount,n);
                counts.assign(n+1,{});
                categories.assign(n+1,3u);
                ranking.clear();
                bool valid=true;
                for(std::size_t i=0;i<n;++i) {
                    const auto& range=g_sceneSubmissionRanges[i];
                    if(range.azelOrder>=sources.size() || range.first>=owner.size() ||
                        range.count>owner.size()-range.first) {valid=false;break;}
                    const auto& sub=sources[range.azelOrder];
                    categories[i]=sub.state.billboard?2u:
                        (range.first>=g_liveTownStaticPolygonCount?1u:0u);
                    for(auto p=range.first;p<range.first+range.count;++p) {
                        if(owner[p]!=n) {valid=false;break;}
                        owner[p]=i;
                    }
                    if(!valid)break;
                }
                if(valid) {
                    for(std::size_t p=0;p<owner.size();++p) {
                        auto& w=counts[owner[p]];
                        ++w.polys;
                        w.visible+=unsigned(g_liveTownGouraudPrep[p].visible);
                        w.requests+=g_nativeModelWorkSlots[p].requests;
                        w.hits+=g_nativeModelWorkSlots[p].hits;
                    }
                    unsigned cross=0;
                    for(const auto& run:orderedRuns) {
                        const auto first=run.firstIndex/24u;
                        const auto end=first+run.count/24u;
                        if(first>=owner.size() || end>owner.size()) {valid=false;break;}
                        const auto startOwner=owner[first];
                        ++counts[startOwner].runs;
                        bool crosses=false;
                        for(auto p=first;p<end;++p) {
                            ++counts[owner[p]].quads;
                            crosses|=owner[p]!=startOwner;
                        }
                        cross+=unsigned(crosses);
                    }
                    if(valid) {
                        Work groups[4]{};
                        for(std::size_t i=0;i<counts.size();++i)groups[categories[i]].add(counts[i]);
                        const auto publication=static_cast<unsigned long long>(g_nativeModelWorkPublication);
                        for(unsigned k=0;k<4;++k) {
                            const auto& w=groups[k];
                            logging::writef("[NativeModelWorkGroup] publication=%llu scene=%u class=%u polys=%u visible=%u requests=%u hits=%u misses=%u plannedQuads=%u runStarts=%u crossRuns=%u\n",
                                publication,unsigned(g_sceneGameMode),k,w.polys,w.visible,w.requests,w.hits,w.requests-w.hits,w.quads,w.runs,cross);
                        }
                        // Top eight by actual requests and top eight by planned run starts.
                        // Log each range once; skeletal parts are not assumed to share actor identity.
                        static std::vector<std::uint8_t> emitted;
                        emitted.assign(n,0u);
                        for(unsigned rankMode=0;rankMode<2;++rankMode) {
                            ranking.clear();
                            for(std::size_t i=0;i<n;++i)
                                if(counts[i].requests || counts[i].runs)ranking.push_back(i);
                            std::sort(ranking.begin(),ranking.end(),[&](std::size_t a,std::size_t b){
                                const auto x=rankMode?counts[a].runs:counts[a].requests;
                                const auto y=rankMode?counts[b].runs:counts[b].requests;
                                return x!=y?x>y:a<b;
                            });
                            unsigned reported=0;
                            for(auto i:ranking) {
                                if(reported++>=8u)break;
                                if(emitted[i])continue;
                                emitted[i]=1u;
                                const auto& range=g_sceneSubmissionRanges[i];
                                const auto& sub=sources[range.azelOrder];
                                const auto& w=counts[i];
                                logging::writef("[NativeModelWorkRange] publication=%llu scene=%u class=%u order=%u model=%08X generation=%llu bundle=%d cell=%u object=%08X table=%08X first=%u polys=%u visible=%u requests=%u hits=%u misses=%u plannedQuads=%u runStarts=%u\n",
                                    publication,unsigned(g_sceneGameMode),categories[i],unsigned(range.azelOrder),
                                    unsigned(reinterpret_cast<std::uintptr_t>(sub.model)),
                                    static_cast<unsigned long long>(sub.modelGeneration),int(sub.bundleIndex),
                                    unsigned(sub.cellIndex),unsigned(sub.objectIndex),unsigned(sub.modelTableOffset),
                                    unsigned(range.first),w.polys,w.visible,w.requests,w.hits,w.requests-w.hits,w.quads,w.runs);
                            }
                        }
                    }
                }
                if(!valid)logging::writef("[NativeModelWorkInvalid] publication=%llu\n",
                    static_cast<unsigned long long>(g_nativeModelWorkPublication));
            }
#endif
            static int lastCliffView=-1;
            if(garilCliffObjects && lastCliffView!=g_viewMode) {
                lastCliffView=g_viewMode;
                logging::writef(
                    "[GarilCliffDraw] view=%d objects=%u runs=%u quads=%u depth=%s\n",
                    g_viewMode,garilCliffObjects,cliffRuns,cliffQuads,
                    cliffDepthBypass?"ALWAYS_NO_WRITE":"SCENE");
            }
            if(!garilCliffObjects)lastCliffView=-1;
            static unsigned orderedTraceBudget=4u;
            if(orderedTraceBudget) {
                --orderedTraceBudget;
                logging::writef("[NativeVdp1CommandOrder] scene=%u polygons=%u visible=%u runs=%u textureChanges=%u orderedPolys=%u depthScene=%u depthFunc=LEQUAL opaqueWrites=1 halfWrites=0 nativeSourceOrder=1 azelSubmissionReplay=%u unrangedPolys=%u blendStateSplits=%u texturePmodMismatches=%u exactRangeReplay=%u\n",
                    unsigned(g_sceneGameMode),unsigned(model.polygonCount),
                    visibleCount,unsigned(orderedRuns.size()),textureTransitions,
                    orderedCount,unsigned(depthScene),replayedSubmissions,
                    unrangedPolygons,blendStateSplits,materialPmodMismatches,unsigned(exactRangeReplay));
            }
            g_liveTownCanonicalSubdivFull = sceneStaticPositions && g_viewMode == 7;
#if NEPTUNE_SPLIT_SUBDIV_PRIMARY
            g_liveTownCanonicalSubdivPrimary = primary;
#endif
            return true;
        }

        const auto submitSubdivRange = [&](std::size_t first,
                                           std::size_t count,
                                           bool orderedShadow) -> bool {
            if (!count)
                return true;

            const std::size_t end =
                std::min(first + count, model.polygonCount);
            if (first >= end)
                return true;

            activeBuckets.clear();

            for (std::size_t p = first; p < end; ++p) {
                if (!visibleQuads[p])
                    continue;
                const unsigned int bucket =
                    subdividedTexturedLit
                        ? model.polygonTextureIndices[p] : 0u;
                if (bucket < bucketCount) {
                    if (batchCounts[bucket] == 0u)
                        activeBuckets.push_back(bucket);
                    batchCounts[bucket] += 24u;
                }
            }

            // Draw order was historically ascending texture index. Keep that
            // exact ordering while avoiding a full resident-texture scan for
            // every world/mesh phase; most small ordered mesh ranges touch
            // only one or two buckets.
            std::sort(activeBuckets.begin(), activeBuckets.end());

            // As above, preserve every phase's submitted indices until
            // sceGxmEndScene/Finish. Full mode uses 24 generated indices per
            // original Saturn quad, so the source polygon range maps directly
            // to a non-overlapping buffer slice.
            const unsigned int phaseBase =
                static_cast<unsigned int>(first * 24u);
            const unsigned int phaseCapacity =
                static_cast<unsigned int>((end - first) * 24u);
            unsigned int totalVisibleIndices = 0u;
            for (const unsigned int t : activeBuckets) {
                g_vdp1TextureBatches[t].firstIndex =
                    phaseBase + totalVisibleIndices;
                g_vdp1TextureBatches[t].indexCount = batchCounts[t];
                batchWrite[t] =
                    phaseBase + totalVisibleIndices;
                totalVisibleIndices += batchCounts[t];
            }
            if (totalVisibleIndices > phaseCapacity ||
                phaseBase + totalVisibleIndices >
                    g_vdp1SubdivIndexCapacity) {
                for (const unsigned int t : activeBuckets)
                    batchCounts[t] = 0u;
                return false;
            }

            for (std::size_t p = first; p < end; ++p) {
                if (!visibleQuads[p])
                    continue;
                const unsigned int bucket =
                    subdividedTexturedLit
                        ? model.polygonTextureIndices[p] : 0u;
                if (bucket >= bucketCount)
                    continue;
                unsigned int& write = batchWrite[bucket];
                const unsigned int quadIndexBase =
                    static_cast<unsigned int>(p) * 24u;
                std::memcpy(
                    g_vdp1SubdivIndices + write,
                    g_vdp1SubdivQuadIndices.data() + quadIndexBase,
                    24u * sizeof(std::uint16_t));
                write += 24u;
            }

            for (const unsigned int t : activeBuckets) {
                const TextureBatch& batch = g_vdp1TextureBatches[t];

                bool mesh = false;
                const bool blended = subdividedTexturedLit && lagi::vdp1_half_transparent(g_vdp1GpuTextures[t].cmdPmod);
                if (subdividedTexturedLit) {
                    mesh = g_vdp1GpuTextures[t].mesh;
                    if (orderedShadow) {
                        sceGxmSetFrontPolygonMode(
                            g_probeContext,
                            SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
                        sceGxmSetBackPolygonMode(
                            g_probeContext,
                            SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
                        sceGxmSetCullMode(
                            g_probeContext, SCE_GXM_CULL_NONE);
                        sceGxmSetFrontDepthFunc(
                            g_probeContext, lagi::native_scene_depth_mode(g_sceneGameMode) ? depthFunc : SCE_GXM_DEPTH_FUNC_ALWAYS);
                        sceGxmSetBackDepthFunc(
                            g_probeContext, lagi::native_scene_depth_mode(g_sceneGameMode) ? depthFunc : SCE_GXM_DEPTH_FUNC_ALWAYS);
                        sceGxmSetFrontDepthWriteEnable(
                            g_probeContext,
                            lagi::native_scene_depth_mode(g_sceneGameMode) ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED);
                        sceGxmSetBackDepthWriteEnable(
                            g_probeContext,
                            lagi::native_scene_depth_mode(g_sceneGameMode) ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED);
                    }
                    sceGxmSetFragmentProgram(
                        g_probeContext,
                        blended ? g_nativeBlendPrograms[mesh ? BlendMeshSubdiv : BlendSubdiv] :
                        (mesh ? g_meshSubdivFragmentProgram : g_texturedGouraudSubdivFragmentProgram));
                    sceGxmSetFragmentTexture(
                        g_probeContext, 0,
                        &g_vdp1GpuTextures[t].texture);
                }

                if (blended) {
                    sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
                    sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
                }
                sceGxmDraw(
                    g_probeContext,
                    SCE_GXM_PRIMITIVE_TRIANGLES,
                    SCE_GXM_INDEX_FORMAT_U16,
                    g_vdp1SubdivIndices + batch.firstIndex,
                    batch.indexCount);

                if (blended && !orderedShadow) {
                    sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_ENABLED);
                    sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_ENABLED);
                }

                if (orderedShadow) {
                    sceGxmSetCullMode(g_probeContext, cullMode);
                    sceGxmSetFrontDepthFunc(g_probeContext, depthFunc);
                    sceGxmSetBackDepthFunc(g_probeContext, depthFunc);
                    sceGxmSetFrontDepthWriteEnable(
                        g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);
                    sceGxmSetBackDepthWriteEnable(
                        g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);
                    sceGxmSetFrontPolygonMode(g_probeContext, polygonMode);
                    sceGxmSetBackPolygonMode(g_probeContext, polygonMode);
                }
            }

            for (const unsigned int t : activeBuckets) {
                batchCounts[t] = 0u;
                batchWrite[t] = 0u;
            }
            return true;
        };

        const std::uint64_t tIndex = sceKernelGetProcessTimeWide();
        bool phaseResult = true;
        if (subdividedTexturedLit &&
            g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
            !g_sceneSubmissionRanges.empty()) {
            for(const auto& range:g_sceneSubmissionRanges) {
                const std::size_t end=std::min(range.first+range.count,model.polygonCount);
                for(std::size_t p=range.first;p<end && phaseResult;) {
                    const unsigned texture=model.polygonTextureIndices[p];
                    const bool ordered=(model.polygons[p].cmdPmod&0x0100u) ||
                        lagi::vdp1_half_transparent(model.polygons[p].cmdPmod);
                    std::size_t next=p+1;
                    while(next<end && model.polygonTextureIndices[next]==texture &&
                        bool((model.polygons[next].cmdPmod&0x0100u) ||
                            lagi::vdp1_half_transparent(model.polygons[next].cmdPmod))==ordered)++next;
                    phaseResult=submitSubdivRange(p,next-p,ordered);
                    p=next;
                }
                if(!phaseResult)break;
            }
            if(phaseResult && g_liveTownShadowPolygonCount)
                phaseResult=submitSubdivRange(g_liveTownShadowFirstPolygon,g_liveTownShadowPolygonCount,true);
            if(phaseResult && g_liveTownEdgePolygonCount)
                phaseResult=submitSubdivRange(g_liveTownEdgeFirstPolygon,g_liveTownEdgePolygonCount,false);
            const std::size_t tail=g_liveTownEdgeFirstPolygon+g_liveTownEdgePolygonCount;
            if(phaseResult && g_liveTownEdgePolygonCount && tail<model.polygonCount)
                phaseResult=submitSubdivRange(tail,model.polygonCount-tail,false);
        } else {
            phaseResult=submitSubdivRange(0u,model.polygonCount,false);
        }
        g_profileGouraudIndexUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - tIndex);
        g_profileGouraudDrawUs = g_profileGouraudIndexUs;
        return phaseResult;
    }

    if (gouraudPath) {
        const bool useLiveTownPrep =
            g_liveTownGouraudPrepValid &&
            g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
            model.vertices == g_liveTownGouraudPrepVertices &&
            model.polygonCount == g_liveTownGouraudPrepPolygonCount &&
            g_liveTownGouraudPrep.size() == model.polygonCount;
        g_profileGouraudProjectUs = 0u;
        g_profileGouraudPayloadUs = 0u;
        g_profileGouraudBucketUs = 0u;
        g_profileGouraudIndexUs = 0u;
        g_profileGouraudDrawUs = 0u;
        if (!useLiveTownPrep) {
            g_profileGouraudVisibleQuads = 0u;
            g_profileGouraudTotalQuads =
                static_cast<unsigned int>(model.polygonCount);
        }

        // Preserve original Saturn quad identity and attach the four recovered
        // Gouraud corner values to every generated triangle vertex. The final
        // shaders interpolate those values with the accepted VDP1-style
        // projected scanline method.
        static const unsigned int cornerVertex[4] = {0, 1, 2, 5};
        ViewerMat4 wvp{};
        std::memcpy(wvp.m, drawState.wvp, sizeof(wvp.m));

        const unsigned int textureBucketCount =
            texturedLit
                ? static_cast<unsigned int>(g_vdp1GpuTextures.size())
                : 1u;
        if (textureBucketCount == 0u)
            return false;

        static std::vector<unsigned int> batchCounts;
        static std::vector<unsigned int> batchWrite;
        static std::vector<std::uint8_t> visibleQuads;
        batchCounts.assign(textureBucketCount, 0u);
        batchWrite.assign(textureBucketCount, 0u);
        visibleQuads.assign(model.polygonCount, 0u);

        const std::uint64_t tProjectPayload = sceKernelGetProcessTimeWide();
        std::uint64_t projectAccumUs = 0u;
        std::uint64_t payloadAccumUs = 0u;
        for (unsigned int p = 0;
             p < static_cast<unsigned int>(model.polygonCount); ++p) {
            const std::uint16_t textureIndex =
                texturedLit ? model.polygonTextureIndices[p] : 0u;
            if (textureIndex >= textureBucketCount)
                continue;

            ViewerScreenPoint screen[4];
            if (useLiveTownPrep) {
                auto& prep = g_liveTownGouraudPrep[p];
                if (!prep.visible)
                    continue;
                projectLiveTownGouraudScreen(wvp, p, prep);
                std::memcpy(screen, prep.screen, sizeof(screen));
            } else {
                const std::uint64_t tProject = sceKernelGetProcessTimeWide();
                bool visible = true;
                std::uint8_t sharedOutcode = 0x3Fu;

                // Preserve the original conservative fallback for diagnostic
                // and non-live Gouraud sources.
                for (unsigned int corner = 0; corner < 4; ++corner) {
                    const auto& v =
                        model.vertices[p * 6u + cornerVertex[corner]];
                    const float clipX =
                        v.x * wvp.m[0] + v.y * wvp.m[4] +
                        v.z * wvp.m[8] + wvp.m[12];
                    const float clipY =
                        v.x * wvp.m[1] + v.y * wvp.m[5] +
                        v.z * wvp.m[9] + wvp.m[13];
                    const float clipZ =
                        v.x * wvp.m[2] + v.y * wvp.m[6] +
                        v.z * wvp.m[10] + wvp.m[14];
                    const float clipW =
                        v.x * wvp.m[3] + v.y * wvp.m[7] +
                        v.z * wvp.m[11] + wvp.m[15];

                    std::uint8_t outcode = 0u;
                    if (clipX < -clipW) outcode |= 1u << 0;
                    if (clipX >  clipW) outcode |= 1u << 1;
                    if (clipY < -clipW) outcode |= 1u << 2;
                    if (clipY >  clipW) outcode |= 1u << 3;
                    if (clipZ <  0.0f)  outcode |= 1u << 4;
                    if (clipZ >  clipW) outcode |= 1u << 5;
                    sharedOutcode &= outcode;

                    if (clipW <= 0.00001f) {
                        visible = false;
                        continue;
                    }

                    const float invW = 1.0f / clipW;
                    screen[corner].x =
                        (clipX * invW * 0.5f + 0.5f) *
                        static_cast<float>(viewerRenderWidth());
                    screen[corner].y =
                        (0.5f - clipY * invW * 0.5f) *
                        static_cast<float>(viewerRenderHeight());
                    screen[corner].valid = true;
                }
                projectAccumUs += sceKernelGetProcessTimeWide() - tProject;
                if (!visible || sharedOutcode != 0u)
                    continue;
                ++g_profileGouraudVisibleQuads;
            }

            visibleQuads[p] = 1u;

            const std::uint64_t tPayload = sceKernelGetProcessTimeWide();
            const auto& gouraud = model.gouraud555[p];
            const float payload[5][4] = {
                {
                    screen[0].x, screen[0].y,
                    screen[1].x, screen[1].y
                },
                {
                    screen[2].x, screen[2].y,
                    screen[3].x, screen[3].y
                },
                {
                    gouraud.corner[0][0],
                    gouraud.corner[1][0],
                    gouraud.corner[2][0],
                    gouraud.corner[3][0]
                },
                {
                    gouraud.corner[0][1],
                    gouraud.corner[1][1],
                    gouraud.corner[2][1],
                    gouraud.corner[3][1]
                },
                {
                    gouraud.corner[0][2],
                    gouraud.corner[1][2],
                    gouraud.corner[2][2],
                    gouraud.corner[3][2]
                }
            };

            for (unsigned int k = 0; k < 6u; ++k) {
                auto& v = g_vdp1GouraudVertices[p * 6u + k];
                std::memcpy(v.quadScreen01, payload[0], sizeof(payload[0]));
                std::memcpy(v.quadScreen23, payload[1], sizeof(payload[1]));
                std::memcpy(v.gouraudR, payload[2], sizeof(payload[2]));
                std::memcpy(v.gouraudG, payload[3], sizeof(payload[3]));
                std::memcpy(v.gouraudB, payload[4], sizeof(payload[4]));
            }

            batchCounts[textureIndex] += 6u;
            payloadAccumUs += sceKernelGetProcessTimeWide() - tPayload;
        }
        (void)tProjectPayload;
        g_profileGouraudProjectUs = static_cast<unsigned int>(projectAccumUs);
        g_profileGouraudPayloadUs = static_cast<unsigned int>(payloadAccumUs);

        const std::uint64_t tBucket = sceKernelGetProcessTimeWide();
        unsigned int totalVisibleIndices = 0u;
        if (g_vdp1TextureBatches.size() < textureBucketCount)
            g_vdp1TextureBatches.resize(textureBucketCount);

        for (unsigned int t = 0; t < textureBucketCount; ++t) {
            g_vdp1TextureBatches[t].firstIndex = totalVisibleIndices;
            g_vdp1TextureBatches[t].indexCount = batchCounts[t];
            batchWrite[t] = totalVisibleIndices;
            totalVisibleIndices += batchCounts[t];
        }

        if (totalVisibleIndices >
            static_cast<unsigned int>(model.vertexCount))
            return false;
        g_profileGouraudBucketUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - tBucket);

        const std::uint64_t tIndex = sceKernelGetProcessTimeWide();
        for (unsigned int p = 0;
             p < static_cast<unsigned int>(model.polygonCount); ++p) {
            if (!visibleQuads[p])
                continue;

            const std::uint16_t textureIndex =
                texturedLit ? model.polygonTextureIndices[p] : 0u;
            if (textureIndex >= textureBucketCount ||
                batchCounts[textureIndex] == 0u)
                continue;

            unsigned int& write = batchWrite[textureIndex];
            for (unsigned int k = 0; k < 6u; ++k) {
                g_vdp1TextureIndices[write++] =
                    static_cast<std::uint16_t>(p * 6u + k);
            }
        }

        g_profileGouraudIndexUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - tIndex);

        const std::uint64_t tDraw = sceKernelGetProcessTimeWide();
        unsigned int submittedBatches = 0u;
        for (unsigned int t = 0; t < textureBucketCount; ++t) {
            const TextureBatch& batch = g_vdp1TextureBatches[t];
            if (!batch.indexCount)
                continue;

            if (texturedLit) {
                sceGxmSetFragmentProgram(
                    g_probeContext, lagi::vdp1_half_transparent(g_vdp1GpuTextures[t].cmdPmod)
                        ? g_nativeBlendPrograms[BlendLitHalf] : g_texturedLitHalfFragmentProgram);
                sceGxmSetFragmentTexture(
                    g_probeContext, 0, &g_vdp1GpuTextures[t].texture);
            }

            sceGxmDraw(
                g_probeContext,
                SCE_GXM_PRIMITIVE_TRIANGLES,
                SCE_GXM_INDEX_FORMAT_U16,
                g_vdp1TextureIndices + batch.firstIndex,
                batch.indexCount);
            ++submittedBatches;
        }

        g_profileGouraudDrawUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - tDraw);
        return submittedBatches != 0u ||
               totalVisibleIndices == 0u;
    }

    if (wireframe &&
        g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
        g_liveTownGouraudPrepValid &&
        g_liveTownGouraudPrepPolygonCount == model.polygonCount &&
        g_liveTownGouraudPrep.size() == model.polygonCount) {
        // The CPU model expands each original Saturn quad to:
        //     A,B,C / A,C,D
        // so triangle wireframe exposes an artificial A-C diagonal. Wires is
        // intended to visualize the source VDP1 quads, not the GXM
        // triangulation. Submit the four original perimeter edges explicitly.
        static const unsigned int cornerVertex[4] = {0u, 1u, 2u, 5u};
        static const unsigned int edgeCorners[8] = {
            0u,1u, 1u,2u, 2u,3u, 3u,0u
        };

        unsigned int write = 0u;
        for (unsigned int p = 0;
             p < static_cast<unsigned int>(model.polygonCount); ++p) {
            if (!g_liveTownGouraudPrep[p].visible)
                continue;

            const unsigned int base = p * 6u;
            for (unsigned int k = 0; k < 8u; ++k) {
                g_vdp1Indices[write++] =
                    static_cast<std::uint16_t>(
                        base + cornerVertex[edgeCorners[k]]);
            }
        }

        if (write) {
            sceGxmDraw(
                g_probeContext,
                SCE_GXM_PRIMITIVE_LINES,
                SCE_GXM_INDEX_FORMAT_U16,
                g_vdp1Indices,
                write);
        }

        // Visualize the two interior boundaries of Full mode's 3x3 vertex
        // grid (four sub-quads). These are diagnostic-only and deliberately
        // half as bright as the interpolated source-quad outline.
        if (g_vdp1SubdivWireVertices &&
            g_vdp1SubdivWireIndices &&
            g_vdp1SubdivWireVertexCapacity >=
                model.polygonCount * 4u) {
            unsigned int subdivWrite = 0u;

            auto midpoint = [](
                const azel::DebugColorVertex& a,
                const azel::DebugColorVertex& b) {
                azel::DebugColorVertex v{};
                v.x = (a.x + b.x) * 0.5f;
                v.y = (a.y + b.y) * 0.5f;
                v.z = (a.z + b.z) * 0.5f;

                // Midpoint color would normally be (a+b)/2. Divide that by
                // two again so the subdivision line is exactly 50% brightness.
                v.r = static_cast<std::uint8_t>(
                    (static_cast<unsigned int>(a.r) + b.r) / 4u);
                v.g = static_cast<std::uint8_t>(
                    (static_cast<unsigned int>(a.g) + b.g) / 4u);
                v.b = static_cast<std::uint8_t>(
                    (static_cast<unsigned int>(a.b) + b.b) / 4u);
                v.a = 255u;
                return v;
            };

            for (unsigned int p = 0;
                 p < static_cast<unsigned int>(model.polygonCount); ++p) {
                if (!g_liveTownGouraudPrep[p].visible)
                    continue;

                const unsigned int base = p * 6u;
                const auto& a = model.vertices[base + cornerVertex[0]];
                const auto& b = model.vertices[base + cornerVertex[1]];
                const auto& c = model.vertices[base + cornerVertex[2]];
                const auto& d = model.vertices[base + cornerVertex[3]];

                // Vertical center boundary: midpoint(AB) -> midpoint(DC).
                g_vdp1SubdivWireVertices[subdivWrite++] =
                    midpoint(a, b);
                g_vdp1SubdivWireVertices[subdivWrite++] =
                    midpoint(d, c);

                // Horizontal center boundary: midpoint(AD) -> midpoint(BC).
                g_vdp1SubdivWireVertices[subdivWrite++] =
                    midpoint(a, d);
                g_vdp1SubdivWireVertices[subdivWrite++] =
                    midpoint(b, c);
            }

            if (subdivWrite) {
                sceGxmSetVertexStream(
                    g_probeContext, 0, g_vdp1SubdivWireVertices);
                sceGxmDraw(
                    g_probeContext,
                    SCE_GXM_PRIMITIVE_LINES,
                    SCE_GXM_INDEX_FORMAT_U16,
                    g_vdp1SubdivWireIndices,
                    subdivWrite);

                // Restore the normal stream even though this branch returns;
                // keeping submission state local makes later refactors safe.
                sceGxmSetVertexStream(
                    g_probeContext, 0, g_vdp1Vertices);
            }
        }
        return true;
    }

    // Auth Flat is the cleanest benchmark for backend submission cost. Keep
    // Azel's submitted model set intact and compact only the final index list:
    // reject a quad iff all four original Saturn corners lie outside one same
    // clip plane. Intersecting/partially clipped quads are always preserved.
    if (drawState.mode == Vdp1RenderMode::PolygonColor &&
        g_viewMode == 9 &&
        g_residentVdp1Model == ResidentVdp1Model::LiveTown &&
        model.vertexCount == model.polygonCount * 6u) {
        static const unsigned int cornerVertex[4] = {0u, 1u, 2u, 5u};
        ViewerMat4 wvp{};
        std::memcpy(wvp.m, drawState.wvp, sizeof(wvp.m));

        g_authFlatTotalQuads =
            static_cast<unsigned int>(model.polygonCount);
        g_authFlatVisibleQuads = 0u;
        g_authFlatDrawCalls = 0u;

        // Keep both index lists in the GXM-mapped index buffer. Passing a
        // std::vector's host pointer directly to sceGxmDraw is invalid on Vita
        // and can crash the GPU driver.
        unsigned int ordinaryWrite = 0u;
        unsigned int meshWrite =
            static_cast<unsigned int>(model.vertexCount);

        for (unsigned int p = 0;
             p < static_cast<unsigned int>(model.polygonCount); ++p) {
            std::uint8_t sharedOutcode = 0x3Fu;
            for (unsigned int corner = 0; corner < 4u; ++corner) {
                sharedOutcode &= viewerClipOutcode(
                    wvp,
                    model.vertices[p * 6u + cornerVertex[corner]]);
            }
            if (sharedOutcode != 0u)
                continue;

            ++g_authFlatVisibleQuads;
            const bool mesh = (model.polygons[p].cmdPmod & 0x0100u) != 0u;
            if (mesh) {
                meshWrite -= 6u;
                for (unsigned int k = 0; k < 6u; ++k)
                    g_vdp1Indices[meshWrite + k] =
                        static_cast<std::uint16_t>(p * 6u + k);
            } else {
                for (unsigned int k = 0; k < 6u; ++k)
                    g_vdp1Indices[ordinaryWrite++] =
                        static_cast<std::uint16_t>(p * 6u + k);
            }
        }

        if (ordinaryWrite != 0u) {
            sceGxmDraw(
                g_probeContext,
                SCE_GXM_PRIMITIVE_TRIANGLES,
                SCE_GXM_INDEX_FORMAT_U16,
                g_vdp1Indices,
                ordinaryWrite);
            ++g_authFlatDrawCalls;
        }

        const unsigned int meshCount =
            static_cast<unsigned int>(model.vertexCount) - meshWrite;
        if (meshCount != 0u) {
            sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
            sceGxmSetFrontDepthFunc(
                g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
            sceGxmSetBackDepthFunc(
                g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
            sceGxmSetFrontDepthWriteEnable(
                g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
            sceGxmSetBackDepthWriteEnable(
                g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
            sceGxmDraw(
                g_probeContext,
                SCE_GXM_PRIMITIVE_TRIANGLES,
                SCE_GXM_INDEX_FORMAT_U16,
                g_vdp1Indices + meshWrite,
                meshCount);
            sceGxmSetCullMode(g_probeContext, cullMode);
            sceGxmSetFrontDepthFunc(g_probeContext, depthFunc);
            sceGxmSetBackDepthFunc(g_probeContext, depthFunc);
            sceGxmSetFrontDepthWriteEnable(
                g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);
            sceGxmSetBackDepthWriteEnable(
                g_probeContext, SCE_GXM_DEPTH_WRITE_ENABLED);
            ++g_authFlatDrawCalls;
        }
        return true;
    }

    sceGxmDraw(
        g_probeContext,
        SCE_GXM_PRIMITIVE_TRIANGLES,
        SCE_GXM_INDEX_FORMAT_U16,
        g_vdp1Indices,
        static_cast<unsigned int>(model.vertexCount));
    return true;
}

template<class Work,class Finish>
static bool transferSceneClear(std::uint32_t* pixels,int width,int height,int pitch,
                               bool overlap,Work work,Finish finish)
{
    if (!pixels || width <= 0 || height <= 0 || pitch < width) return false;
    // Transfer engine writes uncached color storage without a 2 MiB CPU
    // memset each full-resolution frame. Finish before BeginScene consumes
    // the destination. Keep the exact CPU clear when transfers are rejected.
    const int submitted = sceGxmTransferFill(0, SCE_GXM_TRANSFER_FORMAT_U8U8U8U8_ABGR,
        pixels, 0, 0, static_cast<unsigned>(pitch), static_cast<unsigned>(height),
        pitch * static_cast<int>(sizeof(std::uint32_t)), nullptr, 0, nullptr);
    if (submitted >= 0) return lagi::retire_native_clear(overlap,work,finish);
    std::memset(pixels, 0, static_cast<std::size_t>(pitch) * height * sizeof(std::uint32_t));
    return true;
}

static bool clearNativeSceneColorBuffer(std::uint32_t* pixels, int width, int height, int pitch)
{
    return transferSceneClear(pixels,width,height,pitch,false,[]{},[]{return sceGxmTransferFinish();});
}

static void drawColorOffsetPass(
    SceGxmFragmentProgram* program,
    int red, int green, int blue)
{
    if (!program || !g_fadeVertices || !g_fadeIndices)
        return;
    if (red <= 0 && green <= 0 && blue <= 0)
        return;

    if (g_overlayVertexSlot >= kOverlayVertexSlots)
        return;
    auto* vertices = g_fadeVertices + 6u * g_overlayVertexSlot++;
    std::memcpy(vertices, g_fadeVertices, 6u * sizeof(*vertices));
    const std::uint8_t r = static_cast<std::uint8_t>(
        std::clamp(red, 0, 255));
    const std::uint8_t g = static_cast<std::uint8_t>(
        std::clamp(green, 0, 255));
    const std::uint8_t b = static_cast<std::uint8_t>(
        std::clamp(blue, 0, 255));

    for (unsigned i = 0; i < 6u; ++i) {
        vertices[i].r = r;
        vertices[i].g = g;
        vertices[i].b = b;
        vertices[i].a = 255u;
    }

    sceGxmSetVertexProgram(g_probeContext, g_probeVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext, program);
    sceGxmSetFrontPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetFrontDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);

    void* uniforms = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniforms) < 0 || !uniforms)
        return;

    const ViewerMat4 identity = viewerIdentity();
    sceGxmSetUniformDataF(
        uniforms, g_probeWvpParam, 0, 16, identity.m);
    sceGxmSetVertexStream(g_probeContext, 0, vertices);
    sceGxmDraw(
        g_probeContext,
        SCE_GXM_PRIMITIVE_TRIANGLES,
        SCE_GXM_INDEX_FORMAT_U16,
        g_fadeIndices,
        6u);
}

static bool frontendHasSharedColorOffset()
{
    // When every Saturn layer (including SPRITE and BACK) uses one bank,
    // apply the offset once after composition. This also covers VDP1 pixels
    // without tinting transparent texels or applying the fade twice.
    const unsigned enable=g_azelColorOffsetEnable.load(std::memory_order_relaxed)&0x7fu;
    const unsigned select=g_azelColorOffsetSelect.load(std::memory_order_relaxed)&0x7fu;
    // Mixed bank selectors are still a shared offset when native A/B RGB
    // values match (D5 selects B for RBG0 and A for its sprite particles).
    return lagi::shared_color_offset(enable,select,
        g_azelColorOffsetARed.load(std::memory_order_relaxed),
        g_azelColorOffsetAGreen.load(std::memory_order_relaxed),
        g_azelColorOffsetABlue.load(std::memory_order_relaxed),
        g_azelColorOffsetBRed.load(std::memory_order_relaxed),
        g_azelColorOffsetBGreen.load(std::memory_order_relaxed),
        g_azelColorOffsetBBlue.load(std::memory_order_relaxed));
}

static void drawAzelColorOffsetForLayer(
    unsigned int layerBit,
    bool requireEnable)
{
    // Saturn VDP2 CLOFEN/CLOFSL bit assignment:
    //   bit 6 SPRITE, bit 5 BACK, bit 4 RBG0,
    //   bit 3 NBG3, bit 2 NBG2, bit 1 NBG1, bit 0 NBG0.
    //
    // Some front-end fade paths in the reconstructed Azel runtime clear
    // CLOFEN while their live fade channel still carries the intended
    // fullscreen transition. Those compatibility paths can opt out of the
    // enable test, but real layer composition (D5 RBG0) must honor CLOFEN.
    const unsigned int enable =
        g_azelColorOffsetEnable.load(std::memory_order_relaxed);
    if (requireEnable && (enable & layerBit) == 0u)
        return;

    const unsigned int select =
        g_azelColorOffsetSelect.load(std::memory_order_relaxed);
    const bool useB = (select & layerBit) != 0u;

    const int red = useB
        ? g_azelColorOffsetBRed.load(std::memory_order_relaxed)
        : g_azelColorOffsetARed.load(std::memory_order_relaxed);
    const int green = useB
        ? g_azelColorOffsetBGreen.load(std::memory_order_relaxed)
        : g_azelColorOffsetAGreen.load(std::memory_order_relaxed);
    const int blue = useB
        ? g_azelColorOffsetBBlue.load(std::memory_order_relaxed)
        : g_azelColorOffsetABlue.load(std::memory_order_relaxed);

    // Saturn VDP2 color-offset registers are signed 9-bit values. Azel's
    // host reconstruction stores them in s16, so intermediate fade math can
    // legitimately run outside the hardware range (for example -263). Real
    // VDP2 keeps only the low nine bits on register write; reproduce that
    // wrap before translating the offset to GXM instead of clamping it.
    auto hardwareSigned9 = [](int value) -> int {
        const unsigned int raw =
            static_cast<unsigned int>(value) & 0x1FFu;
        return (raw & 0x100u)
            ? static_cast<int>(raw) - 0x200
            : static_cast<int>(raw);
    };

    // Native fade endpoints already span signed-nine-bit -256..+255.
    // Do not multiply them again in the display domain.
    const int displayRed =
        std::clamp(hardwareSigned9(red), -255, 255);
    const int displayGreen =
        std::clamp(hardwareSigned9(green), -255, 255);
    const int displayBlue =
        std::clamp(hardwareSigned9(blue), -255, 255);

    drawColorOffsetPass(
        g_colorOffsetAddFragmentProgram,
        std::max(displayRed, 0),
        std::max(displayGreen, 0),
        std::max(displayBlue, 0));
    drawColorOffsetPass(
        g_colorOffsetSubtractFragmentProgram,
        std::max(-displayRed, 0),
        std::max(-displayGreen, 0),
        std::max(-displayBlue, 0));
}

static void drawAzelFrontendFadeOffset()
{
    // The native movie/title state machine drives its transition through the
    // same fade channels even after the reconstructed VDP2 setup has cleared
    // CLOFEN. The platform movie surface stands in for Saturn's composed
    // front-end output, so apply the live channel as a fullscreen compatibility
    // pass. CLOFSL is normally zero in this path; use NBG0's select bit so the
    // A/B choice remains deterministic if Azel changes it.
    constexpr unsigned int kNbg0Bit = 0x01u;
    drawAzelColorOffsetForLayer(kNbg0Bit, true);
}


static bool renderCinepakResolvePass()
{
    if (!g_movieUsesCinepakPayload ||
        !g_cinepakResolveColorBuffer ||
        !g_cinepakResolveVertices ||
        !g_cinepakResolveIndices)
        return false;

    g_overlayVertexSlot = 0;
    const int beginResult = sceGxmBeginScene(
        g_probeContext,
        0,
        g_cinepakResolveRenderTarget,
        nullptr,
        nullptr,
        nullptr,
        &g_cinepakResolveColorSurface,
        nullptr);
    if (beginResult < 0) {
        logging::writef(
            "[MovieRender] FAIL Cinepak resolve begin=0x%08X\n",
            static_cast<unsigned int>(beginResult));
        return false;
    }

    sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext, g_cinepakFragmentProgram);
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetDefaultRegionClipAndViewport(
        g_probeContext,
        static_cast<int>(g_movieWidth) - 1,
        static_cast<int>(g_movieHeight) - 1);
    sceGxmSetFrontDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetFrontPolygonMode(
        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(
        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);

    bool submitted = false;
    void* vertexUniforms = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &vertexUniforms) >= 0 &&
        vertexUniforms) {
        const float identity[16] = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f,
        };
        sceGxmSetUniformDataF(
            vertexUniforms, g_textureWvpParam, 0, 16, identity);
        // First pass reads the compact point-sampled Cinepak payload.
        sceGxmSetFragmentTexture(g_probeContext, 0, &g_movieTexture);

        if (sceGxmSetVertexStream(
                g_probeContext, 0, g_cinepakResolveVertices) >= 0) {
            void* fragmentUniforms = nullptr;
            if (sceGxmReserveFragmentDefaultUniformBuffer(
                    g_probeContext, &fragmentUniforms) >= 0 &&
                fragmentUniforms) {
                const float movieInfo[4] = {
                    static_cast<float>(g_movieWidth),
                    static_cast<float>(g_movieHeight),
                    static_cast<float>(g_moviePayloadWidth),
                    static_cast<float>(g_moviePayloadHeight),
                };
                sceGxmSetUniformDataF(
                    fragmentUniforms,
                    g_cinepakMovieInfoParam,
                    0, 4, movieInfo);
                submitted = sceGxmDraw(
                    g_probeContext,
                    SCE_GXM_PRIMITIVE_TRIANGLES,
                    SCE_GXM_INDEX_FORMAT_U16,
                    g_cinepakResolveIndices,
                    6) >= 0;
            }
        }
    }

    sceGxmEndScene(g_probeContext, nullptr, nullptr);
    if (!submitted)
        logging::writef("[MovieRender] FAIL Cinepak resolve draw\n");
    return submitted;
}

#include "neptune_rbg_tile_program.inc"
#include "neptune_rbg_palette_lut.inc"

static bool drawVdp2Rbg0Gpu(
    const RbgGpuState& rbg, const void* rawTextureData,
    const azel::DebugTextureVertex* vertices, const std::uint16_t* indices,
    float xExtent, bool frontend,const int* nativeOffset=nullptr)
{
    bool rbgSubmitted = true;
    const bool decodedSource=frontend?g_frontendRbgDecodedReady:g_rbgDecodedPagesReady;
    // Both the field and front-end use the same live Saturn CRAM snapshot.
    // If the small lookup texture cannot be prepared, use the existing raw
    // shader path rather than displaying stale or incorrect palette data.
    const bool decodedPages=decodedSource && prepareRbgPaletteLut(rawTextureData);
    selectRbgTileProgram(decodedPages || ((!frontend && g_sceneVdp2ByteTextureValid) && lagi::rbgTile16EightBit(
        static_cast<unsigned>(rbg.format[0]),static_cast<unsigned>(rbg.format[1]))),
        decodedPages,
        !frontend && g_rbgCoefficientRowsReady);
    if(g_rbgTileBound)
        sceGxmSetFragmentTexture(g_probeContext,1,&g_sceneVdp2ByteTexture);
    if(g_rbgDecodedBound) {
        sceGxmSetFragmentTexture(g_probeContext,1,&g_rbgDecodedAtlasTexture);
        sceGxmSetFragmentTexture(g_probeContext,3,&g_rbgPaletteLutTexture);
    }
    if(g_rbgRowsBound)
        sceGxmSetFragmentTexture(g_probeContext,2,g_rbgCoefficientLookupReady?
            &g_rbgCoefficientLookupTexture:&g_rbgCoefficientRowsTexture);

    const unsigned int rpmd =
        static_cast<unsigned int>(rbg.ctrl[0]) & 3u;
    // Never substitute an unrestricted A overlay for missing RPMD3 coverage.
    if (rpmd == 3u && (!g_vdp2WindowVertices || !g_vdp2WindowIndices))
        return false;
    const unsigned int ktctl =
        static_cast<unsigned int>(rbg.ctrl[1]);
    const unsigned int ktaof =
        static_cast<unsigned int>(rbg.ctrl[2]);
    auto submitRbgParameter =
        [&](const float* planes,
            const float* transform,
            const float* coefficient,
            unsigned int coefficientEnableBit,
            unsigned int coefficientSizeBit,
            unsigned int coefficientOffsetShift,
            const azel::DebugTextureVertex* vertices,
            const std::uint16_t* indices,
            unsigned int indexCount) -> bool {
        void* rbgUniforms = nullptr;
        if (sceGxmReserveFragmentDefaultUniformBuffer(
                g_probeContext, &rbgUniforms) < 0 ||
            !rbgUniforms)
            return false;

        for (unsigned int i = 0; i < 4u; ++i) {
            sceGxmSetUniformDataF(
                rbgUniforms,
                g_vdp2Rbg0PlaneParam[i],
                0, 4,
                g_rbgDecodedBound?((coefficientEnableBit==1u?g_rbgDecodedPlanesA:g_rbgDecodedPlanesB)+i*4u):&planes[i*4u]);
        }

        const float coefficientSize =
            (ktctl & coefficientSizeBit) ? 2.0f : 4.0f;
        const unsigned int coefficientOffset =
            (ktaof >> coefficientOffsetShift) & 0x7u;
        bool sharedPlane = true;
        for (unsigned i = 1; i < 16u; ++i)
            sharedPlane = sharedPlane && planes[i] == planes[0];
        const float rbgInfo[4] = {
            g_rbgRowsBound ? g_rbgLookupPlaneCode[coefficientEnableBit==1u?0u:1u] :
                static_cast<float>(coefficientOffset) * coefficientSize * 65536.0f,
            (ktctl & coefficientEnableBit) ? 1.0f : 0.0f,
            coefficientSize,
            sharedPlane ? 1.0f : 0.0f,
        };

        sceGxmSetUniformDataF(
            rbgUniforms,
            g_vdp2Rbg0Transform0Param,
            0, 4, &transform[0]);
        sceGxmSetUniformDataF(
            rbgUniforms,
            g_vdp2Rbg0Transform1Param,
            0, 4, &transform[4]);
        if(g_vdp2Rbg0CoefficientParam) sceGxmSetUniformDataF(
            rbgUniforms,
            g_vdp2Rbg0CoefficientParam,
            0, 4, coefficient);
        sceGxmSetUniformDataF(
            rbgUniforms,
            g_vdp2Rbg0InfoParam,
            0, 4, rbgInfo);
        // The 16x16 8-bit shader does not use CHCTLB's other fields. Decode
        // the published register bits once per draw, not for every RBG pixel.
        // The generic program keeps receiving the original register words.
        const auto makeFormat = [&](float packed, float (&out)[4]) {
            if (g_rbgTileBound || g_rbgDecodedBound) {
                const unsigned int pncr = static_cast<unsigned int>(rbg.format[1]);
                const unsigned int craofb = static_cast<unsigned int>(rbg.format[2]);
                const unsigned int bits = static_cast<unsigned int>(packed);
                const auto decoded = lagi::rbgSpecializedFormat(pncr, craofb, bits);
                out[0] = static_cast<float>(decoded.scn);
                out[1] = static_cast<float>(decoded.caos);
                out[2] = static_cast<float>(decoded.plsz);
                out[3] = static_cast<float>(decoded.screenOverAndR0tpon);
                if(g_rbgDecodedBound && (static_cast<unsigned>(rbg.format[0])&0x7000u)==0)
                    out[3]+=8.f; // Decoded-page OVPNR uses native 4-bit dots.
            } else {
                out[0] = rbg.format[0];
                out[1] = rbg.format[1];
                out[2] = rbg.format[2];
                out[3] = packed;
            }
        };
        float parameterFormat[4];
        makeFormat(rbg.parameterFormat[coefficientEnableBit == 1u ? 0u : 1u],
            parameterFormat);
        sceGxmSetUniformDataF(
            rbgUniforms,
            g_vdp2Rbg0FormatParam,
            0, 4, parameterFormat);
        const float layerWindowInfo[4] = {
            rbg.ctrl[3], rbg.ctrl[7], rbg.ctrl[5],
            lagi::rbgProjectionInverseXScale(frontend, kWidth, kHeight)
        };
        sceGxmSetUniformDataF(rbgUniforms, g_vdp2Rbg0LayerWindowParam,
            0, 4, &rbg.ctrl[8]);
        sceGxmSetUniformDataF(rbgUniforms, g_vdp2Rbg0LayerWindowInfoParam,
            0, 4, layerWindowInfo);
        float patternBanks[4],characterBanks[4];
        lagi::rbgBankPermissions(rbg.ramctl,2,patternBanks);
        lagi::rbgBankPermissions(rbg.ramctl,3,characterBanks);
        if(g_vdp2Rbg0PatternBanksParam) sceGxmSetUniformDataF(rbgUniforms,
            g_vdp2Rbg0PatternBanksParam,0,4,patternBanks);
        if(g_vdp2Rbg0CharacterBanksParam) sceGxmSetUniformDataF(rbgUniforms,
            g_vdp2Rbg0CharacterBanksParam,0,4,characterBanks);
        const float switchSize = (ktctl & 0x2u) ? 2.0f : 4.0f;
        const float switchInfo[4] = {
            g_rbgRowsBound?g_rbgLookupPlaneCode[0]:static_cast<float>(ktaof & 7u) * switchSize * 65536.0f,
            (ktctl & 1u) ? 1.0f : 0.0f, switchSize,
            rpmd == 2u ? (coefficientEnableBit == 1u ? 1.0f : 2.0f) : 0.0f
        };
        if(g_vdp2Rbg0SwitchCoefficientParam)
            sceGxmSetUniformDataF(rbgUniforms, g_vdp2Rbg0SwitchCoefficientParam,
                0, 4, rbg.coefficientA);
        sceGxmSetUniformDataF(rbgUniforms, g_vdp2Rbg0SwitchInfoParam,
            0, 4, switchInfo);

        const float bSize = (ktctl & 0x200u) ? 2.0f : 4.0f;
        bool bShared = true;
        for (unsigned i = 1; i < 16u; ++i)
            bShared = bShared && rbg.planesB[i] == rbg.planesB[0];
        const float bInfo[4] = {
            g_rbgRowsBound?g_rbgLookupPlaneCode[1]:static_cast<float>((ktaof >> 8u) & 7u) * bSize * 65536.0f,
            (ktctl & 0x100u) ? 1.0f : 0.0f, bSize, bShared ? 1.0f : 0.0f
        };
        float bFormat[4];
        makeFormat(rbg.parameterFormat[1], bFormat);
        const float* bValues[9] = {
            g_rbgDecodedBound?g_rbgDecodedPlanesB:rbg.planesB,
            g_rbgDecodedBound?g_rbgDecodedPlanesB+4:rbg.planesB+4,
            g_rbgDecodedBound?g_rbgDecodedPlanesB+8:rbg.planesB+8,
            g_rbgDecodedBound?g_rbgDecodedPlanesB+12:rbg.planesB+12,
            rbg.transformB, rbg.transformB + 4, rbg.coefficientB, bInfo, bFormat
        };
        for (unsigned i = 0; i < 9u; ++i)
            if(g_vdp2Rbg0BParam[i]) sceGxmSetUniformDataF(rbgUniforms, g_vdp2Rbg0BParam[i],
                0, 4, bValues[i]);

        if (sceGxmSetVertexStream(
                g_probeContext, 0, vertices) < 0)
            return false;

        return sceGxmDraw(
            g_probeContext,
            SCE_GXM_PRIMITIVE_TRIANGLES,
            SCE_GXM_INDEX_FORMAT_U16,
            indices,
            indexCount) >= 0;
    };

    unsigned int parameterAIndexCount = 6u;
    const azel::DebugTextureVertex* parameterAVertices = vertices;
    const std::uint16_t* parameterAIndices = indices;
    unsigned int parameterBIndexCount = 6u;
    const azel::DebugTextureVertex* parameterBVertices = vertices;
    const std::uint16_t* parameterBIndices = indices;

    if (rpmd == 3u) {
        lagi::RbgWindowRectCoalescer rectangles;
        bool overflow = false;
        const bool covered = lagi::emitRbgWindowSpans(rbg.ctrl,
            static_cast<const unsigned char*>(rawTextureData),
            [&](unsigned parameter, int y, int x0, int x1) {
                const auto rectangle=rectangles.add(parameter,y,x0,x1);
                if (!rectangle.valid) {
                    overflow = true;
                    return;
                }
                // Separate A/B ranges remain immutable until both GPU draws
                // finish. No rewriting geometry already submitted for B.
                const unsigned quad = parameter * lagi::RbgWindowMaxSpans + rectangle.quad;
                const unsigned base = quad * 4u;
                const float v1 = static_cast<float>(y + 1) / 224.0f;
                const float py1 = 1.0f - 2.0f * v1;
                if(!rectangle.fresh) {
                    for(unsigned corner:{2u,3u}) {
                        g_vdp2WindowVertices[base+corner].y=py1;
                        g_vdp2WindowVertices[base+corner].v=v1;
                    }
                    return;
                }
                const float u0 = static_cast<float>(x0) / 352.0f;
                const float u1 = static_cast<float>(x1 + 1) / 352.0f;
                const float v0 = static_cast<float>(y) / 224.0f;
                const float px0 = -xExtent + 2.0f * xExtent * u0;
                const float px1 = -xExtent + 2.0f * xExtent * u1;
                const float py0 = 1.0f - 2.0f * v0;
                g_vdp2WindowVertices[base + 0] = {px0,py0,0.5f,u0,v0};
                g_vdp2WindowVertices[base + 1] = {px1,py0,0.5f,u1,v0};
                g_vdp2WindowVertices[base + 2] = {px0,py1,0.5f,u0,v1};
                g_vdp2WindowVertices[base + 3] = {px1,py1,0.5f,u1,v1};
                const unsigned ii = quad * 6u;
                for (unsigned i = 0; i < 6; ++i) {
                    constexpr unsigned order[6] = {0,1,2,2,1,3};
                    g_vdp2WindowIndices[ii + i] = static_cast<std::uint16_t>(base + order[i]);
                }
            });
        if (!covered || overflow) return false;
        parameterAVertices = parameterBVertices = g_vdp2WindowVertices;
        parameterAIndices = g_vdp2WindowIndices;
        parameterBIndices = g_vdp2WindowIndices + lagi::RbgWindowMaxSpans * 6u;
        parameterAIndexCount = rectangles.count(0) * 6u;
        parameterBIndexCount = rectangles.count(1) * 6u;
        static bool loggedCoverage = false;
        if (frontend && !loggedCoverage) {
            logging::writef("[RBG0WindowCoverage] complementary=1 aSpans=%u bSpans=%u nativePixels=78848 coalesced=1\n",
                rectangles.count(0),rectangles.count(1));
            loggedCoverage = true;
        }
    }
    if ((rpmd == 1u || rpmd == 3u) && parameterBIndexCount) {
        rbgSubmitted = submitRbgParameter(
            rbg.planesB, rbg.transformB, rbg.coefficientB,
            0x100u, 0x200u, 8u,
            parameterBVertices, parameterBIndices, parameterBIndexCount);
    }

    if (rbgSubmitted && rpmd != 1u &&
        parameterAIndexCount != 0u) {
        rbgSubmitted = submitRbgParameter(
            rbg.planesA,
            rbg.transformA,
            rbg.coefficientA,
            0x1u, 0x2u, 0u,
            parameterAVertices,
            parameterAIndices,
            parameterAIndexCount);
    }

    // RBG0 color offset is CLOFEN bit 4 on Saturn. D5 currently
    // reports CLOFEN=0x20, which is BACK, so do not incorrectly
    // tint the rotation plane when only the back screen is selected.
    if (rbgSubmitted) {
        constexpr unsigned int kRbg0Bit = 0x10u;
        if(nativeOffset) {
            drawColorOffsetPass(g_colorOffsetAddFragmentProgram,
                std::max(nativeOffset[0],0),std::max(nativeOffset[1],0),std::max(nativeOffset[2],0));
            drawColorOffsetPass(g_colorOffsetSubtractFragmentProgram,
                std::max(-nativeOffset[0],0),std::max(-nativeOffset[1],0),std::max(-nativeOffset[2],0));
        } else if (!frontend || !frontendHasSharedColorOffset())
            drawAzelColorOffsetForLayer(kRbg0Bit, true);
        // Color-offset passes use colored vertices; restore the texture vertex
        // program before the caller submits its next VDP2 layer.
        sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
        void* vertexUniforms = nullptr;
        if (sceGxmReserveVertexDefaultUniformBuffer(g_probeContext, &vertexUniforms) >= 0 &&
            vertexUniforms) {
            const ViewerMat4 identity = viewerIdentity();
            sceGxmSetUniformDataF(vertexUniforms, g_textureWvpParam, 0, 16, identity.m);
        }

    }

    return rbgSubmitted;
}

#include "neptune_rbg_decoded_pages.inc"
#include "neptune_rbg_coefficient_rows.inc"

static bool prepareSceneVdp2Background()
{
    g_rbgDecodedPagesReady=false;
    g_rbgCoefficientRowsReady=false;
    if (!g_sceneRbg0Enabled && !g_sceneNbg0.enabled)
        return true;
    if (!g_sceneVdp2GpuRaw) {
        g_sceneVdp2GpuRawInitialized = false;
        // The RBG shader makes dependent VRAM/CRAM reads per output pixel.
        // Keep the unchanged raw image in GPU-local memory, not system RAM.
        g_sceneVdp2GpuRaw = probeCdramAlloc(kRawVdp2Bytes,
            SCE_GXM_MEMORY_ATTRIB_READ, &g_sceneVdp2RawUid);
        const bool rawInCdram=g_sceneVdp2GpuRaw!=nullptr;
        if(!g_sceneVdp2GpuRaw)
            g_sceneVdp2GpuRaw=probeGpuAlloc(kRawVdp2Bytes,
                SCE_GXM_MEMORY_ATTRIB_READ,&g_sceneVdp2RawUid);
        logging::writef("[RBG0Memory] cdram=%u payloadBytes=%u\n",
            rawInCdram?1u:0u,kRawVdp2Bytes);
        g_sceneVdp2Vertices = static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(4u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ, &g_sceneVdp2VertexUid));
        g_sceneVdp2Indices = static_cast<std::uint16_t*>(
            probeGpuAlloc(6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ, &g_sceneVdp2IndexUid));
        const auto discard = [] {
            freeMovieMappedBlock(g_sceneVdp2RawUid, g_sceneVdp2GpuRaw);
            g_sceneVdp2ByteTextureValid=false;
            g_sceneVdp2GpuRawInitialized = false;
            void* vertices = g_sceneVdp2Vertices;
            freeMovieMappedBlock(g_sceneVdp2VertexUid, vertices);
            g_sceneVdp2Vertices = nullptr;
            void* indices = g_sceneVdp2Indices;
            freeMovieMappedBlock(g_sceneVdp2IndexUid, indices);
            g_sceneVdp2Indices = nullptr;
        };
        if (!g_sceneVdp2GpuRaw || !g_sceneVdp2Vertices || !g_sceneVdp2Indices) {
            discard();
            return false;
        }
        if (sceGxmTextureInitLinear(&g_sceneVdp2Texture, g_sceneVdp2GpuRaw,
                SCE_GXM_TEXTURE_FORMAT_A8B8G8R8, 512u, 258u, 0) < 0) {
            discard();
            return false;
        }
        sceGxmTextureSetMinFilter(&g_sceneVdp2Texture, SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMagFilter(&g_sceneVdp2Texture, SCE_GXM_TEXTURE_FILTER_POINT);
        // Alias the identical upload: each 512-RGBA row is 2048 byte texels.
        // A failed descriptor leaves the generic packed shader available.
        g_sceneVdp2ByteTextureValid=sceGxmTextureInitLinear(
            &g_sceneVdp2ByteTexture,g_sceneVdp2GpuRaw,
            SCE_GXM_TEXTURE_FORMAT_U8_RRRR,2048u,258u,0)>=0;
        if(g_sceneVdp2ByteTextureValid) {
            sceGxmTextureSetMinFilter(&g_sceneVdp2ByteTexture,SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetMagFilter(&g_sceneVdp2ByteTexture,SCE_GXM_TEXTURE_FILTER_POINT);
        }
        logging::writef("[RBG0ByteView] available=%u sharedUpload=1\n",g_sceneVdp2ByteTextureValid?1u:0u);
        const azel::DebugTextureVertex vertices[4] = {
            {-1,1,0.5f,0,0}, {1,1,0.5f,1,0},
            {-1,-1,0.5f,0,1}, {1,-1,0.5f,1,1}
        };
        const std::uint16_t indices[6] = {0,1,2,2,1,3};
        std::memcpy(g_sceneVdp2Vertices, vertices, sizeof(vertices));
        std::memcpy(g_sceneVdp2Indices, indices, sizeof(indices));
        logging::writef("[NeptuneVDP2] native shared RBG0 GPU background enabled\n");
    }
    if ((static_cast<unsigned>(g_sceneRbg0.ctrl[0]) & 3u) == 3u &&
        (!g_vdp2WindowVertices || !g_vdp2WindowIndices)) {
        void* oldVertices = g_vdp2WindowVertices;
        freeMovieMappedBlock(g_vdp2WindowVertexUid, oldVertices);
        void* oldIndices = g_vdp2WindowIndices;
        freeMovieMappedBlock(g_vdp2WindowIndexUid, oldIndices);
        g_vdp2WindowVertices = static_cast<azel::DebugTextureVertex*>(
            probeGpuAlloc(lagi::RbgWindowMaxSpans * 2u * 4u * sizeof(azel::DebugTextureVertex),
                SCE_GXM_MEMORY_ATTRIB_READ, &g_vdp2WindowVertexUid));
        g_vdp2WindowIndices = static_cast<std::uint16_t*>(
            probeGpuAlloc(lagi::RbgWindowMaxSpans * 2u * 6u * sizeof(std::uint16_t),
                SCE_GXM_MEMORY_ATTRIB_READ, &g_vdp2WindowIndexUid));
        if (!g_vdp2WindowVertices || !g_vdp2WindowIndices) return false;
    }
    // Update changed VRAM/CRAM spans only. RBG0's shader still runs each
    // frame so dynamic rotation, line windows and coefficient-table state are
    // never frozen by this optimization.
    g_profileRbgRawUpdatedBytes = 0u;
    auto* gpu = static_cast<unsigned char*>(g_sceneVdp2GpuRaw);
    for (unsigned int block = 0u; block < kSceneVdp2BlockCount; ++block) {
        const std::size_t offset =
            static_cast<std::size_t>(block) * kSceneVdp2BlockBytes;
        const std::size_t bytes = std::min<std::size_t>(
            kSceneVdp2BlockBytes, kRawVdp2Bytes - offset);
        if (!g_sceneVdp2GpuRawInitialized ||
            g_uploadedSceneVdp2BlockGenerations[block] !=
                g_sceneVdp2BlockGenerations[block]) {
            std::memcpy(gpu + offset, g_sceneVdp2Raw + offset, bytes);
            g_uploadedSceneVdp2BlockGenerations[block] =
                g_sceneVdp2BlockGenerations[block];
            g_profileRbgRawUpdatedBytes += static_cast<unsigned int>(bytes);
        }
    }
    g_sceneVdp2GpuRawInitialized = true;
    if(g_sceneRbg0Enabled) {
        g_rbgDecodedPagesReady=prepareRbgDecodedPages();
        g_rbgCoefficientRowsReady=prepareRbgCoefficientRows(
            lagi::rbgProjectionInverseXScale(false,kWidth,kHeight));
    }
    return true;
}

#include "neptune_frontend_nbg.inc"

static bool renderSceneVdp2BackgroundPass(bool frontend = false)
{
#if LAGI_NATIVE_RBG_RESOLVE_REUSE
    // The shared target also receives frontend particles/NBG.
    if(frontend || !g_sceneRbg0Enabled)g_nativeRbgResolveReuse.invalidate();
#endif
    if (!frontend && !g_sceneRbg0Enabled)
        return true;
    if (!(frontend ? g_movieTextureData : g_sceneVdp2GpuRaw) || !g_vdp2Rbg0Available ||
        !g_sceneRbg0RenderTarget || !g_sceneRbg0ColorBuffer)
        return false;

    const int* nativeOffset=nullptr;
#if LAGI_NATIVE_RBG_RESOLVE_REUSE
    // Admit only decoded scanline coefficients. Keep frontend/per-dot
    // coefficient paths live. No change to native resolve dimensions.
    bool eligible=!frontend && g_sceneRbg0Enabled &&
        g_rbgDecodedPagesReady && g_rbgCoefficientRowsReady &&
        !g_rbgCoefficientLookupReady &&
        (unsigned(g_sceneRbg0.ctrl[0])&3u)==2u && !g_gpuPassSample;
    std::array<int,3> offset{};
    if(eligible) {
        // Capture the exact layer offset once for both key and draw.
        const auto enable=g_azelColorOffsetEnable.load(std::memory_order_relaxed);
        if(enable&0x10u) {
            const bool useB=(g_azelColorOffsetSelect.load(std::memory_order_relaxed)&0x10u)!=0u;
            offset={useB?g_azelColorOffsetBRed.load(std::memory_order_relaxed):g_azelColorOffsetARed.load(std::memory_order_relaxed),
                useB?g_azelColorOffsetBGreen.load(std::memory_order_relaxed):g_azelColorOffsetAGreen.load(std::memory_order_relaxed),
                useB?g_azelColorOffsetBBlue.load(std::memory_order_relaxed):g_azelColorOffsetABlue.load(std::memory_order_relaxed)};
            for(auto& v:offset) {
                const unsigned raw=unsigned(v)&0x1ffu;
                v=std::clamp((raw&0x100u)?int(raw)-0x200:int(raw),-255,255);
            }
        }
        // Nonzero layer offsets retain the original path. Its auxiliary
        // draw helper has no success return, so cannot certify a store.
        eligible=offset==std::array<int,3>{};
        if(eligible)nativeOffset=offset.data();
    }
    static unsigned reuseSamples=0,reuseHits=0,reuseMisses=0;
    const bool hit=eligible && g_profileRbgRawUpdatedBytes==0 &&
        g_nativeRbgResolveReuse.matches(g_sceneRbg0,g_sceneVdp2BlockGenerations,offset);
    if(eligible) {
        reuseHits+=unsigned(hit);reuseMisses+=unsigned(!hit);
        if(++reuseSamples%120u==0u) {
            logging::writef("[NativeRbgResolveReuse] scene=%u hits=%u misses=%u rawUpdated=%u\n",
                unsigned(g_sceneGameMode),reuseHits,reuseMisses,g_profileRbgRawUpdatedBytes);
            reuseHits=reuseMisses=0;
        }
    }
    if(hit)return true;
    g_nativeRbgResolveReuse.invalidate();
#endif

    std::memset(
        g_sceneRbg0ColorBuffer, 0,
        kSceneRbg0Pitch * kSceneRbg0Height * sizeof(std::uint32_t));
    g_overlayVertexSlot = 0;
    const int beginResult = sceGxmBeginScene(
        g_probeContext, 0, g_sceneRbg0RenderTarget,
        nullptr, nullptr, nullptr,
        &g_sceneRbg0ColorSurface, nullptr);
    if (beginResult < 0) {
        logging::writef(
            "[NeptuneVDP2] FAIL RBG0 resolve begin=0x%08X\n",
            static_cast<unsigned int>(beginResult));
        return false;
    }

    sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetFrontDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetFrontPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetDefaultRegionClipAndViewport(
        g_probeContext,
        static_cast<int>(kSceneRbg0Width) - 1,
        static_cast<int>(kSceneRbg0Height) - 1);
    void* uniforms = nullptr;
    // D5 disables RBG0 before its final sprite/fade sequence. Its VRAM may
    // then be reused: a disabled native plane must not decode those bytes.
    const bool rbgEnabled=!frontend || g_movieRbg0.enabled;
    bool submitted = !rbgEnabled;
    if (rbgEnabled && sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniforms) >= 0 && uniforms) {
        const ViewerMat4 identity = viewerIdentity();
        sceGxmSetUniformDataF(
            uniforms, g_textureWvpParam, 0, 16, identity.m);
        sceGxmSetFragmentTexture(
            g_probeContext, 0, frontend ? &g_movieTexture : &g_sceneVdp2Texture);
        submitted = drawVdp2Rbg0Gpu(
            frontend ? g_movieRbg0 : g_sceneRbg0,
            frontend ? g_movieTextureData : g_sceneVdp2Raw,
            frontend ? g_movieVertices + 4 : g_sceneVdp2Vertices,
            frontend ? g_movieIndices : g_sceneVdp2Indices, 1.0f, frontend,nativeOffset);
    }
    if(submitted && frontend) {
        // Native projected particles sit between RBG and the NBG keyboard.
        // Slots remain distinct from the later display-space cursor pass.
        drawPublishedVdp1Ui(Vdp1UiPass::FrontendProjected,&g_frontendSpriteSlot,true);
    }
    if(submitted && frontend)submitted=drawFrontendNbgNative();
    const auto endResult=sceGxmEndScene(g_probeContext, nullptr, nullptr);
#if LAGI_NATIVE_RBG_RESOLVE_REUSE
    if(submitted && endResult>=0 && eligible && g_rbgRowsBound)
        g_nativeRbgResolveReuse.stage(g_sceneRbg0,g_sceneVdp2BlockGenerations,offset);
#endif
    return submitted && endResult>=0;
}

static bool useFieldBackScreen()
{
    return g_sceneGameMode == 3u && g_sceneRbg0Enabled &&
        (static_cast<unsigned>(g_sceneRbg0.ctrl[0]) & 3u) == 2u &&
        g_sceneNbg0OverProgram && g_rgbaPresentInfo;
}

static void drawSceneVdp2Background()
{
    if (!g_sceneRbg0Enabled || !g_sceneRbg0ColorBuffer)
        return;
    sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
    // When NBG0 is the lower Saturn priority, it has already been drawn
    // beneath RBG0. Preserve it through transparent RBG0 dots: the
    // normal opaque texture program would overwrite them with black.
    // The existing RGBA over program accepts the resolved binary-alpha
    // RBG0 surface and leaves opaque RBG0 pixels completely unchanged.
    const bool backgroundOverNbg0 =
        g_sceneNbg0.enabled && g_sceneNbg0.behindWorld &&
        !g_sceneNbg0.additive && g_sceneNbg0Pixels &&
        g_sceneNbg0OverProgram && g_rgbaPresentInfo;
    sceGxmSetFragmentProgram(g_probeContext,
        (backgroundOverNbg0 || useFieldBackScreen()) ? g_sceneNbg0OverProgram : g_textureFragmentProgram);
    if (backgroundOverNbg0 || useFieldBackScreen()) {
        void* fragmentUniforms = nullptr;
        if (sceGxmReserveFragmentDefaultUniformBuffer(
                g_probeContext, &fragmentUniforms) < 0 || !fragmentUniforms)
            return;
        const float presentInfo[4] = {1.0f,0.0f,0.0f,0.0f};
        sceGxmSetUniformDataF(fragmentUniforms,
            g_rgbaPresentInfo,0,4,presentInfo);
        static unsigned backgroundUnderlayReports=0;
        if(backgroundUnderlayReports++<4u)
            logging::writef("[RBG0NBG0Underlay] blend=alpha-over NBG0=%u RBG0=%u priorityNBG0=%u priorityRBG0=%u\n",
                unsigned(g_sceneNbg0.enabled),unsigned(g_sceneRbg0Enabled),
                unsigned(g_sceneNbg0.gpu[7][2]),unsigned(g_spriteColor.prir&7u));
    }
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetFrontDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetFrontPolygonMode(
        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(
        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetViewport(g_probeContext, viewerRenderWidth() * 0.5f,
        viewerRenderWidth() * 0.5f, viewerRenderHeight() * 0.5f,
        -viewerRenderHeight() * 0.5f, 0.5f, 0.5f);
    void* uniforms = nullptr;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniforms) < 0 || !uniforms)
        return;
    const ViewerMat4 identity = viewerIdentity();
    sceGxmSetUniformDataF(
        uniforms, g_textureWvpParam, 0, 16, identity.m);
    sceGxmSetFragmentTexture(
        g_probeContext, 0, &g_sceneRbg0ResolvedTexture);
    if (sceGxmSetVertexStream(
            g_probeContext, 0, g_sceneVdp2Vertices) >= 0) {
        sceGxmDraw(
            g_probeContext,
            SCE_GXM_PRIMITIVE_TRIANGLES,
            SCE_GXM_INDEX_FORMAT_U16,
            g_sceneVdp2Indices,
            6u);
    }
}

#include "neptune_sprite_composite.inc"
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
#include "neptune_gpu_lighting.inc"
#if LAGI_NATIVE_GPU_LIGHTING_AB
#include "neptune_lighting_trial.inc"
#endif
#endif
#if LAGI_VDP1_RETAIN_COLOR_PROBE
#include "neptune_vdp1_retain_color_probe.inc"
#endif
#include "neptune_scene_nbg0.inc"

static bool renderMovieFrame()
{
    const std::uint64_t frameStartUs =
        sceKernelGetProcessTimeWide();
    MovieFrameGuard guard;
    if (!guard)
        return false;

    if (!g_movieFrameVisible || !g_movieTextureData ||
        !g_movieVertices || !g_movieIndices ||
        !g_probeContext || !g_movieRenderTarget ||
        !g_textureVertexProgram || !g_movieTextureFragmentProgram ||
        !g_textureWvpParam)
        return false;
    if (g_movieUsesCinepakPayload &&
        (!g_cinepakFragmentProgram || !g_cinepakMovieInfoParam))
        return false;
    if (!g_movieUsesVdp2Title && !g_cinepakPresentationRenderTarget)
        return false;
    if (g_movieUsesVdp2Title &&
        (!g_vdp2NbgFragmentProgram || !g_vdp2InfoParam))
        return false;

    // Azel switches the title to HRESO=3 with double-density interlace.
    // Render that frontend directly at full Vita resolution. The existing
    // 4:3 quad and text layer preserve aspect; retain the source filter
    // and title-specific two-scanout cadence.
    const bool highResolutionFrontend =
        g_movieUsesVdp2Title &&
        (g_movieVdp2Tvmd & 0x00C7u) == 0x00C3u;
    static int lastFrontendDisplayMode = -1;
    const int frontendDisplayMode = highResolutionFrontend ? 1 : 0;
    if (g_movieUsesVdp2Title &&
        frontendDisplayMode != lastFrontendDisplayMode) {
        logging::writef(
            "[VDP2Display] TVMD=%04X framebuffer=%s\n",
            g_movieVdp2Tvmd & 0xFFFFu,
            highResolutionFrontend ? "960x544" :
                 (g_halfResolution ? "480x272" : "960x544"));
        lastFrontendDisplayMode = frontendDisplayMode;
    }
    const bool cinepakPresentation = !g_movieUsesVdp2Title;
    const int pitch = cinepakPresentation ? kCinepakOutputWidth :
        (highResolutionFrontend ? kGxmPitch : viewerRenderPitch());
    const int movieOutputWidth =
        cinepakPresentation ? kCinepakOutputWidth :
        (highResolutionFrontend ? kWidth : viewerRenderWidth());
    const int movieOutputHeight =
        cinepakPresentation ? kCinepakOutputHeight :
        (highResolutionFrontend ? kHeight : viewerRenderHeight());
    std::uint32_t* const colorBuffer =
        g_gxmDrawBuffer == 0 ? g_probeColorBuffer : g_probeColorBuffer2;
    SceGxmColorSurface* const colorSurface =
        g_gxmDrawBuffer == 0
            ? (cinepakPresentation ? &g_cinepakPresentationColorSurface : highResolutionFrontend
                ? &g_frontendHighColorSurface
                : &g_movieColorSurface)
            : (cinepakPresentation ? &g_cinepakPresentationColorSurface2 : highResolutionFrontend
                ? &g_frontendHighColorSurface2
                : &g_movieColorSurface2);
    SceGxmRenderTarget* const activeRenderTarget =
        cinepakPresentation ? g_cinepakPresentationRenderTarget : highResolutionFrontend
            ? g_frontendHighRenderTarget
            : g_movieRenderTarget;
    SceGxmSyncObject* const syncObject =
        g_gxmDrawBuffer == 0 ? g_probeSync : g_probeSync2;

    if (g_movieUsesCinepakPayload && !renderCinepakResolvePass())
        return true;

    // RBG's native output domain is 352x224. Resolve each native pixel once,
    // then composite native NBG before scaling. Text/cursors remain separate.
    const bool frontendRbg = g_movieUsesVdp2Title && g_movieVdp2Info[0] >= 0.5f;
    g_frontendSpriteSlot=0;
    g_frontendRbgDecodedReady=false;
    if(frontendRbg && g_movieRbg0.enabled && g_frontendVdp2RawInitialized)
        g_frontendRbgDecodedReady=prepareRbgDecodedPagesFor(g_movieRbg0,
            g_frontendVdp2RawShadow,g_frontendVdp2Generations,true);
    if (frontendRbg && !renderSceneVdp2BackgroundPass(true))
        return true;
    static bool loggedFrontendRbgResolve = false;
    if (frontendRbg && !loggedFrontendRbgResolve) {
        logging::writef("[FrontendRbgResolve] native=352x224 liveRotation=1 liveWindows=1 nbgNative=1\n");
        loggedFrontendRbgResolve = true;
    }

    std::memset(
        colorBuffer,
        0,
        static_cast<std::size_t>(pitch) * movieOutputHeight *
            sizeof(std::uint32_t));

    g_overlayVertexSlot = 0;
    const int beginResult = sceGxmBeginScene(
        g_probeContext,
        0,
        activeRenderTarget,
        nullptr,
        nullptr,
        syncObject,
        colorSurface,
        nullptr);
    if (beginResult < 0) {
        logging::writef(
            "[MovieRender] FAIL sceGxmBeginScene=0x%08X\n",
            static_cast<unsigned int>(beginResult));
        return true;
    }

    sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetDefaultRegionClipAndViewport(
        g_probeContext, movieOutputWidth - 1, movieOutputHeight - 1);
    sceGxmSetFrontDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(
        g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetFrontPolygonMode(
        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(
        g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);

    void* uniformBuffer = nullptr;
    if(frontendRbg) {
        const unsigned c=g_movieRbg0.backColor;
        drawColorOffsetPass(g_colorOffsetAddFragmentProgram,
            (c&31)*255/31,((c>>5)&31)*255/31,((c>>10)&31)*255/31);
        if(!frontendHasSharedColorOffset())
            drawAzelColorOffsetForLayer(0x20u,true);
        sceGxmSetVertexProgram(g_probeContext,g_textureVertexProgram);
    }
    bool submitted = false;
    if (sceGxmReserveVertexDefaultUniformBuffer(
            g_probeContext, &uniformBuffer) >= 0 && uniformBuffer) {
        const float identity[16] = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f,
        };
        sceGxmSetUniformDataF(
            uniformBuffer, g_textureWvpParam, 0, 16, identity);
        // Cinepak's second pass samples the reconstructed RGBA frame;
        // other movie/front-end paths continue sampling their normal texture.
        sceGxmSetFragmentTexture(
            g_probeContext,
            0,
            g_movieUsesCinepakPayload
                ? &g_cinepakResolveTexture
                : &g_movieTexture);

        const bool streamReady =
            sceGxmSetVertexStream(
                g_probeContext, 0, g_movieVertices) >= 0;

        if (streamReady && g_movieUsesVdp2Title &&
            g_movieVdp2Info[0] < 0.5f && g_titleDecodedValid) {
            sceGxmSetFragmentTexture(
                g_probeContext, 0, &g_titleDecodedTexture);
            sceGxmSetFragmentProgram(g_probeContext,g_movieTextureFragmentProgram);
            if (kStochastic) {
                setStochastic(kTitleDecodedWidth, kTitleDecodedHeight);
                sceGxmTextureSetMinFilter(
                    &g_titleDecodedTexture, SCE_GXM_TEXTURE_FILTER_POINT);
                sceGxmTextureSetMagFilter(
                    &g_titleDecodedTexture, SCE_GXM_TEXTURE_FILTER_POINT);
            }
            submitted = sceGxmDraw(
                g_probeContext,
                SCE_GXM_PRIMITIVE_TRIANGLES,
                SCE_GXM_INDEX_FORMAT_U16,
                g_movieIndices,
                6) >= 0;
        } else if (streamReady && g_movieUsesVdp2Title && g_movieVdp2Info[0] < 0.5f) {
            // Preserve the raw title fallback while Azel is still setting up
            // its high-resolution mode and decoded TITLEE is not ready yet.
            sceGxmSetFragmentTexture(g_probeContext,0,&g_movieTexture);
            sceGxmSetFragmentProgram(g_probeContext,g_vdp2NbgFragmentProgram);
            void* titleUniforms=nullptr;
            if(sceGxmReserveFragmentDefaultUniformBuffer(g_probeContext,&titleUniforms)>=0 && titleUniforms) {
                sceGxmSetUniformDataF(titleUniforms,g_vdp2InfoParam,0,4,g_movieVdp2Info);
                submitted=sceGxmDraw(g_probeContext,SCE_GXM_PRIMITIVE_TRIANGLES,
                    SCE_GXM_INDEX_FORMAT_U16,g_movieIndices,6u)>=0;
            }
        } else if (streamReady && g_movieUsesVdp2Title) {
            // Live RBG + NBG were decoded/composited at native size.
            bool rbgSubmitted = true;
            if (g_movieVdp2Info[0] >= 0.5f && g_vdp2Rbg0Available &&
                g_vdp2Rbg0FragmentProgram && g_vdp2Rbg0InfoParam) {
                sceGxmSetFragmentTexture(g_probeContext, 0, &g_sceneRbg0ResolvedTexture);
                sceGxmSetFragmentProgram(g_probeContext, g_movieTextureFragmentProgram);
                if (kStochastic) setStochastic(kSceneRbg0Width, kSceneRbg0Height);
                rbgSubmitted = sceGxmDraw(g_probeContext,
                    SCE_GXM_PRIMITIVE_TRIANGLES, SCE_GXM_INDEX_FORMAT_U16,
                    g_movieIndices, 6u) >= 0;
            }

            submitted = rbgSubmitted;
        } else if (streamReady) {
            // Cinepak has already been reconstructed to a conventional RGBA
            // source-resolution texture above. Apply the same screen-space
            // one-tap dither used by the other scaled presentation assets.
            sceGxmSetFragmentProgram(
                g_probeContext, g_movieTextureFragmentProgram);
            if (kStochastic) {
                setStochastic(g_movieWidth, g_movieHeight);
                SceGxmTexture* sourceTexture = g_movieUsesCinepakPayload
                    ? &g_cinepakResolveTexture : &g_movieTexture;
                sceGxmTextureSetMinFilter(
                    sourceTexture, SCE_GXM_TEXTURE_FILTER_POINT);
                sceGxmTextureSetMagFilter(
                    sourceTexture, SCE_GXM_TEXTURE_FILTER_POINT);
            }
            submitted = sceGxmDraw(
                g_probeContext,
                SCE_GXM_PRIMITIVE_TRIANGLES,
                SCE_GXM_INDEX_FORMAT_U16,
                g_movieIndices,
                6) >= 0;
        }
    }

    // Movie matte is above video and below text. Front-end text is decoded
    // from Azel's NBG1/NBG3 VRAM/CRAM snapshot
    // into an ordinary RGBA texture. Draw it after the VDP2 backgrounds and
    // use the same screen-space dither as the other scaled presentation art.
    // VDP1 selectors/arrows remain above the text layer.
    if (submitted && !g_movieUsesVdp2Title)
        drawAzelVdp2CinematicBarsGpu();

    // Native NBG1 contains the authored dialogue/choice window tiles. The
    // glyph-only pass below cannot supply its backing or border graphics.
    if (submitted && frontendRbg && (g_movieRbg0.layerEnable&2u))
        drawAzelVdp2Nbg1Gpu();
    if (submitted)
        drawAzelVdp2TextLayerGpu(movieOutputWidth, movieOutputHeight);

    if (submitted && g_movieUsesVdp2Title && g_movieVdp2Info[0] >= 0.5f)
        drawPublishedVdp1Ui(Vdp1UiPass::FrontendOverlay,&g_frontendSpriteSlot);
        drawMenuCanvasMask();

    if (submitted) {
        const bool d5FrontEnd =
            g_movieUsesVdp2Title && g_movieVdp2Info[0] >= 0.5f;

        // D5 already received its hardware-accurate RBG0-only color offset
        // between the RBG0 and NBG passes above. Title and Cinepak/movie
        // surfaces instead represent the already-composited Saturn frontend,
        // so their Azel transition is a fullscreen compatibility pass.
        if (d5FrontEnd && frontendHasSharedColorOffset())
            drawAzelColorOffsetForLayer(0x40u,true);
        else if (!d5FrontEnd)
            drawAzelFrontendFadeOffset();
    }

    const std::uint64_t gpuWaitStartUs =
        sceKernelGetProcessTimeWide();
    sceGxmEndScene(g_probeContext, nullptr, nullptr);
    sceGxmFinish(g_probeContext);
    const unsigned int gpuWaitUs =
        static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - gpuWaitStartUs);
    const unsigned int frameRenderUs =
        static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - frameStartUs);

    static unsigned int frontendPerfFrames = 0u;
    if (g_movieUsesVdp2Title &&
        ((frontendPerfFrames++ % 60u) == 0u)) {
        logging::writef(
            "[VDP2Perf] fb=%ux%u frame=%uus gpuWait=%uus layout=%u nbg=%u\n",
            static_cast<unsigned int>(movieOutputWidth),
            static_cast<unsigned int>(movieOutputHeight),
            frameRenderUs,
            gpuWaitUs,
            static_cast<unsigned int>(g_movieVdp2Info[0]),
            frontendRbg && g_movieVdp2Info[3]>=0.5f ? 1u : 0u);
    }

    if (!submitted) {
        logging::writef("[MovieRender] FAIL movie draw submission\n");
        return true;
    }

    if (!g_movieRenderLogged) {
        if (!g_movieUsesVdp2Title) {
            logging::writef(
                "[MoviePresentation] scanout=640x368 pitch=640 scale=2x overlays=matte,text snapshot=%u\n",
                static_cast<unsigned int>(g_vdp2TextValid));
        }
        logging::writef(
            "[MovieRender] first GXM frame submitted %ux%u output=%dx%d backend=%s msaa=OFF\n",
            g_movieWidth, g_movieHeight,
            movieOutputWidth, movieOutputHeight,
            g_movieUsesVdp2Title
                ? (g_movieVdp2Info[0] < 0.5f && g_titleDecodedValid
                    ? (highResolutionFrontend
                        ? "SGX-RGBA-TITLE-960X544"
                        : "SGX-RGBA-TITLE")
                    : "SGX-VDP2")
                : (g_movieUsesCinepakPayload
                    ? (kStochastic ? "SGX-Cinepak-Dither" : "SGX-Cinepak-Linear")
                    : "RGBA"));
        g_movieRenderLogged = true;
    }

    SceDisplayFrameBuf frameBuffer{};
    frameBuffer.size = sizeof(frameBuffer);
    frameBuffer.base = colorBuffer;
    frameBuffer.pitch = pitch;
    frameBuffer.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    frameBuffer.width = movieOutputWidth;
    frameBuffer.height = movieOutputHeight;

    int displayResult = 0;
    if (!highResolutionFrontend) {
        waitFor30HzPresentSlot();
        displayResult = sceDisplaySetFrameBuf(
            &frameBuffer, SCE_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
        markPresented();
    } else {
        // Saturn's high-resolution title advances its animation state at the
        // lower cadence even though the display is scanned more frequently.
        // Hold each published Azel title state for two scanouts before
        // returning the render slot, independently of output resolution.
        // Re-queueing the same completed buffer gives two display presents
        // without advancing the game/task graph twice.
        displayResult = sceDisplaySetFrameBuf(
            &frameBuffer, SCE_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
        sceDisplaySetFrameBuf(
            &frameBuffer, SCE_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
        markPresented();
    }
    static int lastMovieScanoutWidth = 0;
    static int lastMovieScanoutHeight = 0;
    if (displayResult < 0 || lastMovieScanoutWidth != movieOutputWidth ||
        lastMovieScanoutHeight != movieOutputHeight) {
        SceDisplayFrameBuf observed{};
        observed.size = sizeof(observed);
        const int queryResult = sceDisplayGetFrameBuf(
            &observed, SCE_DISPLAY_SETBUF_IMMEDIATE);
        logging::writef(
            "[MovieScanout] requested=%dx%d pitch=%d set=0x%08X get=0x%08X actual=%ux%u pitch=%u\n",
            movieOutputWidth, movieOutputHeight, pitch,
            static_cast<unsigned int>(displayResult), static_cast<unsigned int>(queryResult),
            observed.width, observed.height, observed.pitch);
        if (displayResult >= 0) {
            lastMovieScanoutWidth = movieOutputWidth;
            lastMovieScanoutHeight = movieOutputHeight;
        }
    }
    recordFlightPresentation(false, 0u);
    g_gxmDrawBuffer ^= 1;
    return true;
}

static void renderBasicWingViewer()
{
    NeptuneVdp1FrameScope vdp1Frame;
#if LAGI_BATTLE_VFX_TRACE
    // Three buckets: ordinary, texture-replayed, and directly retained frames.
    // No new GPU waits/readbacks; report only after the existing display wait.
    struct BattleVfxBucket {
        unsigned frames=0,intervals=0,late=0,maxVblanks=0,maxRender=0,clearSkipped=0;
        std::uint64_t render=0,finish=0,clear=0,replaySubmit=0,intervalUs=0;
    };
    struct BattleVfxWindow {
        bool valid=false,viewValid=false;
        unsigned previousPath=0;
        std::uint64_t epoch=0,lastFrame=0,lastUs=0;
        unsigned lastVcount=0,frames=0,detailBudget=48,replayDetailBudget=32;
        float view[12]{};
        BattleVfxBucket buckets[3]{};
    };
    static BattleVfxWindow battleVfx;
    g_battleVfxMeasure=g_sceneGameMode==4u;
    g_battleVfxHistoryBeginUs=g_battleVfxClearUs=0;
    g_battleVfxClearSkipped=false;
    unsigned battleVfxReplaySubmitUs=0;
    if(!g_battleVfxMeasure || battleVfx.epoch!=g_sceneVdp1Control.control.epoch) {
        battleVfx={};
        battleVfx.epoch=g_sceneVdp1Control.control.epoch;
    }
#endif
    if (renderMovieFrame()) {
        retireVdp1HistoryExtras();
        return;
    }
    if(!g_sceneVdp1Control.control.epoch)retireVdp1HistoryExtras();

    if (!g_viewerReady || !g_gxmInitialized || !g_probeContext ||
        !g_probeRenderTarget || !g_probeColorBuffer || !g_probeColorBuffer2 ||
        !g_probeVertexProgram || !g_probeFragmentProgram)
        return;

    // Resident VDP1 geometry is scene data, not renderer initialization state.
    // Authentic boot reaches the first native scene with no preloaded debug
    // model, so buildNativeSceneFrame()/prepare_vdp1_model() must be allowed to
    // allocate these buffers on demand.

    static bool loggedSceneRendererEntry = false;
    if (!loggedSceneRendererEntry) {
        logging::writef(
            "[SceneRender] renderer entry viewer=%u gxm=%u context=%u\n",
            g_viewerReady ? 1u : 0u,
            g_gxmInitialized ? 1u : 0u,
            g_probeContext ? 1u : 0u);
        loggedSceneRendererEntry = true;
    }

    const std::uint64_t renderStartUs = sceKernelGetProcessTimeWide();
    g_profileSprites={};
    // No scene build on some menu/transition frames: never report old sync work.
    g_profilePositionSyncUs = 0u;
    g_profilePositionSyncVertices = 0u;
    g_profilePositionSyncLegacyVertices = 0u;
    g_profileMenuBackingDecodeUs = 0u;
    g_profileMenuTextDecodeUs = 0u;
    g_profileMenuSubmitUs = 0u;
    g_profileMenuTransferUs = 0u;
    g_profileBuildUs = 0u;
    g_profileLightingUs = 0u;
    g_profileSubdivShadeReusedQuads = 0u;
    g_profileSubdivShadeWrittenQuads = 0u;
#if LAGI_FIELD_SUBDIV_CACHE && LAGI_FIELD_CACHE_TRACE
    g_fieldSubdivCounters={};
#endif
    g_profileSubmitUs = 0u;
    g_flightSubmissionProfile = {};
    g_profileGouraudPayloadUs = g_profileGouraudIndexUs = g_profileGouraudDrawUs = 0u;
    g_profileGxmWaitUs = 0u;
    g_profileGxmEndSceneUs = 0u;
    g_profileGxmFinishUs = 0u;
    g_profileRbgPrepareUs = 0u;
    g_profileRbgResolveUs = 0u;
    g_profileNbg0ResolveUs = 0u;
    g_profileRbgRawUpdatedBytes = 0u;
    g_liveTownGouraudPrepValid = false;

    // g_viewMode is part of the published game->render frame. The render
    // thread never reads mutable controller state directly.

    const bool nativeSceneContext =
        lagi::native_scene_mode(static_cast<int>(g_sceneGameMode));
    const bool nativeSceneMode =
        nativeSceneContext && (g_nativeSceneViewValid || g_townCameraReady) &&
        !azel_bridge::published_submissions().empty();
    // Native menus pause the gameplay task, so a valid menu frame can have
    // zero world submissions while still carrying VDP2/VDP1 UI commands.
    // Keep the native scene presentation path alive for those UI-only frames.
    const bool nativeMenuFrame =
        g_vdp2TextValid && (g_vdp2MenuId != 0u || g_vdp2SaveLayout);
    const bool roomMode =
        g_staticRoomCpuReady || nativeSceneContext || nativeMenuFrame;
    const bool roomAuthenticCameraMode =
        nativeSceneContext || nativeMenuFrame ||
        (g_staticRoomCpuReady && g_staticRoomCpuMesh.cameraValid);

    // Legacy Basic Wing regression camera state is renderer-owned. Interactive
    // input is intentionally not sampled from this thread.

    const bool roomDiagnosticLitMode =
        g_staticRoomCpuReady &&
        g_staticRoomCpuMesh.lightingValid &&
        g_viewMode == 6;
    const bool liveSceneLighting =
        nativeSceneMode &&
        std::any_of(
            g_liveTownLightStates.begin(),
            g_liveTownLightStates.end(),
            [](const LivePolygonLightState& light) { return light.valid; });
    const bool roomAuthenticLitMode =
        roomAuthenticCameraMode &&
        (liveSceneLighting ||
         (g_staticRoomCpuReady && g_staticRoomCpuMesh.lightingValid)) &&
        (g_viewMode == 7 || g_viewMode == 13 || g_viewMode == 14 || g_viewMode == 15 || g_viewMode == 16 || g_viewMode == 17 || g_viewMode == 18 || g_viewMode == 19 || g_viewMode == 20 || g_viewMode == 21 || g_viewMode == 22 || g_viewMode == 23 || g_viewMode == 24);
    const bool roomAuthenticTexturedMode =
        roomAuthenticCameraMode &&
        (g_viewMode == 8 ||
         ((g_viewMode == 7 || g_viewMode == 13 || g_viewMode == 14 || g_viewMode == 15 || g_viewMode == 16 || g_viewMode == 17 || g_viewMode == 18 || g_viewMode == 19 || g_viewMode == 20 || g_viewMode == 21 || g_viewMode == 22 || g_viewMode == 23 || g_viewMode == 24) && !liveSceneLighting &&
          !(g_staticRoomCpuReady && g_staticRoomCpuMesh.lightingValid)));
    const bool roomAuthenticFlatMode =
        roomAuthenticCameraMode &&
        g_viewMode == 9;
    const bool roomAuthenticLightingOnlyMode =
        roomAuthenticCameraMode &&
        (g_viewMode == 10 || g_viewMode == 12);
    const bool roomAuthenticWireframeMode =
        roomAuthenticCameraMode &&
        g_viewMode == 11;

    if (!roomMode && g_residentVdp1Model != ResidentVdp1Model::BasicWing) {
        if (!prepare_vdp1_model(basicWingVdp1Source()))
            return;
        g_residentVdp1Model = ResidentVdp1Model::BasicWing;
        applyBasicWingAnimationFrame(g_basicWingAnimationFrame);
    } else if (nativeSceneMode || (!nativeSceneContext && !nativeMenuFrame && roomAuthenticCameraMode)) {
        const std::uint64_t buildStartUs = sceKernelGetProcessTimeWide();
        const bool liveTownBuilt = buildNativeSceneFrame();
        g_profileBuildUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - buildStartUs);
        if (!liveTownBuilt)
            return;
    } else if (roomMode && !nativeSceneContext && !nativeMenuFrame) {
        const ResidentVdp1Model desiredResident =
            ResidentVdp1Model::StaticRoomDiagnostic;

        if (g_residentVdp1Model != desiredResident) {
            if (!prepare_vdp1_model(staticRoomVdp1Source(false)))
                return;
            g_residentVdp1Model = desiredResident;
        }
    }

    if (!roomMode && g_basicWingCpuMesh.animationValid)
        advanceBasicWingAnimation();

    const ViewerMat4 wvp =
        roomAuthenticCameraMode
            ? buildAuthenticRoomWvp()
            : buildViewerWvp(roomMode);

#if LAGI_NATIVE_OCCLUSION_AUDIT
    const bool sampleOcclusion=nativeSceneMode && roomAuthenticLitMode &&
        !nativeMenuFrame && g_profileAppendSample && g_viewMode==7 &&
        (g_sceneGameMode==1u || g_sceneGameMode==2u);
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
#if LAGI_NATIVE_COARSE_AUDIT
    g_coarse.ready=g_coarse.capture=g_coarse.pending=false;
    if(sampleOcclusion && roomMode)sampleCoarseModels(wvp);
#endif
    g_nativeOcclusionCaptureClip=sampleOcclusion;
#endif
#endif
    if (roomAuthenticCameraMode)
        prepareLiveTownGouraudVisibility(wvp);
#if LAGI_NATIVE_OCCLUSION_AUDIT
    g_nativeOcclusionReady=false;
    if(sampleOcclusion) auditNativeOcclusion(wvp);
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
    g_nativeOcclusionCaptureClip=false;
#endif
#endif

    // Compare native field VDP1 production against its actual GXM
    // visibility result. A3 and A5 use the same submission interface,
    // so retain Azel cell/object/model IDs rather than classifying
    // distant scenery by guessed texture or by field-specific offsets.
    // Two bounded snapshots, with no GPU readback or altered draw state.
    if(g_sceneGameMode==3u && nativeSceneMode && g_liveTownGouraudPrepValid) {
        static unsigned fieldVdp1TraceFrame=0u;
        ++fieldVdp1TraceFrame;
        if(fieldVdp1TraceFrame==30u || fieldVdp1TraceFrame==90u) {
            const auto& submissions=azel_bridge::published_submissions();
            logging::writef("[FieldVdp1Trace] sample=%u view=%d submissions=%u ranges=%u polys=%u near=%.5f far=%.5f\n",
                fieldVdp1TraceFrame,g_viewMode,unsigned(submissions.size()),
                unsigned(g_sceneSubmissionRanges.size()),
                unsigned(g_sceneCpuMesh.polygonRecords.size()),
                double(g_nativeSceneNearPlane),double(g_nativeSceneFarPlane));
            unsigned reported=0u;
            for(const auto& range:g_sceneSubmissionRanges) {
                if(reported++>=48u)break;
                const auto& submission=submissions[range.azelOrder];
                const std::size_t end=std::min(range.first+range.count,
                    g_sceneCpuMesh.polygonRecords.size());
                unsigned visible=0u,clipped=0u,nearHorizon=0u;
                unsigned clipSide=0u,clipNear=0u,clipFar=0u,clipBehind=0u,clipMixed=0u;
                float minX=1e9f,minY=1e9f,maxX=-1e9f,maxY=-1e9f;
                float minDepth=1e9f,maxDepth=-1e9f;
                std::size_t example=end;
                for(std::size_t p=range.first;p<end;++p) {
                    const bool shown=g_liveTownGouraudPrep[p].visible;
                    if(!shown) {
                        ++clipped;
                        // Mirror the exact conservative outcode test in
                        // prepareLiveTownGouraudVisibility. Report whether
                        // Garil's distant field geometry is rejected by the
                        // near/far plane or simply lies outside the raster.
                        const unsigned corners[4]={0u,1u,2u,5u};
                        unsigned shared=0x3fu;
                        bool behind=false;
                        for(unsigned corner:corners) {
                            const auto& v=g_sceneCpuMesh.vertices[p*6u+corner];
                            const float x=v.x*wvp.m[0]+v.y*wvp.m[4]+v.z*wvp.m[8]+wvp.m[12];
                            const float y=v.x*wvp.m[1]+v.y*wvp.m[5]+v.z*wvp.m[9]+wvp.m[13];
                            const float z=v.x*wvp.m[2]+v.y*wvp.m[6]+v.z*wvp.m[10]+wvp.m[14];
                            const float w=v.x*wvp.m[3]+v.y*wvp.m[7]+v.z*wvp.m[11]+wvp.m[15];
                            unsigned out=0u;
                            if(x < -w)out|=1u;
                            if(x >  w)out|=2u;
                            if(y < -w)out|=4u;
                            if(y >  w)out|=8u;
                            if(z < 0.f)out|=16u;
                            if(z > w)out|=32u;
                            shared&=out;
                            if(w<=0.00001f)behind=true;
                        }
                        if(behind)++clipBehind;
                        else if(shared&32u)++clipFar;
                        else if(shared&16u)++clipNear;
                        else if(shared&15u)++clipSide;
                        else ++clipMixed;
                        continue;
                    }
                    ++visible;
                    // Screen bounds from the same four transformed corners
                    // consumed by Neptune; clip coverage at the raster.
                    const unsigned corners[4]={0u,1u,2u,5u};
                    float ymin=1e9f,ymax=-1e9f,depth=0.f;
                    bool valid=true;
                    for(unsigned c:corners) {
                        const auto& v=g_sceneCpuMesh.vertices[p*6u+c];
                        const float x=v.x*wvp.m[0]+v.y*wvp.m[4]+v.z*wvp.m[8]+wvp.m[12];
                        const float y=v.x*wvp.m[1]+v.y*wvp.m[5]+v.z*wvp.m[9]+wvp.m[13];
                        const float z=v.x*wvp.m[2]+v.y*wvp.m[6]+v.z*wvp.m[10]+wvp.m[14];
                        const float w=v.x*wvp.m[3]+v.y*wvp.m[7]+v.z*wvp.m[11]+wvp.m[15];
                        if(w<=0.00001f){valid=false;break;}
                        const float sx=(x/w*0.5f+0.5f)*viewerRenderWidth();
                        const float sy=(0.5f-y/w*0.5f)*viewerRenderHeight();
                        minX=std::min(minX,sx);maxX=std::max(maxX,sx);
                        minY=std::min(minY,sy);maxY=std::max(maxY,sy);
                        ymin=std::min(ymin,sy);ymax=std::max(ymax,sy);
                        depth+=z/w;
                    }
                    if(!valid)continue;
                    depth*=0.25f;
                    minDepth=std::min(minDepth,depth);
                    maxDepth=std::max(maxDepth,depth);
                    if(ymin<viewerRenderHeight()*0.65f &&
                       ymax>viewerRenderHeight()*0.15f) {
                        ++nearHorizon;
                        if(example==end)example=p;
                    }
                }
                const unsigned exTexture=example<end?
                    unsigned(g_sceneCpuMesh.polygonTextureIndices[example]):65535u;
                const unsigned exPmod=example<end?
                    unsigned(g_sceneCpuMesh.polygonRecords[example].cmdPmod):0u;
                logging::writef(
                    "[FieldVdp1Range] order=%u cell=%d obj=%08X table=%08X base=%u count=%u visible=%u rejected=%u horizon=%u "
                    "bounds=(%.1f,%.1f)-(%.1f,%.1f) depth=(%.5f,%.5f) example=%u tex=%u PMOD=%04X dynamic=%u rejectSide=%u rejectNear=%u rejectFar=%u rejectBehind=%u rejectMixed=%u\n",
                    unsigned(range.azelOrder),int(submission.cellIndex),
                    unsigned(submission.objectIndex),unsigned(submission.modelTableOffset),
                    unsigned(range.first),unsigned(end-range.first),
                    visible,clipped,nearHorizon,
                    double(visible?minX:0.f),double(visible?minY:0.f),
                    double(visible?maxX:0.f),double(visible?maxY:0.f),
                    double(visible?minDepth:0.f),double(visible?maxDepth:0.f),
                    unsigned(example<end?example:0xffffffffu),
                    exTexture,exPmod,unsigned(submission.state.dynamic),
                    clipSide,clipNear,clipFar,clipBehind,clipMixed);
            }
        }

        // Bound the expensive per-quad projection to the same two field snapshots.
        // Sampling every field frame previously produced >47K diagnostic records.
        static int lastCliffProjectionView = -1;
        const bool enteredCliffComparison =
            (g_viewMode == 18 || g_viewMode == 19) &&
            lastCliffProjectionView != g_viewMode;
        lastCliffProjectionView = g_viewMode;
        if (fieldVdp1TraceFrame == 30u || fieldVdp1TraceFrame == 90u ||
            enteredCliffComparison) {
        logging::writef(
            "[GarilCliffCamera] sample=%u view=%d matrix="
            "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            fieldVdp1TraceFrame, g_viewMode,
            g_nativeSceneViewMatrix[0], g_nativeSceneViewMatrix[1],
            g_nativeSceneViewMatrix[2], g_nativeSceneViewMatrix[3],
            g_nativeSceneViewMatrix[4], g_nativeSceneViewMatrix[5],
            g_nativeSceneViewMatrix[6], g_nativeSceneViewMatrix[7],
            g_nativeSceneViewMatrix[8], g_nativeSceneViewMatrix[9],
            g_nativeSceneViewMatrix[10], g_nativeSceneViewMatrix[11]);
        // FLD_A5 cliff ring: original 20-quad models at subfield model-table
        // offsets 0x4A0..0x4C0. All values are from the same WVP and flattened
        // geometry as the actual GXM submission, without changing rendering.
        // Unlike generic first-48 range tracing, do not miss these objects
        // when numerous other field submissions precede them.
        const auto& cliffSubmissions=azel_bridge::published_submissions();
        unsigned cliffObjects=0u;
        for(const auto& range:g_sceneSubmissionRanges) {
            if(range.azelOrder>=cliffSubmissions.size())continue;
            const auto& submission=cliffSubmissions[range.azelOrder];
            if(submission.modelTableOffset<0x4A0u ||
               submission.modelTableOffset>0x4C0u ||
               range.count!=20u)continue;
            const auto end=std::min(range.first+range.count,
                g_sceneCpuMesh.polygonRecords.size());
            if(end-range.first!=20u)continue;
            ++cliffObjects;
            unsigned pass=0u,side=0u,near=0u,far=0u,behind=0u;
            unsigned validMaterial=0u, opaqueMaterial=0u;
            unsigned posArea=0u,negArea=0u,mixedWinding=0u;
            for(std::size_t p=range.first;p<end;++p) {
                const unsigned cornerIndices[4]={0u,1u,2u,5u};
                float px[4]{},py[4]{},pz[4]{},pw[4]{};
                unsigned shared=0x3fu,negativeW=0u;
                for(unsigned c=0u;c<4u;++c) {
                    const auto& v=g_sceneCpuMesh.vertices[p*6u+cornerIndices[c]];
                    const float x=v.x*wvp.m[0]+v.y*wvp.m[4]+v.z*wvp.m[8]+wvp.m[12];
                    const float y=v.x*wvp.m[1]+v.y*wvp.m[5]+v.z*wvp.m[9]+wvp.m[13];
                    const float z=v.x*wvp.m[2]+v.y*wvp.m[6]+v.z*wvp.m[10]+wvp.m[14];
                    const float w=v.x*wvp.m[3]+v.y*wvp.m[7]+v.z*wvp.m[11]+wvp.m[15];
                    unsigned code=0u;
                    if(x < -w)code|=1u;
                    if(x >  w)code|=2u;
                    if(y < -w)code|=4u;
                    if(y >  w)code|=8u;
                    if(z < 0.f)code|=16u;
                    if(z > w)code|=32u;
                    shared&=code;
                    if(w<=0.00001f)++negativeW;
                    px[c]=w>0.00001f?x/w:0.f;
                    py[c]=w>0.00001f?y/w:0.f;
                    pz[c]=w>0.00001f?z/w:0.f;
                    pw[c]=w;
                }
                const float area0=(px[1]-px[0])*(py[2]-py[0])-
                    (py[1]-py[0])*(px[2]-px[0]);
                const float area1=(px[2]-px[0])*(py[3]-py[0])-
                    (py[2]-py[0])*(px[3]-px[0]);
                const bool visible=g_liveTownGouraudPrep[p].visible;
                pass+=unsigned(visible);
                side+=unsigned((shared&15u)!=0u);
                near+=unsigned((shared&16u)!=0u);
                far+=unsigned((shared&32u)!=0u);
                behind+=unsigned(negativeW!=0u);
                posArea+=unsigned(area0>1e-7f);
                negArea+=unsigned(area0< -1e-7f);
                mixedWinding+=unsigned(area0*area1< -1e-10f);
                const auto material=g_sceneCpuMesh.polygonTextureIndices[p];
                const bool materialOk=material<g_staticRoomCpuMesh.decodedTextureData.size();
                validMaterial+=unsigned(materialOk);
                opaqueMaterial+=unsigned(materialOk &&
                    g_staticRoomCpuMesh.decodedTextureData[material].opaque);
                const auto& cmd=g_sceneCpuMesh.polygonRecords[p];
                if (p-range.first < 4u) logging::writef(
                    "[GarilCliffQuad] sample=%u table=%04X obj=%08X local=%u "
                    "global=%u visible=%u out=%02X behind=%u "
                    "area=%.7f/%.7f xy0=%.4f,%.4f xy2=%.4f,%.4f "
                    "z=%.4f,%.4f,%.4f,%.4f "
                    "w=%.4f,%.4f,%.4f,%.4f material=%u valid=%u opaque=%u "
                    "CTRL=%04X PMOD=%04X COLR=%04X SRCA=%04X SIZE=%04X\n",
                    fieldVdp1TraceFrame,unsigned(submission.modelTableOffset),
                    unsigned(submission.objectIndex),unsigned(p-range.first),
                    unsigned(p),unsigned(visible),shared,negativeW,
                    double(area0),double(area1),
                    double(px[0]),double(py[0]),double(px[2]),double(py[2]),
                    double(pz[0]),double(pz[1]),double(pz[2]),double(pz[3]),
                    double(pw[0]),double(pw[1]),double(pw[2]),double(pw[3]),
                    unsigned(material),unsigned(materialOk),
                    unsigned(materialOk &&
                        g_staticRoomCpuMesh.decodedTextureData[material].opaque),
                    unsigned(cmd.cmdCtrl),unsigned(cmd.cmdPmod),
                    unsigned(cmd.cmdColr),unsigned(cmd.cmdSrca),unsigned(cmd.cmdSize));
            }
            logging::writef(
                "[GarilCliffSummary] sample=%u table=%04X obj=%08X "
                "pass=%u/20 rejectSide=%u rejectNear=%u rejectFar=%u "
                "behindW=%u positiveArea=%u negativeArea=%u mixedTriangle=%u "
                "materials=%u opaque=%u view=%d near=%.5f far=%.5f\n",
                fieldVdp1TraceFrame,unsigned(submission.modelTableOffset),
                unsigned(submission.objectIndex),pass,side,near,far,behind,
                posArea,negArea,mixedWinding,validMaterial,opaqueMaterial,
                g_viewMode,double(g_nativeSceneNearPlane),double(g_nativeSceneFarPlane));
        }
        logging::writef("[GarilCliffSample] sample=%u objects=%u\n",
            fieldVdp1TraceFrame,cliffObjects);
        }
    }

    // Diagnostic view only: attribute large world polygons and floor-region
    // intersections to their original Saturn commands. No render-path changes.
    // The trace captures the first eligible RAW/SPLIT frame per scene/view,
    // not every frame, and is bounded independently of visibility size.
    if (nativeSceneMode && (g_viewMode == 13 || g_viewMode == 14 || g_viewMode == 15 || g_viewMode == 16 || g_viewMode == 17 || g_viewMode == 18 || g_viewMode == 19 || g_viewMode == 20 || g_viewMode == 21 || g_viewMode == 22 || g_viewMode == 23 || g_viewMode == 24) &&
        g_liveTownGouraudPrepValid &&
        g_sceneCpuMesh.vertices.size() ==
            g_sceneCpuMesh.polygonRecords.size() * 6u) {
        static unsigned lastMode=0xffffffffu, lastScene=0xffffffffu;
        static unsigned attributionBudget=8u;
        if (attributionBudget &&
            (lastMode!=unsigned(g_viewMode) || lastScene!=g_sceneGameMode)) {
            --attributionBudget;
            lastMode=unsigned(g_viewMode);
            lastScene=g_sceneGameMode;
            struct Candidate {
                std::size_t p;
                float area,cx,cy,depth,minX,minY,maxX,maxY;
                float floorArea;
                bool ordered;
            };
            std::vector<Candidate> candidates;
            const auto& source=g_sceneCpuMesh;
            const unsigned corners[4]={0u,1u,2u,5u};
            unsigned meshCount=0u, halfCount=0u, validCount=0u;
            // Central/lower overlap is only a secondary ranking heuristic,
            // not a scene-specific material classification.
            const float floorLeft=float(viewerRenderWidth())*0.2f;
            const float floorRight=float(viewerRenderWidth())*0.85f;
            const float floorTop=float(viewerRenderHeight())*0.40f;
            const float floorBottom=float(viewerRenderHeight());
            for (std::size_t p=0;p<source.polygonRecords.size();++p) {
                if (!g_liveTownGouraudPrep[p].visible)continue;
                const auto& record=source.polygonRecords[p];
                const bool mesh=(record.cmdPmod & 0x0100u)!=0;
                if(mesh)++meshCount;
                if(lagi::vdp1_half_transparent(record.cmdPmod))++halfCount;
                float minX=1e9f,maxX=-1e9f,minY=1e9f,maxY=-1e9f,depth=0.f;
                bool valid=true;
                for (unsigned corner:corners) {
                    const auto& v=source.vertices[p*6u+corner];
                    const float x=v.x*wvp.m[0]+v.y*wvp.m[4]+v.z*wvp.m[8]+wvp.m[12];
                    const float y=v.x*wvp.m[1]+v.y*wvp.m[5]+v.z*wvp.m[9]+wvp.m[13];
                    const float z=v.x*wvp.m[2]+v.y*wvp.m[6]+v.z*wvp.m[10]+wvp.m[14];
                    const float w=v.x*wvp.m[3]+v.y*wvp.m[7]+v.z*wvp.m[11]+wvp.m[15];
                    if(w<=0.00001f){valid=false;break;}
                    const float px=(x/w*0.5f+0.5f)*viewerRenderWidth();
                    const float py=(0.5f-y/w*0.5f)*viewerRenderHeight();
                    minX=std::min(minX,px);maxX=std::max(maxX,px);
                    minY=std::min(minY,py);maxY=std::max(maxY,py);
                    depth+=z/w;
                }
                if(!valid)continue;
                ++validCount;
                const float x0=std::max(0.f,minX),x1=std::min(float(viewerRenderWidth()),maxX);
                const float y0=std::max(0.f,minY),y1=std::min(float(viewerRenderHeight()),maxY);
                const float area=std::max(0.f,x1-x0)*std::max(0.f,y1-y0);
                if(area<16.f)continue;
                const float fx0=std::max(floorLeft,minX),fx1=std::min(floorRight,maxX);
                const float fy0=std::max(floorTop,minY),fy1=std::min(floorBottom,maxY);
                const float floorArea=std::max(0.f,fx1-fx0)*std::max(0.f,fy1-fy0);
                bool ordered=false;
                for (const auto& range:g_liveTownMeshRanges) {
                    if(p>=range.first && p-range.first<range.count){ordered=true;break;}
                }
                candidates.push_back({p,area,(minX+maxX)*0.5f,
                    (minY+maxY)*0.5f,depth*0.25f,minX,minY,maxX,maxY,
                    floorArea,ordered});
            }
            logging::writef(
                "[NativePolygonAttribution] mode=%u scene=%u visible=%u valid=%u candidates=%u meshes=%u half=%u edge=%u/%u shadow=%u/%u orderedRanges=%u\n",
                unsigned(g_viewMode),unsigned(g_sceneGameMode),
                unsigned(source.polygonRecords.size()),validCount,
                unsigned(candidates.size()),meshCount,halfCount,
                unsigned(g_liveTownEdgeFirstPolygon),unsigned(g_liveTownEdgePolygonCount),
                unsigned(g_liveTownShadowFirstPolygon),unsigned(g_liveTownShadowPolygonCount),
                unsigned(g_liveTownMeshRanges.size()));
            // Emit a fixed number of candidates from each ranking. Their
            // polygon IDs let later tests isolate a source without changing it.
            for (unsigned ranking=0;ranking<2;++ranking) {
                std::sort(candidates.begin(),candidates.end(),
                    [ranking](const Candidate&a,const Candidate&b){
                        const float aa=ranking?a.floorArea:a.area;
                        const float bb=ranking?b.floorArea:b.area;
                        return aa==bb?a.p<b.p:aa>bb;
                    });
                const std::size_t count=std::min(std::size_t(24),candidates.size());
                for(std::size_t n=0;n<count;++n){
                    const auto& c=candidates[n];
                    if(ranking && c.floorArea<16.f)break;
                    const auto& record=source.polygonRecords[c.p];
                    const unsigned texture=c.p<source.polygonTextureIndices.size()
                        ? source.polygonTextureIndices[c.p]:0xffffu;
                    const bool edge=g_liveTownEdgePolygonCount &&
                        c.p>=g_liveTownEdgeFirstPolygon &&
                        c.p-g_liveTownEdgeFirstPolygon<g_liveTownEdgePolygonCount;
                    const bool shadow=g_liveTownShadowPolygonCount &&
                        c.p>=g_liveTownShadowFirstPolygon &&
                        c.p-g_liveTownShadowFirstPolygon<g_liveTownShadowPolygonCount;
                    const bool half=lagi::vdp1_half_transparent(record.cmdPmod);
                    // Actual source batches normally test LEQUAL and write
                    // depth; ordered native scene mesh ranges use LEQUAL too.
                    // Half-transparency disables writes, even in ordered runs.
                    const bool orderedApplied=c.ordered &&
                        g_liveTownEdgePolygonCount==0u;
                    const bool orderedDepth=orderedApplied &&
                        lagi::native_scene_depth_mode(g_sceneGameMode);
                    const bool writesDepth=!half &&
                        (!orderedApplied || orderedDepth);
                    logging::writef(
                        "[NativePolygonCandidate] rankSet=%u rank=%u p=%u model=%u local=%u group=%u tex=%u PMOD=%04X CTRL=%04X COLR=%04X SRCA=%04X SIZE=%04X mesh=%u half=%u ordered=%u orderedApplied=%u depthTest=%s depthWrite=%u area=%.0f floorArea=%.0f bbox=(%.1f,%.1f)-(%.1f,%.1f) center=(%.1f,%.1f) depth=%.4f\n",
                        ranking,unsigned(n),unsigned(c.p),unsigned(record.model),
                        unsigned(record.polygonInModel),edge?2u:(shadow?1u:0u),
                        texture,record.cmdPmod,record.cmdCtrl,
                        record.cmdColr,record.cmdSrca,record.cmdSize,
                        unsigned((record.cmdPmod&0x100u)!=0u),unsigned(half),
                        unsigned(c.ordered),unsigned(orderedApplied),
                        orderedApplied && !orderedDepth?"ALWAYS":"LEQUAL",
                        unsigned(writesDepth),c.area,c.floorArea,
                        c.minX,c.minY,c.maxX,c.maxY,c.cx,c.cy,c.depth);
                }
            }
        }
    }

    const int gxmPitch = viewerRenderPitch();

    std::uint32_t* const colorBuffer =
        g_gxmDrawBuffer == 0 ? g_probeColorBuffer : g_probeColorBuffer2;
    SceGxmColorSurface* const colorSurface =
        g_halfResolution
            ? (g_gxmDrawBuffer == 0
                ? &g_probeColorSurfaceHalf
                : &g_probeColorSurfaceHalf2)
            : (g_gxmDrawBuffer == 0
                ? &g_probeColorSurface
                : &g_probeColorSurface2);
    SceGxmSyncObject* const syncObject =
        g_gxmDrawBuffer == 0 ? g_probeSync : g_probeSync2;
    SceGxmRenderTarget* const renderTarget =
        g_halfResolution ? g_probeRenderTargetHalf : g_probeRenderTarget;
    SceGxmDepthStencilSurface* const depthSurface =
        g_halfResolution ? &g_probeDepthSurfaceHalf : &g_probeDepthSurface;

    static unsigned gpuPassFrame=0;
    g_gpuPassSample=LAGI_GPU_PASS_TIMING && nativeSceneMode && !nativeMenuFrame &&
        (g_spriteColor.ccctl&0x40) && !(g_spriteColor.bgon&5) && (++gpuPassFrame%120u==0);
    g_gpuPassWorldWaitUs=0;
    g_gpuPassFinalStartUs=0;
#if LAGI_WORLD_SPRITE_TRACE
    g_worldSpriteTrace={};
#endif
#if LAGI_NATIVE_SHADOW_TRACE
    g_nativeShadowProbeCount=0;
    g_nativeShadowPublication=0;
#endif
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
    g_gpuCorners.pending=false;
#if LAGI_NATIVE_GPU_LIGHTING_AB
    g_lightingTrial.begin(nativeSceneMode && roomAuthenticCameraMode && roomAuthenticLitMode &&
        !nativeMenuFrame && g_viewMode==7 && (g_sceneGameMode==1u || g_sceneGameMode==2u));
    if(g_lightingTrial.gpu() || g_lightingTrial.checking())prepareGpuCorners();
#else
    if(nativeSceneMode && roomAuthenticCameraMode && roomAuthenticLitMode &&
        !nativeMenuFrame && g_viewMode==7 && (g_sceneGameMode==1u || g_sceneGameMode==2u) &&
        azel_bridge::published_frame_number()%60u==0u)prepareGpuCorners();
#endif
#endif
    unsigned gpuPassRbgWaitUs=0;
    if (nativeSceneMode) {
        const std::uint64_t rbgPrepStart = sceKernelGetProcessTimeWide();
        const bool prepared = prepareSceneVdp2Background();
        g_profileRbgPrepareUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - rbgPrepStart);
#if LAGI_NATIVE_GPU_LIGHTING_AB
        // No return, second scene or reuse between submission and this
        // fence, even if the independent background preparation failed.
        if(g_gpuCorners.pending && !g_gpuCorners.retire()){
            g_gpuCorners.pending=false;
            g_gpuCorners.ready=false;
            g_lightingTrial.stop("controls");
            logging::writef("[GpuLightSkip] publication=%llu reason=controls\n",g_gpuCorners.publication);
        }
#endif
        if (!prepared)
            return;

        const std::uint64_t rbgResolveStart = sceKernelGetProcessTimeWide();
        const bool resolved = renderSceneVdp2BackgroundPass();
        g_profileRbgResolveUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - rbgResolveStart);
        if (!resolved)
            return;
        const auto nbg0Start=sceKernelGetProcessTimeWide();
        if(!renderSceneNbg0Gpu()) {
            static unsigned nbgFailures=0;
            if(nbgFailures++<4)logging::writef("[SceneNBG0] FAIL native GPU resolve\n");
            return;
        }
        g_profileNbg0ResolveUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-nbg0Start);
        if(g_gpuPassSample) {
            const auto start=sceKernelGetProcessTimeWide();
            sceGxmFinish(g_probeContext);
            gpuPassRbgWaitUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-start);
        }
    }

    const auto lightRoom=[&](){
        static std::vector<azel::SaturnGouraud555Quad> grayModeColorBackup;
        static bool previousGrayMode = false;
        if (previousGrayMode && !g_liveTownStaticRebuilt &&
            grayModeColorBackup.size() == g_sceneCpuMesh.gouraud555.size())
            g_sceneCpuMesh.gouraud555 = grayModeColorBackup;
        const std::uint64_t lightingStartUs = sceKernelGetProcessTimeWide();
        traceFieldPolygonStage("before");
#if LAGI_NATIVE_GPU_LIGHTING_AB
        if(!useIndependentLighting())
#endif
            updateLiveTownAzelLighting();
        previousGrayMode = g_viewMode == 10;
        if (previousGrayMode) {
            grayModeColorBackup = g_sceneCpuMesh.gouraud555;
            for (auto& quad : g_sceneCpuMesh.gouraud555)
                for (auto& corner : quad.corner) {
                    const float gray = (corner[0] + corner[1] + corner[2]) / 3.0f;
                    corner[0] = corner[1] = corner[2] = gray;
                }
        }
        traceFieldPolygonStage("after");
        if (g_fieldProbeActive) {
            for (const auto& probe : g_fieldPolygonProbes) {
                const auto p = probe.polygon;
                logging::writef(
                    "[FieldPolygonVisibility] frame=%u p=%u prep=%u visible=%u\n",
                    g_fieldProbeFrames, static_cast<unsigned int>(p),
                    g_liveTownGouraudPrepValid,
                    p < g_liveTownGouraudPrep.size() &&
                        g_liveTownGouraudPrep[p].visible);
            }
        }
        g_profileLightingUs = static_cast<unsigned int>(
            sceKernelGetProcessTimeWide() - lightingStartUs);
#if LAGI_NATIVE_GPU_LIGHTING_AB
        if(g_lightingTrial.used){
            const auto& a=g_gpuCorners;
            g_profileLightingUs+=a.packUs+a.uploadUs+a.submitUs+a.waitUs+g_lightingTrial.residualUs;
        }
#endif
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
        compareGpuCorners();
#endif
    };
    bool litDuringClear=false;
#if LAGI_NATIVE_CLEAR_OVERLAP
    const auto clearPublication=static_cast<unsigned long long>(azel_bridge::published_frame_number());
    const bool clearEligible=nativeSceneMode && roomMode && roomAuthenticLitMode &&
        !nativeMenuFrame && g_viewMode==7 && !g_sceneVdp1Control.control.request &&
        (g_sceneGameMode==1u || g_sceneGameMode==2u || g_sceneGameMode==3u);
    const bool overlapClear=clearEligible &&
        (!LAGI_NATIVE_CLEAR_TRIAL || lagi::clear_trial_overlap(clearPublication));
    bool clearFailed=false,transferUsed=false;
    unsigned clearWaitUs=0,clearWorkUs=0;
    const auto clearSprite=[&](std::uint32_t* pixels,int width,int height,int pitch){
        return transferSceneClear(pixels,width,height,pitch,overlapClear,[&](){
            const auto start=sceKernelGetProcessTimeWide();
            lightRoom();
            clearWorkUs=unsigned(sceKernelGetProcessTimeWide()-start);
            litDuringClear=true;
        },[&](){
            transferUsed=true;
            const auto start=sceKernelGetProcessTimeWide();
            const int rc=sceGxmTransferFinish();
            clearWaitUs=unsigned(sceKernelGetProcessTimeWide()-start);
            clearFailed=rc<0;
            return rc;
        });
    };
#else
    const auto clearSprite=clearNativeSceneColorBuffer;
#endif
    const std::uint64_t clearStartUs = sceKernelGetProcessTimeWide();
    const bool spriteComposite=prepareSpriteComposite(nativeSceneMode &&
        (roomAuthenticLitMode || roomAuthenticTexturedMode),nativeMenuFrame,vdp1Frame,clearSprite);
#if LAGI_NATIVE_CLEAR_OVERLAP
    if(clearFailed){
        logging::writef("[NativeClearFailure] publication=%llu\n",clearPublication);
        return;
    }
#endif
    // A requested retained frame cannot silently fall back to direct drawing.
    if(g_sceneVdp1Control.control.request && !spriteComposite)return;
    // The compositor writes every final-target pixel, including transparent
    // VDP1 holes resolved to RBG0/BACK. Only its input surface needs clearing.
    if (!spriteComposite && !clearSprite(colorBuffer, viewerRenderWidth(), viewerRenderHeight(), gxmPitch)) {
#if LAGI_NATIVE_CLEAR_OVERLAP
        logging::writef("[NativeClearFailure] publication=%llu direct=1\n",clearPublication);
#endif
        return;
    }
    // GXM initializes tile-local depth/stencil from these background values.
    // The backing buffers are spill storage, not an input to this scene:
    // clearing them on the CPU was unused work with force-load disabled.
    sceGxmDepthStencilSurfaceSetBackgroundDepth(depthSurface, 1.0f);
    sceGxmDepthStencilSurfaceSetBackgroundStencil(depthSurface, 0);
    sceGxmDepthStencilSurfaceSetForceLoadMode(
        depthSurface, SCE_GXM_DEPTH_STENCIL_FORCE_LOAD_DISABLED);
    g_profileClearUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - clearStartUs);
#if LAGI_NATIVE_CLEAR_OVERLAP
    // Keep clear and lighting counters disjoint.
    g_profileClearUs-=clearWorkUs;
#endif

    const std::uint64_t beginSceneStartUs = sceKernelGetProcessTimeWide();
    g_overlayVertexSlot = 0;
    const int beginSceneResult = sceGxmBeginScene(
            g_probeContext, 0, renderTarget,
            nullptr, nullptr, spriteComposite ? nullptr : syncObject,
            spriteComposite ? &g_spriteLayerBank->surface : colorSurface, depthSurface);
    g_profileBeginSceneUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - beginSceneStartUs);
    if (beginSceneResult < 0)
        return;
    // Before geometry, replay the reference texture or acknowledge the
    // successful in-place scene begin. Aborted frames invalidate history.
#if LAGI_BATTLE_VFX_TRACE
    const auto replayStart=g_battleVfxMeasure?sceKernelGetProcessTimeWide():0u;
#endif
    if(spriteComposite && !vdp1Frame.replay()) {
        sceGxmEndScene(g_probeContext,nullptr,nullptr);
        sceGxmFinish(g_probeContext);
        return;
    }
#if LAGI_BATTLE_VFX_TRACE
    if(g_battleVfxMeasure && vdp1Frame.replayed())
        battleVfxReplaySubmitUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-replayStart);
#endif
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
    GeometryFrameEpochScope geometryEpochScope;
#endif

    unsigned int vdp1UiSpriteSlot = 0u;
    if (nativeSceneMode) {
        if (!spriteComposite && useFieldBackScreen()) {
            const unsigned color = g_sceneRbg0.backColor;
            drawColorOffsetPass(g_colorOffsetAddFragmentProgram,
                (color & 31u) * 255u / 31u,
                ((color >> 5) & 31u) * 255u / 31u,
                ((color >> 10) & 31u) * 255u / 31u);
        }
        if (!spriteComposite && g_sceneNbg0.behindWorld && g_viewMode != 19)
            drawSceneNbg0Gpu();
        if (!spriteComposite) drawSceneVdp2Background();
        // Azel's far-plane VDP1 sprites (for example the flight horizon
        // strip) sit above RBG0 but behind world geometry. Foreground VDP1
        // commands remain in the normal late composition pass below.
        drawPublishedVdp1Ui(
            Vdp1UiPass::Background, &vdp1UiSpriteSlot);
    }

    Vdp1RenderMode renderMode = Vdp1RenderMode::PolygonColor;
    if (!roomMode) {
        // Diagnostics 18/19 compare depth only, never reinterpret their IDs
        // as VDP1 render modes. Keep the same FULL material/shading path.
        renderMode = (g_viewMode == 18 || g_viewMode == 19 || g_viewMode == 20 || g_viewMode == 21 || g_viewMode == 22 || g_viewMode == 23 || g_viewMode == 24)
            ? Vdp1RenderMode::TexturedGouraud
            : static_cast<Vdp1RenderMode>(g_viewMode);
    } else if (roomAuthenticFlatMode) {
        renderMode = Vdp1RenderMode::PolygonColor;
    } else if (roomAuthenticLightingOnlyMode) {
        renderMode = Vdp1RenderMode::GouraudGrayscale;
    } else if (roomAuthenticWireframeMode) {
        renderMode = Vdp1RenderMode::Wireframe;
    } else if (roomDiagnosticLitMode || roomAuthenticLitMode) {
        renderMode = Vdp1RenderMode::TexturedGouraud;
    } else if (g_staticRoomCpuMesh.texturesFullyResolved ||
               roomAuthenticTexturedMode) {
        renderMode = Vdp1RenderMode::Textured;
    }

    if (!roomMode &&
        (renderMode == Vdp1RenderMode::TexturedGouraud ||
         renderMode == Vdp1RenderMode::GouraudGrayscale))
        updateViewerAzelLighting();

    if (roomAuthenticCameraMode &&
        (roomAuthenticLitMode || roomAuthenticLightingOnlyMode)) {
        if(!litDuringClear)lightRoom();
    } else if (roomDiagnosticLitMode) {
        updateStaticRoomAzelLighting(false);
    }

    Vdp1DrawState drawState{};
    std::memcpy(drawState.wvp, wvp.m, sizeof(drawState.wvp));
    drawState.mode = renderMode;
    // Preserve the native town/cinematic/flight polygon winding convention.
    // Camera orientation must be corrected at its source, not through culling.
    drawState.reverseCullWinding = roomMode;

    const Vdp1ModelSource model =
        roomAuthenticCameraMode
            ? liveTownVdp1Source()
            : (roomMode
            ? staticRoomVdp1Source(false)
            : basicWingVdp1Source());

    // Menu NBG1/0 priorities 3/4 are behind BOTH VDP1 model polygons and
    // decorations (5/6). Draw backing before model submission, not afterward.
    unsigned int menuBackingUs = 0u;
    if (roomAuthenticCameraMode && (g_vdp2MenuId != 0u || g_vdp2SaveLayout)) {
        const auto menuBackingStartUs = sceKernelGetProcessTimeWide();
        // A 2D backing layer must not occlude the following 3D menu model in
        // the depth buffer. submit_vdp1_model restores all model raster state.
        sceGxmSetFrontDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
        sceGxmSetBackDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
        sceGxmSetFrontDepthWriteEnable(g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
        sceGxmSetBackDepthWriteEnable(g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
        sceGxmSetFrontPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
        sceGxmSetBackPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
        drawAzelMenuVdp2Gpu(); // LAGI_MENU_BACKING_BEFORE_MODELS
        menuBackingUs = static_cast<unsigned int>(sceKernelGetProcessTimeWide() - menuBackingStartUs);
    }

#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
    const FlightSubmissionProfile beforeSubmit{
        g_geometrySubmissionEpoch.active(), g_modelPreflightUs, g_modelResidentPrepareUs,
        g_modelRestoreXYZUs, g_modelPreflightAudits, g_modelForcedFallbackRuns,
        g_modelResidentFallbackRuns, g_modelRestoredXYZQuads, g_modelRestoredUVQuads};
#endif
    const std::uint64_t submitStartUs = sceKernelGetProcessTimeWide();
    const bool submitted = nativeSceneContext && !nativeSceneMode
        ? true : submit_vdp1_model(model, drawState);
    g_profileSubmitUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - submitStartUs);
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
    g_flightSubmissionProfile = {
        beforeSubmit.epoch, g_modelPreflightUs - beforeSubmit.preflightUs,
        g_modelResidentPrepareUs - beforeSubmit.residentPrepareUs,
        g_modelRestoreXYZUs - beforeSubmit.restoreXYZUs,
        g_modelPreflightAudits - beforeSubmit.audits,
        g_modelForcedFallbackRuns - beforeSubmit.forcedRuns,
        g_modelResidentFallbackRuns - beforeSubmit.fallbackRuns,
        g_modelRestoredXYZQuads - beforeSubmit.restoredXYZ,
        g_modelRestoredUVQuads - beforeSubmit.restoredUV};
#endif
    if (!submitted && !nativeMenuFrame) {
        const int endResult=sceGxmEndScene(g_probeContext, nullptr, nullptr);
        sceGxmFinish(g_probeContext);
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
        geometryEpochScope.finish(endResult>=0);
#else
        (void)endResult;
#endif
        return;
    }

    resetRbgLineMapProfile();
    const std::uint64_t composeStartUs = sceKernelGetProcessTimeWide();
    if (roomAuthenticCameraMode) {
        // Saturn UI composition: NBG1 supplies window/backing tiles, the
        // line-scroll cinematic matte sits behind the glyph plane, and VDP1
        // sprites (including Lock-On and choice cursors) remain above VDP2.
        // Azel still owns the contents/state of every layer; Neptune only
        // translates their final presentation ordering to GXM.
        if (g_vdp2MenuId != 0u || g_vdp2SaveLayout) {
            // Decode menu backing separately from glyphs: native priority
            // is NBG1/0 (3/4), VDP1 decorations (5/6), then NBG3 text (7).
            // The backing was already drawn before native model polygons.
            drawPublishedVdp1Ui(
                Vdp1UiPass::Foreground, &vdp1UiSpriteSlot);
            // Native menu NBG3 glyph priority 7 is above VDP1 priority 5/6.
            // Separate storage keeps the queued background draw immutable.
            drawAzelMenuVdp2Gpu(true);
            drawMenuCanvasMask(); // LAGI_MENU_CANVAS_BOUNDARY
        } else {
            // LAGI_PICKUP_EFFECTS_BELOW_UI: keep projected collection effects
            // depth-tested against geometry, below all pickup tiles/glyphs.
            // Share slots so later overlay draws cannot overwrite queued data.
            drawPublishedVdp1Ui(
                Vdp1UiPass::WorldEffects, &vdp1UiSpriteSlot);
            // VDP1 priority belongs to the completed framebuffer pixel, not
            // to individual commands. Finish foreground emission before the
            // one existing resolve, then let NBG1/3 compare against that image.
            const bool priorityUi=spriteComposite && g_spriteUiPriorityFrame;
            const bool completedForeground=priorityUi || (spriteComposite && g_rbgRatioCompositeFrame);
            if(completedForeground)drawPublishedVdp1Ui(
                Vdp1UiPass::Foreground, &vdp1UiSpriteSlot);
            if (spriteComposite && !finishSpriteComposite(renderTarget,colorSurface,syncObject)) {
                logging::writef("[VDP2SpriteComposite] FAIL finishing world layer\n");
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
                faultGeometryEpoch();
#endif
                // finishSpriteComposite has already closed any scene it
                // opened on failure (or BeginScene itself was rejected).
                sceGxmFinish(g_probeContext);
                return;
            }
            g_spriteUiPriorityActive=priorityUi;
            const bool lateNbg0 = !spriteComposite && !g_sceneNbg0.behindWorld;
            if (lateNbg0 && g_viewMode != 19) drawSceneNbg0Gpu();
            static int lastGarilComposeView = -1;
            if (g_sceneGameMode == 3u && lastGarilComposeView != g_viewMode) {
                lastGarilComposeView = g_viewMode;
                logging::writef(
                    "[GarilCliffCompose] view=%d spriteComposite=%u lateNbg0=%u skipped=%u\n",
                    g_viewMode, unsigned(spriteComposite), unsigned(lateNbg0),
                    unsigned(lateNbg0 && g_viewMode == 19));
            }
            if (g_sceneGameMode != 3u) lastGarilComposeView = -1;
            drawAzelVdp2Nbg1Gpu();
            drawAzelVdp2CinematicBarsGpu();
            drawAzelVdp2TextLayerGpu();
            if(!completedForeground)drawPublishedVdp1Ui(
                Vdp1UiPass::Foreground, &vdp1UiSpriteSlot);
            g_spriteUiPriorityActive=false;
        }
    }

    // Menu composition previously skipped native fading altogether. Apply
    // it once after backing, models, text and VDP1 UI only when the native
    // registers prove every layer uses the same offset. Mixed per-layer
    // offsets must not be flattened into a replacement fullscreen fade.
    if (nativeMenuFrame && frontendHasSharedColorOffset()) {
        drawAzelColorOffsetForLayer(1u, true);
    }

    // All native scenes share Azel's published primary fade state. Neptune
    // composes it after world/UI; Azel alone advances the color and countdown.
    if (!nativeMenuFrame && roomAuthenticCameraMode) {
        drawColorOffsetPass(g_colorOffsetAddFragmentProgram,
            std::clamp(g_sceneColorOffset[0], 0, 255),
            std::clamp(g_sceneColorOffset[1], 0, 255),
            std::clamp(g_sceneColorOffset[2], 0, 255));
        drawColorOffsetPass(g_colorOffsetSubtractFragmentProgram,
            std::clamp(-g_sceneColorOffset[0], 0, 255),
            std::clamp(-g_sceneColorOffset[1], 0, 255),
            std::clamp(-g_sceneColorOffset[2], 0, 255));
    }
    g_profileComposeUs = menuBackingUs + static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - composeStartUs);

    const std::uint64_t gxmWaitStartUs = sceKernelGetProcessTimeWide();
    const unsigned int renderCpuBeforeWaitUs =
        static_cast<unsigned int>(gxmWaitStartUs - renderStartUs);
    g_profileRenderCpuPrepUs =
        renderCpuBeforeWaitUs > g_profileSubmitUs
            ? renderCpuBeforeWaitUs - g_profileSubmitUs
            : 0u;
    const std::uint64_t endSceneStartUs = sceKernelGetProcessTimeWide();
    const int geometryEndResult=sceGxmEndScene(g_probeContext, nullptr, nullptr);
    g_profileGxmEndSceneUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - endSceneStartUs);
    const auto materialPrepareStartUs = sceKernelGetProcessTimeWide();
    const bool preparedMaterial = prepareRegisteredNativeMaterial();
    const auto materialPrepareUs = sceKernelGetProcessTimeWide() - materialPrepareStartUs;
    const std::uint64_t finishStartUs = sceKernelGetProcessTimeWide();
    sceGxmFinish(g_probeContext);
#if LAGI_NATIVE_RBG_RESOLVE_REUSE
    g_nativeRbgResolveReuse.retire(geometryEndResult>=0);
#endif
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
    geometryEpochScope.finish(geometryEndResult>=0);
#endif
    // The GPU has retired the attempted frame, but a failed scene end is
    // not a valid color store. Leave the previously displayed buffer front.
    if(geometryEndResult<0) {
        logging::writef("[NativeScenePresent] finalEndFailed=%08X\n",unsigned(geometryEndResult));
        return;
    }
    g_profileGxmFinishUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - finishStartUs);
    if(g_gpuPassSample) {
        const unsigned worldWall=g_gpuPassFinalStartUs?static_cast<unsigned>(
            g_gpuPassFinalStartUs-beginSceneStartUs):0;
        const unsigned finalSubmit=g_gpuPassFinalStartUs?static_cast<unsigned>(
            finishStartUs-g_gpuPassFinalStartUs):0;
        logging::writef("[GpuPassTiming] serialized=1 mode=%d composite=%u rbgSubmit=%u rbgWait=%u worldSubmit=%u worldWait=%u finalSubmit=%u finalWait=%u\n",
            g_sceneGameMode,spriteComposite?1u:0u,g_profileRbgResolveUs,gpuPassRbgWaitUs,
            worldWall>=g_gpuPassWorldWaitUs?worldWall-g_gpuPassWorldWaitUs:0,
            g_gpuPassWorldWaitUs,finalSubmit,g_profileGxmFinishUs);
#if LAGI_WORLD_SPRITE_TRACE
        if(g_viewMode==7) {
            const auto& stats=g_worldSpriteTrace;
            logging::writef("[WorldSpriteTiming] publication=%llu mode=%u BGON=%04X CCCTL=%04X composite=%u width=%u height=%u draws=%u failed=%u half=%u mesh=%u shaded=%u area=%.1f halfArea=%.1f meshArea=%.1f bbox=%llu rbgWait=%u worldWait=%u finalWait=%u geometrySubmit=%u\n",
                static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                unsigned(g_sceneGameMode),unsigned(g_spriteColor.bgon),unsigned(g_spriteColor.ccctl),
                unsigned(spriteComposite),unsigned(viewerRenderWidth()),unsigned(viewerRenderHeight()),
                stats.draws,stats.failed,stats.half,stats.mesh,stats.shaded,
                stats.area,stats.halfArea,stats.meshArea,static_cast<unsigned long long>(stats.bbox),
                gpuPassRbgWaitUs,g_gpuPassWorldWaitUs,g_profileGxmFinishUs,g_profileSubmitUs);
        }
#endif
    }
    if (preparedMaterial) {
        // Upload only an appended suffix after GPU completion. Never refresh
        // retained payloads or mutate descriptors used by an in-flight scene.
        const auto uploadStartUs = sceKernelGetProcessTimeWide();
        uploadVdp1Textures(liveTownVdp1Source(), true, false);
        logging::writef("[NativeResourcePrepare] decodeUs=%llu uploadUs=%llu textures=%u\n",
            static_cast<unsigned long long>(materialPrepareUs),
            static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - uploadStartUs),
            static_cast<unsigned>(g_staticRoomCpuMesh.decodedTextureData.size()));
    }
    g_profileGxmWaitUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - gxmWaitStartUs);

    g_profileRenderUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - renderStartUs);

#if LAGI_NATIVE_GPU_LIGHTING_AB
    g_lightingTrial.record();
#endif
#if LAGI_NATIVE_COARSE_AUDIT
    // Finish the live render interval before replaying diagnostic CPU work.
    if(g_coarse.pending && g_coarse.publication==azel_bridge::published_frame_number()) {
        g_coarse.pending=false;
        if(g_coarse.capture)measureCoarsePipeline(g_coarse);
        else measureCoarsePrimary(g_coarse,g_coarse.removed);
    }
    g_coarse.capture=false;
#endif
#if LAGI_NATIVE_INDEXED_LIGHTING_AUDIT
    if(nativeSceneMode && roomAuthenticLitMode && !nativeMenuFrame &&
        g_profileAppendSample && g_viewMode==7 && (g_sceneGameMode==1u || g_sceneGameMode==2u))
        measureIndexedLighting();
#endif
    // This trace used to share the 60-frame heartbeat with ScenePerf and was
    // synchronously written inside the measured render interval. Emit it only
    // when Azel changes scene mode, after the render timer has closed.
    static unsigned int lastTracedSceneMode = 0xFFFFFFFFu;
    if (roomAuthenticCameraMode &&
        g_sceneGameMode != lastTracedSceneMode) {
        logging::writef(
            "[PresentationTrace][NeptuneScene] mode=%u modelPolys=%u "
            "shadowReady=%u shadowTex=%u shadowFirst=%u shadowPolys=%u "
            "edgeFirst=%u edgePolys=%u resident=%u\n",
            g_sceneGameMode,
            static_cast<unsigned int>(model.polygonCount),
            g_edgeShadowCpuReady ? 1u : 0u,
            static_cast<unsigned int>(g_edgeShadowTownTextureIndices.size()),
            static_cast<unsigned int>(g_liveTownShadowFirstPolygon),
            static_cast<unsigned int>(g_liveTownShadowPolygonCount),
            static_cast<unsigned int>(g_liveTownEdgeFirstPolygon),
            static_cast<unsigned int>(g_liveTownEdgePolygonCount),
            static_cast<unsigned int>(g_residentVdp1Model));
        lastTracedSceneMode = g_sceneGameMode;
    }

    // P1.2A: compare consecutive rendered camera snapshots, not input or
    // authored quadrant. Keep the existing 60-frame sample cadence and no GPU stall.
    struct BattleCameraProfile {
        bool valid=false;
        std::uint64_t frame=0;
        float pos[3]{},target[3]{};
    };
    static BattleCameraProfile previousBattleCamera;
    const bool battleCameraSample=nativeSceneMode && roomAuthenticCameraMode && g_sceneGameMode==4u;
    const bool battleCameraPoseValid=battleCameraSample && g_townCameraReady;
    const auto battleCameraFrame=battleCameraSample?azel_bridge::published_frame_number():0u;
    const bool battleCameraDeltaValid=battleCameraPoseValid && previousBattleCamera.valid &&
        battleCameraFrame>previousBattleCamera.frame;
    const auto battleCameraFrameDelta=battleCameraDeltaValid?battleCameraFrame-previousBattleCamera.frame:0u;
    float battleCameraPosDeltaSq=0.f,battleCameraTargetDeltaSq=0.f;
    if(battleCameraPoseValid) {
        for(unsigned i=0;i<3;++i) {
            if(battleCameraDeltaValid) {
                const float dp=g_townCameraPosition[i]-previousBattleCamera.pos[i];
                const float dt=g_townCameraTarget[i]-previousBattleCamera.target[i];
                battleCameraPosDeltaSq+=dp*dp;
                battleCameraTargetDeltaSq+=dt*dt;
            }
            previousBattleCamera.pos[i]=g_townCameraPosition[i];
            previousBattleCamera.target[i]=g_townCameraTarget[i];
        }
        previousBattleCamera.frame=battleCameraFrame;
    }
    previousBattleCamera.valid=battleCameraPoseValid;

    static unsigned int scenePerfHeartbeat = 0u;
    // Count every renderer frame, including cell-load hitches missed by the
    // detailed heartbeat. Emit only one aggregate line per 120 field frames.
    // This measures renderer work; it is not a display/game frame-time claim.
    struct FlightTimingWindow {
        unsigned int frames = 0u, over20 = 0u, over25 = 0u;
        unsigned int over30 = 0u, overDeadline = 0u;
        unsigned int maxRender = 0u, maxBuild = 0u, rebuilds = 0u;
        unsigned int maxFieldLog = 0u;
        std::uint64_t totalRender = 0u;
#if LAGI_FIELD_SUBDIV_CACHE && LAGI_FIELD_CACHE_TRACE
        FieldSubdivCounters subdiv{};
        std::uint64_t subdivBuildUs=0,payloadUs=0;
#endif
    };
    static FlightTimingWindow flightTiming;
    static unsigned int flightTimingMode = 0u;
    if (!nativeSceneMode || g_sceneGameMode != 3u ||
        flightTimingMode != static_cast<unsigned int>(g_viewMode)) {
        flightTiming = {};
        flightTimingMode = static_cast<unsigned int>(g_viewMode);
    }
    if (nativeSceneMode && g_sceneGameMode == 3u) {
        ++flightTiming.frames;
        flightTiming.totalRender += g_profileRenderUs;
        flightTiming.maxRender = std::max(flightTiming.maxRender, g_profileRenderUs);
        flightTiming.maxBuild = std::max(flightTiming.maxBuild, g_profileBuildUs);
        flightTiming.maxFieldLog = std::max(flightTiming.maxFieldLog, g_profileFieldStreamLogUs);
        flightTiming.over20 += g_profileRenderUs > 20000u;
        flightTiming.over25 += g_profileRenderUs > 25000u;
        flightTiming.over30 += g_profileRenderUs > 30000u;
        flightTiming.overDeadline += g_profileRenderUs > 33333u;
        flightTiming.rebuilds += g_liveTownStaticRebuilt;
#if LAGI_FIELD_SUBDIV_CACHE && LAGI_FIELD_CACHE_TRACE
        auto& sc=flightTiming.subdiv;
        sc.positionCandidates+=g_fieldSubdivCounters.positionCandidates;
        sc.positionReused+=g_fieldSubdivCounters.positionReused;
        sc.positionWrites+=g_fieldSubdivCounters.positionWrites;
        sc.uvSlotHits+=g_fieldSubdivCounters.uvSlotHits;
        sc.uvPrefixSkipped+=g_fieldSubdivCounters.uvPrefixSkipped;
        sc.uvPrefixAudits+=g_fieldSubdivCounters.uvPrefixAudits;
        sc.uvPrefixFaults+=g_fieldSubdivCounters.uvPrefixFaults;
        sc.positionPrefixReused+=g_fieldSubdivCounters.positionPrefixReused;
        sc.uvTemplateHits+=g_fieldSubdivCounters.uvTemplateHits;
        sc.uvTemplateMisses+=g_fieldSubdivCounters.uvTemplateMisses;
        sc.uvWrites+=g_fieldSubdivCounters.uvWrites;
        sc.topologyQuads+=g_fieldSubdivCounters.topologyQuads;
        flightTiming.subdivBuildUs+=g_profilePrepareSubdivBuildUs;
        flightTiming.payloadUs+=g_profileGouraudPayloadUs;
#endif
        if (flightTiming.frames == 120u) {
#if LAGI_FIELD_SUBDIV_CACHE && LAGI_FIELD_CACHE_TRACE
            logging::writef("[FieldSubdivWindow] frame=%llu mode=%u frames=%u candidates=%u reused=%u writes=%u "
                "uvSlotHits=%u uvTemplateHits=%u uvTemplateMisses=%u uvWrites=%u topologyQuads=%u "
                "uvPrefixSkipped=%u uvPrefixAudits=%u uvPrefixFaults=%u positionPrefixReused=%u "
                "subBuildUs=%llu payloadUs=%llu slots=%u\n",
                static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                flightTimingMode,flightTiming.frames,sc.positionCandidates,sc.positionReused,sc.positionWrites,
                sc.uvSlotHits,sc.uvTemplateHits,sc.uvTemplateMisses,sc.uvWrites,sc.topologyQuads,
                sc.uvPrefixSkipped,sc.uvPrefixAudits,sc.uvPrefixFaults,sc.positionPrefixReused,
                static_cast<unsigned long long>(flightTiming.subdivBuildUs),
                static_cast<unsigned long long>(flightTiming.payloadUs),
                static_cast<unsigned>(g_fieldSubdivPositionSlots.size()));
#endif
            logging::writef(
                "[FlightTimingWindow] mode=%u frames=%u mean=%uus max=%uus "
                "over20=%u over25=%u over30=%u over33333=%u "
                "maxBuild=%uus rebuilds=%u maxFieldLog=%uus rendererOnly=1 frame=%llu scene=%u processUs=%llu\n",
                flightTimingMode, flightTiming.frames,
                static_cast<unsigned int>(flightTiming.totalRender / flightTiming.frames),
                flightTiming.maxRender, flightTiming.over20, flightTiming.over25,
                flightTiming.over30, flightTiming.overDeadline,
                flightTiming.maxBuild, flightTiming.rebuilds, flightTiming.maxFieldLog,
                static_cast<unsigned long long>(azel_bridge::published_frame_number()),
                unsigned(g_sceneGameMode),static_cast<unsigned long long>(sceKernelGetProcessTimeWide()));
            flightTiming = {};
        }
    }
    // Capture menu-state transitions as well as the existing heartbeat; short
    // Map visits must not disappear between two ordinary-menu samples.
    static unsigned previousPerfMenu = ~0u;
    const unsigned perfMenu = (g_vdp2MenuId & 0xFFFFu) |
        (g_vdp2SaveLayout ? 0x10000u : 0u) |
        (lagi::menuNbg2Supported(g_menuNbg2) ? 0x20000u : 0u);
    const bool perfMenuChanged = perfMenu != previousPerfMenu;
    previousPerfMenu = perfMenu;
    static unsigned slowMenuSampleBudget = 4;
    if (perfMenuChanged) slowMenuSampleBudget = 4;
    const bool slowMenuSample = nativeMenuFrame && g_profileRenderUs > 33333u && slowMenuSampleBudget;
    if (slowMenuSample) --slowMenuSampleBudget;
    // UI-only Map/status frames legitimately publish no world submissions.
    // Profiling must follow the same menu validity rule as presentation.
    if ((nativeSceneMode || nativeMenuFrame) &&
        (((scenePerfHeartbeat++ % 60u) == 0u) || perfMenuChanged || slowMenuSample)) {
        logging::writef(
            "[ScenePerf] build=%uus scan=%u cache=%u obj=%u edge=%u upload=%u "
            "light=%u primaryTests=%u primaryReuses=%u transientMax=%u transientPolys=%u transientTests=%u transientHits=%u transientReuses=%u gourPrep=%u gourPayload=%u gourBucket=%u "
            "gourIndex=%u gourDraw=%u clear=%u begin=%u submit=%u compose=%u "
            "cpuprep=%u gxmwait=%u gxmend=%u gxmfinish=%u "
            "render=%u polys=%u verts=%u "
            "staticRebuilt=%u rbgEnabled=%u rbgPrep=%uus rbgResolve=%uus nbg0Resolve=%uus rbgRawBytes=%u "
            "menuBackingDecode=%u menuTextDecode=%u menuSubmit=%u menuTransfer=%u "
            "menuId=%u saveLayout=%u menuNbg2=%u menuRaster=rows-v1 tasks=%u uiOnly=%u slowSample=%u "
            "positionSync=%u positionSyncVerts=%u positionSyncLegacyVerts=%u submissions=%u "
            "spriteDraws=%u spriteWorldTagged=%u spriteShaded=%u spriteBboxPixels=%llu "
            "spriteCacheHits=%u spriteCacheMisses=%u spritePaletteRefresh=%u spriteSlotSkips=%u gpuSerialized=%u "
            "subdivShadeReused=%u subdivShadeWritten=%u lineMode=%u lineMapPlan=%u lineMapExpand=%u lineMapUpload=%u lineMapReuse=%u\n",
            g_profileBuildUs,
            g_profileBuildScanUs,
            g_profileBuildCacheUs,
            g_profileObjectAppendUs,
            g_profileBuildEdgeUs,
            g_profileBuildUploadUs,
            g_profileLightingUs,
            g_profilePrimaryCornerTests,
            g_profilePrimaryCornerReuses,
            g_profileTransientMaxPerPolygon,
            g_profileTransientLitPolygons,
            g_profileTransientCornerTests,
            g_profileTransientCornerHits,
            g_profileTransientCornerReuses,
            g_profileGouraudPrepUs,
            g_profileGouraudPayloadUs,
            g_profileGouraudBucketUs,
            g_profileGouraudIndexUs,
            g_profileGouraudDrawUs,
            g_profileClearUs,
            g_profileBeginSceneUs,
            g_profileSubmitUs,
            g_profileComposeUs,
            g_profileRenderCpuPrepUs,
            g_profileGxmWaitUs,
            g_profileGxmEndSceneUs,
            g_profileGxmFinishUs,
            g_profileRenderUs,
            static_cast<unsigned>(g_sceneCpuMesh.polygonRecords.size()),
            static_cast<unsigned>(g_sceneCpuMesh.vertices.size()),
            g_liveTownStaticRebuilt ? 1u : 0u,
            g_sceneRbg0Enabled ? 1u : 0u,
            g_profileRbgPrepareUs,
            g_profileRbgResolveUs,
            g_profileNbg0ResolveUs,
            g_profileRbgRawUpdatedBytes,
            g_profileMenuBackingDecodeUs,
            g_profileMenuTextDecodeUs,
            g_profileMenuSubmitUs,
            g_profileMenuTransferUs,
            static_cast<unsigned>(g_vdp2MenuId),
            g_vdp2SaveLayout ? 1u : 0u,
            lagi::menuNbg2Supported(g_menuNbg2) ? 1u : 0u,
            g_profileTasksUs,
            nativeMenuFrame && !nativeSceneMode ? 1u : 0u,
            slowMenuSample ? 1u : 0u,
            g_profilePositionSyncUs,
            g_profilePositionSyncVertices,
            g_profilePositionSyncLegacyVertices,
            g_liveTownSubmissionCount,
            g_profileSprites.draws,g_profileSprites.worldTagged,g_profileSprites.shaded,
            static_cast<unsigned long long>(g_profileSprites.bboxPixels),
            g_profileSprites.cacheHits,g_profileSprites.cacheMisses,
            g_profileSprites.paletteRefreshes,g_profileSprites.slotSkips,g_gpuPassSample?1u:0u,
            g_profileSubdivShadeReusedQuads,g_profileSubdivShadeWrittenQuads,
            g_profileLineMode,g_profileLineMapPlanUs,g_profileLineMapExpandUs,g_profileLineMapUploadUs,g_profileLineMapReuse);
        if(battleCameraSample) {
            logging::writef("[BattleCameraPerf] frame=%llu lineMode=%u rowShader=%u dot=%.9g fixedValid=%u fixedDot=%08X "
                "poseValid=%u directView=%u deltaValid=%u frameDelta=%llu posDeltaSq=%.9g targetDeltaSq=%.9g "
                "pos=(%.6g,%.6g,%.6g) target=(%.6g,%.6g,%.6g)\n",
                static_cast<unsigned long long>(battleCameraFrame),g_profileLineMode,g_profileLineRowSpecial,
                double(g_profileLineDot),g_profileLineFixedValid,g_profileLineFixedDot,
                unsigned(battleCameraPoseValid),unsigned(g_nativeSceneViewValid),
                unsigned(battleCameraDeltaValid),static_cast<unsigned long long>(battleCameraFrameDelta),
                double(battleCameraPosDeltaSq),double(battleCameraTargetDeltaSq),
                double(g_townCameraPosition[0]),double(g_townCameraPosition[1]),double(g_townCameraPosition[2]),
                double(g_townCameraTarget[0]),double(g_townCameraTarget[1]),double(g_townCameraTarget[2]));
        }
    }

    drawViewerModeOverlay(colorBuffer,gxmPitch,g_viewMode);

    if (g_showThreadTimingOsd && roomAuthenticCameraMode) {
        char thread0[64], thread1[64], thread2[64], thread3[64];
        std::snprintf(
            thread0, sizeof(thread0),
            "GAME TASK %u WAIT %u",
            g_profileTasksUs,
            g_profileGameWaitUs);
        std::snprintf(
            thread1, sizeof(thread1),
            "REND PREP %u SUB %u",
            g_profileRenderCpuPrepUs,
            g_profileSubmitUs);
        std::snprintf(
            thread2, sizeof(thread2),
            "GPU WAIT %u PRES %u",
            g_profileGxmWaitUs,
            g_profilePresentUs);
        std::snprintf(
            thread3, sizeof(thread3),
            "REND TOTAL %u",
            g_profileRenderUs);

        const char* lines[4] = {thread0, thread1, thread2, thread3};
        constexpr int advance = 6;
        constexpr int xMargin = 8;
        constexpr int yStart = 8;
        constexpr int lineStep = 9;
        for (int line = 0; line < 4; ++line) {
            const int length =
                static_cast<int>(std::strlen(lines[line]));
            const int x = std::max(
                0,
                viewerRenderWidth() - xMargin - length * advance);
            const int y = yStart + line * lineStep;
            drawTextSmallToBuffer(
                colorBuffer, gxmPitch,
                x + 1, y + 1, lines[line], 0xFF000000u);
            drawTextSmallToBuffer(
                colorBuffer, gxmPitch,
                x, y, lines[line], 0xFFFFFFFFu);
        }
    }

    if (kShowTownDiagnostics) {
        drawTownInputOverlay(
            colorBuffer,
            gxmPitch,
            roomAuthenticCameraMode);
    }

    if (kShowTownDiagnostics && roomAuthenticFlatMode) {
        char perfLine[80];
        char cacheLine[80];
        char splitLine[80];

        std::snprintf(
            perfLine, sizeof(perfLine),
            "QUAD %u/%u DRAW %u",
            g_authFlatVisibleQuads,
            g_authFlatTotalQuads,
            g_authFlatDrawCalls);
        std::snprintf(
            cacheLine, sizeof(cacheLine),
            "SUB %u REBUILD %s BILL %s",
            g_liveTownSubmissionCount,
            g_liveTownStaticRebuilt ? "YES" : "NO",
            g_liveTownHasBillboards ? "YES" : "NO");
        std::snprintf(
            splitLine, sizeof(splitLine),
            "STATIC %u/%u BILL %u/%u",
            g_liveTownStaticSubmissionCount,
            g_liveTownStaticSubmittedPolygons,
            g_liveTownBillboardSubmissionCount,
            g_liveTownBillboardSubmittedPolygons);

        drawTextSmallToBuffer(
            colorBuffer, gxmPitch,
            8, 58,
            perfLine, 0xFFFFFFFFu);
        drawTextSmallToBuffer(
            colorBuffer, gxmPitch,
            8, 67,
            cacheLine, 0xFFFFFFFFu);
        drawTextSmallToBuffer(
            colorBuffer, gxmPitch,
            8, 76,
            splitLine, 0xFFFFFFFFu);
    }

    if (kShowTownDiagnostics && roomAuthenticCameraMode) {
        char timing0[80], timing1[80], timing2[80], timing3[80], timing4[80];
        char timing5[80], timing6[80], timing7[80], timing8[80];
        std::snprintf(
            timing0, sizeof(timing0),
            "US TASK %u BUILD %u LIGHT %u",
            g_profileTasksUs, g_profileBuildUs, g_profileLightingUs);
        std::snprintf(
            timing1, sizeof(timing1),
            "BUILD SCAN %u CACHE %u EDGE %u",
            g_profileBuildScanUs, g_profileBuildCacheUs, g_profileBuildEdgeUs);
        std::snprintf(
            timing2, sizeof(timing2),
            "EDGE COPY %u ANIM %u APP %u",
            g_profileEdgeCopyUs, g_profileEdgeAnimUs, g_profileEdgeAppendUs);
        std::snprintf(
            timing3, sizeof(timing3),
            "BUILD VAL %u UP %u SUB %u GXM %u",
            g_profileBuildValidateUs, g_profileBuildUploadUs,
            g_profileSubmitUs, g_profileGxmWaitUs);
        std::snprintf(
            timing4, sizeof(timing4),
            "US RENDER %u PRESENT %u",
            g_profileRenderUs, g_profilePresentUs);
        std::snprintf(
            timing5, sizeof(timing5),
            "GOUR PROJ %u PAY %u BUCKET %u",
            g_profileGouraudProjectUs,
            g_profileGouraudPayloadUs,
            g_profileGouraudBucketUs);
        std::snprintf(
            timing6, sizeof(timing6),
            "GOUR INDEX %u DRAW %u",
            g_profileGouraudIndexUs,
            g_profileGouraudDrawUs);
        std::snprintf(
            timing7, sizeof(timing7),
            "GOUR QUAD %u/%u PREP %u",
            g_profileGouraudVisibleQuads,
            g_profileGouraudTotalQuads,
            g_profileGouraudPrepUs);
        std::snprintf(
            timing8, sizeof(timing8),
            "OBJ APP %u MAT %u MISS %u",
            g_profileObjectAppendUs,
            g_profileObjectMaterialResolveUs,
            g_profileObjectMaterialCacheMisses);

        auto profileText = [colorBuffer, gxmPitch](
            int y, const char* text) {
            drawTextSmallToBuffer(
                colorBuffer, gxmPitch,
                9, y + 1, text, 0xFF000000u);
            drawTextSmallToBuffer(
                colorBuffer, gxmPitch,
                8, y, text, 0xFFFFFFFFu);
        };
        profileText(88, timing0);
        profileText(97, timing1);
        profileText(106, timing2);
        profileText(115, timing3);
        profileText(124, timing4);
        profileText(133, timing5);
        profileText(142, timing6);
        profileText(151, timing7);
        profileText(160, timing8);
    }

    if (g_showThreadTimingOsd) {
        const char* resolutionLabel =
            g_halfResolution ? "480X272 GXM" : "960X544 NATIVE";
        drawTextSmallToBuffer(
            colorBuffer,
            gxmPitch,
            17,
            viewerRenderHeight() - 11,
            resolutionLabel,
            0xFF000000u);
        drawTextSmallToBuffer(
            colorBuffer,
            gxmPitch,
            16,
            viewerRenderHeight() - 12,
            resolutionLabel,
            0xFFFFFFFFu);
    }

    SceDisplayFrameBuf fb{};
    fb.size = sizeof(fb);
    fb.base = colorBuffer;
    fb.pitch = gxmPitch;
    fb.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    fb.width = viewerRenderWidth();
    fb.height = viewerRenderHeight();

    const std::uint64_t presentStartUs = sceKernelGetProcessTimeWide();
    waitForPresentSlot(nativeSceneMode ? g_nativeFrameVblanks : 2u);
    const int displayResult=sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
    if(displayResult<0) {
        // Scanout still owns the old front buffer. In particular, do not
        // XOR the draw index or mark this publication presented.
        logging::writef("[NativeScenePresent] displayFailed=%08X\n",unsigned(displayResult));
        return;
    }
#if LAGI_NATIVE_CLEAR_TRIAL
    const unsigned priorVcount=g_lastPresentVcount;
#endif
    const int vblankResult=sceDisplayWaitVblankStart();
    if(spriteComposite && vblankResult>=0) {
        const bool retained=vdp1Frame.accept();
        if(g_sceneVdp1Control.control.request && retained)
            g_sceneVdp1Receipt.accepted=true;
    }
    markPresented();
    g_profilePresentUs = static_cast<unsigned int>(
        sceKernelGetProcessTimeWide() - presentStartUs);
#if LAGI_BATTLE_VFX_TRACE
    if(g_battleVfxMeasure && nativeSceneMode && vblankResult>=0) {
        const auto now=presentStartUs+g_profilePresentUs;
        const auto frame=azel_bridge::published_frame_number();
        const bool replayed=vdp1Frame.replayed();
        const bool direct=vdp1Frame.directRetained();
        const unsigned path=direct?2u:replayed?1u:0u;
        const bool intervalValid=battleVfx.valid && frame>battleVfx.lastFrame &&
            now>=battleVfx.lastUs;
        const unsigned intervalVblanks=intervalValid?g_lastPresentVcount-battleVfx.lastVcount:0u;
        const auto intervalUs=intervalValid?now-battleVfx.lastUs:0u;
        const bool viewDeltaValid=g_nativeSceneViewValid && battleVfx.viewValid;
        const bool viewChanged=viewDeltaValid &&
            std::memcmp(battleVfx.view,g_nativeSceneViewMatrix,sizeof(battleVfx.view))!=0;
        if(g_nativeSceneViewValid)std::memcpy(battleVfx.view,g_nativeSceneViewMatrix,sizeof(battleVfx.view));
        battleVfx.viewValid=g_nativeSceneViewValid;
        auto& b=battleVfx.buckets[path];
        ++b.frames;b.render+=g_profileRenderUs;b.finish+=g_profileGxmFinishUs;
        b.clear+=g_battleVfxClearUs;b.clearSkipped+=unsigned(g_battleVfxClearSkipped);b.replaySubmit+=battleVfxReplaySubmitUs;
        b.maxRender=std::max(b.maxRender,g_profileRenderUs);
        const bool late=intervalValid && intervalVblanks>g_nativeFrameVblanks;
        if(intervalValid) {
            ++b.intervals;b.late+=unsigned(late);
            b.maxVblanks=std::max(b.maxVblanks,intervalVblanks);b.intervalUs+=intervalUs;
        }
        const bool transition=!battleVfx.valid || path!=battleVfx.previousPath;
        const bool outlier=late || g_profileRenderUs>33333u;
        // Bounded detailed outliers/transitions plus one periodic sample.
        // Logging follows the measured interval, but can affect the next one.
        // Keep a separate budget for the late growth sequence; ordinary
        // battle deadline misses must not consume all replay diagnostics.
        auto& detailBudget=(path||battleVfx.previousPath)?
            battleVfx.replayDetailBudget:battleVfx.detailBudget;
        if((battleVfx.frames%60u)==0u || (detailBudget && (transition||outlier))) {
            if(detailBudget && (transition||outlier))--detailBudget;
            logging::writef("[BattleVfxPerf] frame=%llu epoch=%llu request=%llu replay=%u receipt=%u direct=%u retained=%u "
                "intervalValid=%u boundary=%u gap=%llu vblanks=%u target=%u intervalUs=%llu "
                "render=%u tasks=%u publish=%u prep=%u finish=%u present=%u "
                "historyBegin=%u clear=%u clearSkipped=%u replaySubmit=%u composite=%u lineMode=%u rowShader=%u "
                "sprites=%u bbox=%llu polys=%u viewDeltaValid=%u viewChanged=%u "
                "queueUs=%llu preRenderUs=%llu postRenderUs=%llu osd=%u presentedUs=%llu\n",
                static_cast<unsigned long long>(frame),
                static_cast<unsigned long long>(g_sceneVdp1Control.control.epoch),
                static_cast<unsigned long long>(g_sceneVdp1Control.control.request),
                unsigned(replayed),unsigned(g_sceneVdp1Receipt.accepted),unsigned(direct),unsigned(vdp1Frame.retained()),
                unsigned(intervalValid),unsigned(intervalValid&&transition),
                static_cast<unsigned long long>(intervalValid?frame-battleVfx.lastFrame:0u),
                intervalVblanks,g_nativeFrameVblanks,static_cast<unsigned long long>(intervalUs),
                g_profileRenderUs,g_profileTasksUs,g_profileFramePublishUs,g_profileRenderCpuPrepUs,
                g_profileGxmFinishUs,g_profilePresentUs,g_battleVfxHistoryBeginUs,g_battleVfxClearUs,
                unsigned(g_battleVfxClearSkipped),battleVfxReplaySubmitUs,unsigned(spriteComposite),g_profileLineMode,g_profileLineRowSpecial,
                g_profileSprites.draws,static_cast<unsigned long long>(g_profileSprites.bboxPixels),
                static_cast<unsigned>(g_sceneCpuMesh.polygonRecords.size()),unsigned(viewDeltaValid),unsigned(viewChanged),
                static_cast<unsigned long long>(g_battleVfxQueuedUs && g_battleVfxWakeUs>=g_battleVfxQueuedUs?g_battleVfxWakeUs-g_battleVfxQueuedUs:0u),
                static_cast<unsigned long long>(g_battleVfxQueuedUs && renderStartUs>=g_battleVfxWakeUs?renderStartUs-g_battleVfxWakeUs:0u),
                static_cast<unsigned long long>(presentStartUs-renderStartUs-g_profileRenderUs),
                unsigned(g_showThreadTimingOsd),static_cast<unsigned long long>(now));
        }
        battleVfx.valid=true;battleVfx.previousPath=path;
        battleVfx.lastFrame=frame;battleVfx.lastUs=now;battleVfx.lastVcount=g_lastPresentVcount;
        if(++battleVfx.frames==60u) {
            for(unsigned i=0;i<3;++i) {
                const auto& totals=battleVfx.buckets[i];
                if(!totals.frames)continue;
                logging::writef("[BattleVfxWindow] endFrame=%llu replay=%u direct=%u retained=%u frames=%u intervals=%u late=%u maxVblanks=%u "
                    "renderTotal=%llu maxRender=%u finishTotal=%llu clearTotal=%llu clearSkipped=%u replaySubmitTotal=%llu intervalTotalUs=%llu\n",
                    static_cast<unsigned long long>(frame),unsigned(i==1),unsigned(i==2),unsigned(i!=0),totals.frames,totals.intervals,totals.late,totals.maxVblanks,
                    static_cast<unsigned long long>(totals.render),totals.maxRender,
                    static_cast<unsigned long long>(totals.finish),static_cast<unsigned long long>(totals.clear),totals.clearSkipped,
                    static_cast<unsigned long long>(totals.replaySubmit),static_cast<unsigned long long>(totals.intervalUs));
            }
            battleVfx.frames=0;
            for(auto& totals:battleVfx.buckets)totals={};
        }
    } else battleVfx.valid=battleVfx.viewValid=false;
#endif
#if LAGI_NATIVE_CLEAR_TRIAL
    // Same publication and completed display interval, no extra GPU drains.
    static std::uint64_t lastMark=0,lastPublication=0;
    static unsigned lastMode=0,lastArea=0;
    const auto mark=presentStartUs+g_profilePresentUs;
    const unsigned area=g_sceneGameMode==3u?g_flightTimingContext.area:0;
    const bool paced=clearEligible && transferUsed &&
        vblankResult>=0 && g_nativeFrameVblanks==2u;
    if(paced && lastMark && clearPublication==lastPublication+1 &&
       lastMode==g_sceneGameMode && lastArea==area && clearPublication%5==2){
        logging::writef("[ClearPace] pub=%llu mode=%u area=%u sub=%u composite=%u overlap=%u ticks=%u "
            "interval=%llu pre=%llu render=%u post=%llu present=%u clear=%u wait=%u light=%u "
            "build=%u submit=%u finish=%u tasks=%u publish=%u visible=%u polys=%u tests=%u "
            "sprites=%u bbox=%llu rbg=%u\n",
            clearPublication,unsigned(g_sceneGameMode),area>>16,area&65535u,unsigned(spriteComposite),unsigned(litDuringClear),
            unsigned(g_lastPresentVcount-priorVcount),static_cast<unsigned long long>(mark-lastMark),
            static_cast<unsigned long long>(renderStartUs-lastMark),g_profileRenderUs,
            static_cast<unsigned long long>(presentStartUs-renderStartUs-g_profileRenderUs),
            g_profilePresentUs,g_profileClearUs,clearWaitUs,g_profileLightingUs,
            g_profileBuildUs,g_profileSubmitUs,g_profileGxmFinishUs,g_profileTasksUs,
            g_profileFramePublishUs,g_profileGouraudVisibleQuads,unsigned(g_sceneCpuMesh.polygonRecords.size()),
            g_profilePrimaryCornerTests,g_profileSprites.draws,
            static_cast<unsigned long long>(g_profileSprites.bboxPixels),g_profileRbgResolveUs);
    }
    lastMark=paced?mark:0;
    lastPublication=clearPublication;lastMode=g_sceneGameMode;lastArea=area;
#endif
    recordFlightPresentation(
        nativeSceneMode && g_sceneGameMode == 3u,
        presentStartUs + g_profilePresentUs,
        static_cast<unsigned int>(
            presentStartUs - renderStartUs - g_profileRenderUs));

    // The buffer just queued is now front; draw the next frame into the
    // opposite GXM surface so scanout and rendering never touch the same
    // memory concurrently.
    g_gxmDrawBuffer ^= 1;
}

static int renderThreadMain(SceSize, void*)
{
    while (true) {
        if (sceKernelWaitSema(g_renderFrameReadySema, 1, nullptr) < 0)
            break;
        if (!g_renderThreadRunning)
            break;
#if LAGI_BATTLE_VFX_TRACE
        g_battleVfxWakeUs=sceKernelGetProcessTimeWide();
#endif

        if (g_renderStartupFrame < 3)
            logging::writef(
                "[RenderFrame] %u begin\n",
                g_renderStartupFrame);

        // Azel-side invalidation callbacks only publish atomic requests.
        // Consume them here, on LagiRender, before any movie/scene renderer
        // can observe the affected material, static-range, or GPU state.
#if LAGI_FIELD_CACHE_TRACE
        g_fieldPrepareFrame={};
#endif
        applyPendingRendererInvalidation();

        if (!g_debugVisible)
            renderBasicWingViewer();
        if (g_renderStartupFrame < 3)
            logging::writef(
                "[RenderFrame] %u end\n",
                g_renderStartupFrame);
        ++g_renderStartupFrame;

        // The published bridge/presentation state may now be overwritten by
        // the game thread for the next completed frame.
        sceKernelSignalSema(g_renderFrameFreeSema, 1);
    }
    recordFlightPresentation(false, 0u);
    return 0;
}

void begin_frame()
{
    if (!g_debugVisible) {
        // Controller state belongs to the game thread. Only the selected view
        // is copied into the next published render frame.
        static constexpr int kSceneModes[] = {7, 8, 11, 9, 10, 12};
        static constexpr int kFieldModes[] = {7, 18, 19, 8, 11, 9, 10, 12};
        const bool field = g_pendingSceneGameMode == 3u;
        const int* modes = field ? kFieldModes : kSceneModes;
        constexpr int kFieldModeCount = int(sizeof(kFieldModes) / sizeof(kFieldModes[0]));
        const int kModeCount = field ? kFieldModeCount : int(sizeof(kSceneModes) / sizeof(kSceneModes[0]));
        int sceneModeIndex = 0;
        for (int i = 0; i < kModeCount; ++i)
            if (g_pendingViewMode == modes[i])
                sceneModeIndex = i;

        if (input::prev_mode_pressed())
            sceneModeIndex = (sceneModeIndex + kModeCount - 1) % kModeCount;
        if (input::next_mode_pressed())
            sceneModeIndex = (sceneModeIndex + 1) % kModeCount;
        g_pendingViewMode = modes[sceneModeIndex];
        return;
    }

    fill(0xFF000000u);

    if (g_gxmProbeAttempted && g_viewerReady) {
        // Start+Select exposes the retained bring-up/status screen without
        // stopping the Azel task graph. The game continues to simulate while
        // this CPU-side diagnostic framebuffer is presented.
        drawTextSmall(40, 18, "LAGI DEBUG STATUS", 0xFFFFFFFFu);
        drawTextSmall(
            40, 34,
            "START+SELECT: RETURN   SELECT: PERFORMANCE OSD",
            0xFFB0B0B0u);

        for (int i = 0; i < g_statusCount; ++i) {
            const int column = i / kStatusRowsPerColumn;
            const int row = i % kStatusRowsPerColumn;
            if (column >= 2)
                break;
            drawTextSmall(
                kStatusColumnX[column],
                58 + row * kStatusLineHeight,
                g_status[i].text,
                g_status[i].color);
        }
        return;
    }

    // Normal startup presentation stays intentionally minimal. Detailed boot
    // status is still collected/logged, but the user sees only a black screen
    // with a small loading indicator until the first completed town frame is
    // handed to GXM. That first frame is itself held black by TwnFadeIn state.
    drawFrontendLoading();
}


static void launcherPixel(int x, int y, std::uint32_t color)
{
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight) return;
    if (g_frameBuffer[g_drawBuffer])
        g_frameBuffer[g_drawBuffer][y * kPitch + x] = color;
}

static void launcherRect(int x, int y, int w, int h, std::uint32_t color)
{
    for (int yy = std::max(0, y); yy < std::min(kHeight, y + h); ++yy)
        for (int xx = std::max(0, x); xx < std::min(kWidth, x + w); ++xx)
            launcherPixel(xx, yy, color);
}

static void launcherRing(int cx, int cy, int r, int thickness,
                         std::uint32_t color)
{
    const int outer = r * r;
    const int inner = (r - thickness) * (r - thickness);
    for (int dy = -r; dy <= r; ++dy)
        for (int dx = -r; dx <= r; ++dx) {
            const int d2 = dx * dx + dy * dy;
            if (d2 <= outer && d2 >= inner)
                launcherPixel(cx + dx, cy + dy, color);
        }
}


struct LauncherSprite {
    unsigned width = 0, height = 0;
    std::vector<std::uint32_t> rgba;
};

static LauncherSprite g_launcherSprites[19];
static bool g_launcherAssetsChecked = false;
static bool g_launcherAssetsReady = false;
static constexpr const char* kLauncherSpriteNames[10] = {
    "background", "outer_frame", "radial", "gold", "ivory",
    "missing", "highlight", "row", "info", "legend"
};
static constexpr const char* kLauncherSymbolNames[5] = {
    "status_o", "status_x", "control_cross", "control_dpad", "control_lstick"
};

static bool launcherLoadSprite(LauncherSprite& sprite, const char* name)
{
    char path[160];
    std::snprintf(path, sizeof(path), "app0:frontend/%s.rgba", name);
    FILE* f = std::fopen(path, "rb");
    if (!f) {
        // Preserve older installs and quick VitaShell asset overrides.
        std::snprintf(path, sizeof(path), "ux0:data/lagi/frontend/%s.rgba", name);
        f = std::fopen(path, "rb");
    }
    if (!f) return false;
    std::uint32_t dimensions[2]{};
    const bool headerOk = std::fread(dimensions, sizeof(dimensions), 1, f) == 1;
    if (!headerOk || dimensions[0] == 0 || dimensions[1] == 0 ||
        dimensions[0] > 960 || dimensions[1] > 544) {
        std::fclose(f);
        return false;
    }
    sprite.width = dimensions[0];
    sprite.height = dimensions[1];
    const std::size_t count = static_cast<std::size_t>(sprite.width) * sprite.height;
    sprite.rgba.resize(count);
    const bool readOk = std::fread(sprite.rgba.data(), sizeof(std::uint32_t), count, f) == count;
    std::fclose(f);
    if (!readOk) sprite.rgba.clear();
    return readOk;
}

static bool launcherLoadAssets()
{
    if (!g_launcherAssetsChecked) {
        g_launcherAssetsChecked = true;
        g_launcherAssetsReady = true;
        for (int i = 0; i < 10; ++i) {
            if (!launcherLoadSprite(g_launcherSprites[i], kLauncherSpriteNames[i])) {
                logging::writef("[DiscSelector] missing/bad launcher asset %s\\n", kLauncherSpriteNames[i]);
                g_launcherAssetsReady = false;
                break;
            }
        }
        if (g_launcherAssetsReady) {
            for (int i = 0; i < 5; ++i) {
                if (!launcherLoadSprite(g_launcherSprites[14 + i], kLauncherSymbolNames[i])) {
                    logging::writef("[DiscSelector] missing/bad launcher symbol %s\n",
                        kLauncherSymbolNames[i]);
                    g_launcherAssetsReady = false;
                    break;
                }
            }
        }
        if (g_launcherAssetsReady) {
            for (int i = 0; i < 4; ++i) {
                char name[16];
                std::snprintf(name, sizeof(name), "disc_%d", i + 1);
                if (launcherLoadSprite(g_launcherSprites[10 + i], name)) {
                    logging::writef("[DiscSelector] %s loaded %ux%u\\n", name,
                        g_launcherSprites[10 + i].width,
                        g_launcherSprites[10 + i].height);
                } else {
                    logging::writef(
                        "[DiscSelector] %s missing/invalid (expected frontend/%s.rgba, "
                        "8-byte LE width/height + RGBA8888; maximum 960x544); "
                        "using fallback\\n", name, name);
                }
            }
            logging::writef("[DiscSelector] textured launcher assets loaded\\n");
        }
    }
    return g_launcherAssetsReady;
}

static void launcherBlit(int asset, int dstX, int dstY, int drawHeight = 0)
{
    const LauncherSprite& s = g_launcherSprites[asset];
    std::uint32_t* dst = g_frameBuffer[g_drawBuffer];
    if (!dst || s.rgba.empty()) return;
    if (drawHeight <= 0) drawHeight = static_cast<int>(s.height);
    for (int y = 0; y < drawHeight; ++y) {
        const int sourceY = y * static_cast<int>(s.height) / drawHeight;
        const int dy = dstY + y;
        if (dy < 0 || dy >= kHeight) continue;
        for (int x = 0; x < static_cast<int>(s.width); ++x) {
            const int dx = dstX + x;
            if (dx < 0 || dx >= kWidth) continue;
            const std::uint32_t color = s.rgba[sourceY * s.width + x];
            const unsigned a = color >> 24;
            if (!a) continue;
            std::uint32_t& pixel = dst[dy * kPitch + dx];
            if (a == 255) {
                pixel = color;
            } else {
                const unsigned inv = 255 - a;
                const unsigned g = (((color >> 8) & 255u) * a +
                    ((pixel >> 8) & 255u) * inv) / 255u;
                // Separate 8-bit channels: no carry between neighboring channels.
                const unsigned r = (((color) & 255u) * a +
                    ((pixel) & 255u) * inv) / 255u;
                const unsigned b = (((color >> 16) & 255u) * a +
                    ((pixel >> 16) & 255u) * inv) / 255u;
                pixel = 0xFF000000u | (b << 16) | (g << 8) | r;
            }
        }
    }
}


static void launcherBlitCentered(int asset, int centerX, int centerY,
                                int drawSize, bool goldTint = false)
{
    // Center on visible content, not the source file's padded canvas.
    const LauncherSprite& s = g_launcherSprites[asset];
    if (s.rgba.empty() || !s.width || !s.height) return;
    unsigned x0 = s.width, y0 = s.height, x1 = 0, y1 = 0;
    for (unsigned y = 0; y < s.height; ++y)
        for (unsigned x = 0; x < s.width; ++x)
            if ((s.rgba[y * s.width + x] >> 24) >= 20) {
                x0 = std::min(x0, x); y0 = std::min(y0, y);
                x1 = std::max(x1, x); y1 = std::max(y1, y);
            }
    if (x0 > x1 || y0 > y1) return;
    const unsigned extent = std::max(x1 - x0 + 1u, y1 - y0 + 1u);
    if (!extent) return;
    const int size = std::max(1, drawSize);
    std::uint32_t* dest = g_frameBuffer[g_drawBuffer];
    if (!dest) return;
    const int dx0 = centerX - size / 2;
    const int dy0 = centerY - size / 2;
    const int contentX = static_cast<int>((extent - (x1 - x0 + 1u)) / 2);
    const int contentY = static_cast<int>((extent - (y1 - y0 + 1u)) / 2);
    for (int y = 0; y < size; ++y) {
        const int py = dy0 + y;
        if (py < 0 || py >= kHeight) continue;
        for (int x = 0; x < size; ++x) {
            const int px = dx0 + x;
            if (px < 0 || px >= kWidth) continue;
            const int sx = static_cast<int>(x0) +
                (x + 1) * static_cast<int>(extent) / size - 1 - contentX;
            const int sy = static_cast<int>(y0) +
                (y + 1) * static_cast<int>(extent) / size - 1 - contentY;
            if (sx < static_cast<int>(x0) || sy < static_cast<int>(y0) ||
                sx > static_cast<int>(x1) || sy > static_cast<int>(y1))
                continue;
            std::uint32_t pixel = s.rgba[sy * s.width + sx];
            const unsigned a = pixel >> 24;
            if (!a) continue;
            if (goldTint) {
                const unsigned r0 = pixel & 255u;
                const unsigned g0 = (pixel >> 8) & 255u;
                const unsigned b0 = (pixel >> 16) & 255u;
                const unsigned intensity = (r0 * 3u + g0 * 5u + b0 * 2u) / 10u;
                const unsigned r = std::min(255u, intensity * 13u / 10u + 30u);
                const unsigned g = std::min(255u, intensity * 9u / 10u + 8u);
                const unsigned b = intensity / 5u;
                pixel = (a << 24) | (b << 16) | (g << 8) | r;
            }
            std::uint32_t& dst = dest[py * kPitch + px];
            const unsigned inv = 255u - a;
            const unsigned r = ((pixel & 255u) * a + (dst & 255u) * inv) / 255u;
            const unsigned g = (((pixel >> 8) & 255u) * a +
                                ((dst >> 8) & 255u) * inv) / 255u;
            const unsigned b = (((pixel >> 16) & 255u) * a +
                                ((dst >> 16) & 255u) * inv) / 255u;
            dst = 0xFF000000u | (b << 16) | (g << 8) | r;
        }
    }
}

// Uniformly scale the *whole* radial artwork about its socket center.
// Unlike shrinking individual medallions this keeps the four sockets and
// their connecting ring in register while clearing the upper/lower frame.
static void launcherBlitRadialFitted()
{
    const LauncherSprite& s = g_launcherSprites[2];
    std::uint32_t* dst = g_frameBuffer[g_drawBuffer];
    if (!dst || s.rgba.empty()) return;
    constexpr int cx = 266, cy = 255;
    constexpr int scalePercent = 87;
    for (unsigned y = 0; y < s.height; ++y) {
        const int dy = cy + (static_cast<int>(y) - cy) * scalePercent / 100;
        if (dy < 0 || dy >= kHeight) continue;
        for (unsigned x = 0; x < s.width; ++x) {
            const int dx = cx + (static_cast<int>(x) - cx) * scalePercent / 100;
            if (dx < 0 || dx >= kWidth) continue;
            const std::uint32_t color = s.rgba[y * s.width + x];
            const unsigned a = color >> 24;
            if (!a) continue;
            std::uint32_t& pixel = dst[dy * kPitch + dx];
            if (a == 255) { pixel = color; continue; }
            const unsigned inv = 255u - a;
            const unsigned r = ((color & 255u) * a + (pixel & 255u) * inv) / 255u;
            const unsigned g = (((color >> 8) & 255u) * a +
                                ((pixel >> 8) & 255u) * inv) / 255u;
            const unsigned b = (((color >> 16) & 255u) * a +
                                ((pixel >> 16) & 255u) * inv) / 255u;
            pixel = 0xFF000000u | (b << 16) | (g << 8) | r;
        }
    }
}

// Narrow right-hand plaques without squashing their rounded end caps.
// The left ornamental ring and the right tapered terminus retain original
// pixel dimensions; only the center bar is shortened.
// Present native-sized row artwork, preserving the PNG's transparency.
// Missing discs retain their informational row in neutral greyscale.
static void launcherBlitStatusRow(int dstX, int dstY, bool available)
{
    const LauncherSprite& sprite = g_launcherSprites[7];
    std::uint32_t* output = g_frameBuffer[g_drawBuffer];
    if (!output || sprite.rgba.empty()) return;
    for (unsigned y = 0; y < sprite.height; ++y) {
        const int py = dstY + static_cast<int>(y);
        if (py < 0 || py >= kHeight) continue;
        for (unsigned x = 0; x < sprite.width; ++x) {
            const int px = dstX + static_cast<int>(x);
            if (px < 0 || px >= kWidth) continue;
            std::uint32_t color = sprite.rgba[y * sprite.width + x];
            const unsigned alpha = color >> 24;
            if (!alpha) continue;
            if (!available) {
                const unsigned r = color & 255u;
                const unsigned g = (color >> 8) & 255u;
                const unsigned b = (color >> 16) & 255u;
                const unsigned grey = (77u * r + 150u * g + 29u * b) >> 8;
                color = (alpha << 24) | (grey << 16) | (grey << 8) | grey;
            }
            std::uint32_t& dst = output[py * kPitch + px];
            if (alpha == 255) { dst = color; continue; }
            const unsigned inv = 255u - alpha;
            const unsigned r = ((color & 255u) * alpha + (dst & 255u) * inv) / 255u;
            const unsigned g = (((color >> 8) & 255u) * alpha +
                                ((dst >> 8) & 255u) * inv) / 255u;
            const unsigned b = (((color >> 16) & 255u) * alpha +
                                ((dst >> 16) & 255u) * inv) / 255u;
            dst = 0xFF000000u | (b << 16) | (g << 8) | r;
        }
    }
}

static void launcherDrawDesignText(int x, int y, const char* text,
                                   std::uint32_t color, int cellWidth, int cellHeight)
{
    const auto& font = lagi::frontend::font();
    if (font.ready())
        font.drawScaled(g_frameBuffer[g_drawBuffer], kWidth, kHeight, kPitch,
                        x, y, text, cellWidth, cellHeight, color);
    else
        drawFrontendText(x, y, text, color);
}

static void launcherTextured(const bool available[4], int selected)
{
    // Static screens are identical until selection/availability changes.
    // Cache a completed frame so idle menu frames only copy one framebuffer.
    static std::vector<std::uint32_t> composed;
    static int previousSelection = -2;
    static unsigned previousMask = ~0u;
    unsigned mask = 0;
    for (int i = 0; i < 4; ++i)
        if (available[i]) mask |= 1u << i;
    if (selected == previousSelection && mask == previousMask &&
        composed.size() == static_cast<std::size_t>(kWidth * kHeight)) {
        std::memcpy(g_frameBuffer[g_drawBuffer], composed.data(), kFrameBytes);
        return;
    }
    launcherBlit(0, 0, 0);   // wallpaper
    launcherBlit(1, 0, 0);   // carved frame behind the radial socket rings
    // New full-panel radial atlas is authored at 960x544 and needs no
    // runtime resizing. Legacy 492px art remains supported until replaced.
    if (g_launcherSprites[2].width == static_cast<unsigned>(kWidth) &&
        g_launcherSprites[2].height == static_cast<unsigned>(kHeight))
        launcherBlit(2, 0, 0);
    else
        launcherBlitRadialFitted();
    // Positions measured from the actual mechanical sockets at native 960x544.
    // The 64px medallions fit the four inner circles of the radial artwork.
    static constexpr int nodeX[4] = {254, 406, 254, 102};
    static constexpr int nodeY[4] = {116, 265, 394, 265};
    const int rowX = 515;
    static constexpr int rowY[4] = {75, 150, 225, 300};
    // Populate only available entries; the radial nodes show locked state.
    for (int i = 0; i < 4; ++i) {
        // This list reports disc presence; selection is shown only by the
        // gold radial portrait. No opaque backing behind the oval aperture.
        launcherBlitStatusRow(rowX, rowY[i], available[i]);
        launcherBlit(available[i] ? 14 : 15, rowX + 25, rowY[i] + 10);
        char label[16];
        std::snprintf(label, sizeof(label), "DISC %d", i + 1);
        launcherDrawDesignText(rowX + 116, rowY[i] + 22, label,
                               available[i] ? 0xFFC0CED4u : 0xFF959595u, 10, 22);
        launcherDrawDesignText(rowX + 269, rowY[i] + 22,
                               available[i] ? "FOUND" : "NOT FOUND",
                               available[i] ? 0xFF65B7E3u : 0xFF959595u, 10, 22);
        // The same disc artwork is used for both states. Selected artwork
        // receives a gold tint, rather than swapping to a different emblem.
        // Unavailable discs reveal the radial artwork's empty sockets.
        if (available[i]) {
            const int icon = !g_launcherSprites[10 + i].rgba.empty()
                ? 10 + i : (i == 0 && selected == 0 ? 3 : 4);
            launcherBlitCentered(icon, nodeX[i], nodeY[i], 64,
                                selected == i && icon != 3);
        }
    }
    launcherBlit(8, 400, 370); // approved 560x155 plaque, authored 1:1
    launcherDrawDesignText(546, 417,
        selected >= 0 ? "CONTINUE FROM DISC " : "NO DISC FOUND",
        0xFFFFFFFFu, 10, 22);
    if (selected >= 0) {
        char digit[] = "1";
        digit[0] = static_cast<char>('1' + selected);
        launcherDrawDesignText(546 + 19 * 10, 417, digit,
                               0xFFFFFFFFu, 10, 22);
    }
    launcherBlit(16, 545, 453);
    launcherDrawDesignText(573, 455,
        selected >= 0 ? "LOAD DISC" : "ADD A CUE/BIN IMAGE",
        0xFFD2DDE1u, 8, 16);
    launcherBlit(17, 545, 472);
    launcherDrawDesignText(568, 474, "/", 0xFF9AABB4u, 8, 16);
    launcherBlit(18, 583, 472);
    launcherDrawDesignText(610, 474, "SELECT", 0xFFD2DDE1u, 8, 16);
    composed.assign(g_frameBuffer[g_drawBuffer],
                    g_frameBuffer[g_drawBuffer] + kWidth * kHeight);
    previousSelection = selected;
    previousMask = mask;
}

// GPU launcher presentation. Accepted CPU artwork composition is preparation
// only: immutable state textures eliminate selection-time rasterization.
struct LauncherGpuState {
    SceUID uid = -1;
    void* pixels = nullptr;
    SceGxmTexture texture{};
};
static LauncherGpuState g_launcherGpuStates[5]; // -1 (no selection), then 0..3
static LauncherGpuState g_launcherLoading;
static bool g_launcherEntered = false;
static azel::DebugTextureVertex* g_launcherGpuVertices = nullptr;
static std::uint16_t* g_launcherGpuIndices = nullptr;
static SceUID g_launcherGpuVertexUid = -1, g_launcherGpuIndexUid = -1;
static unsigned g_launcherGpuMask = ~0u;
static bool g_launcherGpuReady = false, g_launcherGpuFailed = false;
static int g_launcherGpuSelection = -1;

static void launcherReleaseGpu()
{
    if (g_probeContext) sceGxmFinish(g_probeContext);
    auto release = [](SceUID& uid, void*& pixels) {
        if (uid >= 0) {
            if (pixels) sceGxmUnmapMemory(pixels);
            sceKernelFreeMemBlock(uid);
        }
        uid = -1;
        pixels = nullptr;
    };
    for (auto& state : g_launcherGpuStates) {
        release(state.uid, state.pixels);
        state = {};
    }
    release(g_launcherLoading.uid, g_launcherLoading.pixels);
    g_launcherLoading = {};
    void* vertices = g_launcherGpuVertices;
    release(g_launcherGpuVertexUid, vertices);
    g_launcherGpuVertices = nullptr;
    void* indices = g_launcherGpuIndices;
    release(g_launcherGpuIndexUid, indices);
    g_launcherGpuIndices = nullptr;
    g_launcherGpuReady = false;
    g_launcherGpuMask = ~0u;
}

static bool launcherPrepareGpu(const bool available[4])
{
    if (g_launcherGpuFailed) return false;
    unsigned mask = 0;
    for (unsigned i = 0; i < 4; ++i) if (available[i]) mask |= 1u << i;
    if (g_launcherGpuReady && mask == g_launcherGpuMask) return true;
    const auto start = sceKernelGetProcessTimeWide();
    // Reuse Neptune's backend. No Azel task or native simulation is started.
    g_preserveLoadingScanout = true;
    show_game_presentation();
    g_preserveLoadingScanout = false;
    if (!g_viewerReady || !g_probeContext || !g_textureVertexProgram ||
        !g_textureFragmentProgram || !g_textureWvpParam ||
        !g_fadeFragmentProgram || !g_fadeVertices || !g_fadeIndices ||
        !g_sceneNbg0OverProgram || !g_vdp2InfoParam) {
        logging::writef("[DiscSelectorGXM] backend unavailable ready=%u context=%u textureVP=%u textureFP=%u fadeFP=%u overFP=%u info=%u\n",
            unsigned(g_viewerReady),unsigned(g_probeContext!=nullptr),
            unsigned(g_textureVertexProgram!=nullptr),unsigned(g_textureFragmentProgram!=nullptr),
            unsigned(g_fadeFragmentProgram!=nullptr),unsigned(g_sceneNbg0OverProgram!=nullptr),
            unsigned(g_vdp2InfoParam!=nullptr));
        g_launcherGpuFailed = true;
        g_debugVisible = true;
        g_probeDisplayingGxm = false;
        return false;
    }
    launcherReleaseGpu();
    g_launcherLoading.pixels = probeGpuAlloc(kFrameBytes, SCE_GXM_MEMORY_ATTRIB_READ,
        &g_launcherLoading.uid);
    if (g_launcherLoading.pixels) {
        std::memcpy(g_launcherLoading.pixels, g_frameBuffer[g_drawBuffer ^ 1], kFrameBytes);
        sceGxmTextureInitLinear(&g_launcherLoading.texture, g_launcherLoading.pixels,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8, kWidth, kHeight, 0);
        sceGxmTextureSetMinFilter(&g_launcherLoading.texture, SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMagFilter(&g_launcherLoading.texture, SCE_GXM_TEXTURE_FILTER_POINT);
    }
    g_launcherGpuVertices = static_cast<azel::DebugTextureVertex*>(probeGpuAlloc(
        4 * sizeof(azel::DebugTextureVertex), SCE_GXM_MEMORY_ATTRIB_READ,
        &g_launcherGpuVertexUid));
    g_launcherGpuIndices = static_cast<std::uint16_t*>(probeGpuAlloc(
        6 * sizeof(std::uint16_t), SCE_GXM_MEMORY_ATTRIB_READ,
        &g_launcherGpuIndexUid));
    bool ok = g_launcherGpuVertices && g_launcherGpuIndices;
    if (ok) {
        const azel::DebugTextureVertex vertices[4] = {
            {-1,1,0,0,0}, {1,1,0,1,0}, {1,-1,0,1,1}, {-1,-1,0,0,1}};
        const std::uint16_t indices[6] = {0,1,2,0,2,3};
        std::memcpy(g_launcherGpuVertices, vertices, sizeof(vertices));
        std::memcpy(g_launcherGpuIndices, indices, sizeof(indices));
    }
    for (int selection = -1; ok && selection < 4; ++selection) {
        if (selection == -1 && mask) continue;
        if (selection >= 0 && !available[selection]) continue;
        auto& state = g_launcherGpuStates[selection + 1];
        state.pixels = probeGpuAlloc(kFrameBytes, SCE_GXM_MEMORY_ATTRIB_READ, &state.uid);
        ok = state.pixels != nullptr;
        if (!ok) break;
        launcherTextured(available, selection);
        std::memcpy(state.pixels, g_frameBuffer[g_drawBuffer], kFrameBytes);
        ok = sceGxmTextureInitLinear(&state.texture, state.pixels,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8, kWidth, kHeight, 0) >= 0;
        if (ok) {
            sceGxmTextureSetMinFilter(&state.texture, SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetMagFilter(&state.texture, SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetUAddrMode(&state.texture, SCE_GXM_TEXTURE_ADDR_CLAMP);
            sceGxmTextureSetVAddrMode(&state.texture, SCE_GXM_TEXTURE_ADDR_CLAMP);
        }
    }
    if (!ok) {
        launcherReleaseGpu();
        g_launcherGpuFailed = true;
        g_debugVisible = true;
        g_probeDisplayingGxm = false;
        logging::writef("[DiscSelectorGXM] allocation failed; CPU fallback\n");
        return false;
    }
    g_launcherGpuMask = mask;
    g_launcherGpuReady = true;
    logging::writef("[DiscSelectorGXM] ready mask=%u prepareUs=%llu selectionCompose=0\n",
        mask, static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - start));
    return true;
}

static bool launcherDrawGpu(int selected, unsigned brightness, float loadingOpacity = 0.0f)
{
    if (!g_launcherGpuReady || selected < -1 || selected > 3 ||
        !g_launcherGpuStates[selected + 1].pixels) return false;
    const auto start = sceKernelGetProcessTimeWide();
    auto* surface = g_gxmDrawBuffer ? &g_probeColorSurface2 : &g_probeColorSurface;
    auto* sync = g_gxmDrawBuffer ? g_probeSync2 : g_probeSync;
    if (sceGxmBeginScene(g_probeContext, 0, g_probeRenderTarget,
            nullptr, nullptr, sync, surface, nullptr) < 0) return false;
    sceGxmSetDefaultRegionClipAndViewport(g_probeContext, kWidth - 1, kHeight - 1);
    sceGxmSetCullMode(g_probeContext, SCE_GXM_CULL_NONE);
    sceGxmSetFrontPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(g_probeContext, SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetFrontDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(g_probeContext, SCE_GXM_DEPTH_WRITE_DISABLED);
    const ViewerMat4 identity = viewerIdentity();
    sceGxmSetVertexProgram(g_probeContext, g_textureVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext, g_textureFragmentProgram);
    void* uniforms = nullptr;
    bool ok = sceGxmReserveVertexDefaultUniformBuffer(g_probeContext, &uniforms) >= 0 && uniforms;
    if (ok) {
        sceGxmSetUniformDataF(uniforms, g_textureWvpParam, 0, 16, identity.m);
        sceGxmSetFragmentTexture(g_probeContext, 0, &g_launcherGpuStates[selected + 1].texture);
        sceGxmSetVertexStream(g_probeContext, 0, g_launcherGpuVertices);
        ok = sceGxmDraw(g_probeContext, SCE_GXM_PRIMITIVE_TRIANGLES,
            SCE_GXM_INDEX_FORMAT_U16, g_launcherGpuIndices, 6) >= 0;
    }
    if (ok && loadingOpacity > 0.0f && g_launcherLoading.pixels) {
        // Premultiplied overlay: fade the actual loading pixels over the ready selector.
        sceGxmSetFragmentProgram(g_probeContext, g_sceneNbg0OverProgram);
        void* fragmentUniforms = nullptr;
        ok = sceGxmReserveFragmentDefaultUniformBuffer(g_probeContext, &fragmentUniforms) >= 0 && fragmentUniforms;
        if (ok) {
            const float info[4] = {loadingOpacity, 0.0f, 0.0f, 0.0f};
            sceGxmSetUniformDataF(fragmentUniforms, g_rgbaPresentInfo, 0, 4, info);
            sceGxmSetFragmentTexture(g_probeContext, 0, &g_launcherLoading.texture);
            ok = sceGxmDraw(g_probeContext, SCE_GXM_PRIMITIVE_TRIANGLES,
                SCE_GXM_INDEX_FORMAT_U16, g_launcherGpuIndices, 6) >= 0;
        }
    }
    if (ok && brightness < 255) {
        for (unsigned i = 0; i < 6; ++i) {
            g_fadeVertices[i].r = g_fadeVertices[i].g = g_fadeVertices[i].b = 0;
            g_fadeVertices[i].a = static_cast<unsigned char>(255 - brightness);
        }
        sceGxmSetVertexProgram(g_probeContext, g_probeVertexProgram);
        sceGxmSetFragmentProgram(g_probeContext, g_fadeFragmentProgram);
        uniforms = nullptr;
        ok = sceGxmReserveVertexDefaultUniformBuffer(g_probeContext, &uniforms) >= 0 && uniforms;
        if (ok) {
            sceGxmSetUniformDataF(uniforms, g_probeWvpParam, 0, 16, identity.m);
            sceGxmSetVertexStream(g_probeContext, 0, g_fadeVertices);
            ok = sceGxmDraw(g_probeContext, SCE_GXM_PRIMITIVE_TRIANGLES,
                SCE_GXM_INDEX_FORMAT_U16, g_fadeIndices, 6) >= 0;
        }
    }
    sceGxmEndScene(g_probeContext, nullptr, nullptr);
    // Explicit completion before scanout also protects shared fade vertices.
    sceGxmFinish(g_probeContext);
    if (!ok) return false;
    SceDisplayFrameBuf fb{};
    fb.size = sizeof(fb);
    fb.base = g_gxmDrawBuffer ? g_probeColorBuffer2 : g_probeColorBuffer;
    // GXM surfaces have padded rows, unlike the 960-pixel CPU/font surfaces.
    fb.pitch = kGxmPitch;
    fb.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    fb.width = kWidth; fb.height = kHeight;
    const int set = sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStart();
    g_gxmDrawBuffer ^= 1;
    if (set < 0) return false;
    if (selected != g_launcherGpuSelection) {
        logging::writef("[DiscSelectorGXM] selection=%d renderPresentUs=%llu\n", selected + 1,
            static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - start));
    }
    g_launcherGpuSelection = selected;
    g_launcherPresentedGxm = true;
    g_debugVisible = false; // launcher owns this present, end_frame must not queue CPU pixels
    return true;
}

// Capture the last presented launcher frame once, then darken it over thirty
// vblanks. Avoid re-compositing the large art textures during the fade.
void launcher_fade(int frame, int frames)
{
    if (g_launcherGpuReady && frames > 0) {
        const unsigned brightness = static_cast<unsigned>(
            std::max(0, frames - std::clamp(frame, 0, frames)) * 255 / frames);
        if (launcherDrawGpu(g_launcherGpuSelection, brightness)) {
            if (frame >= frames) {
                launcherReleaseGpu();
                // Hold the completed black GXM frame until native presentation.
                g_probeDisplayingGxm = true;
                g_debugVisible = false;
            }
            return;
        }
        // A failed GPU present must not strand the boot flow or leave the
        // CPU fade reading the last state prepared rather than the selection.
        bool available[4]{};
        for (unsigned i = 0; i < 4; ++i) available[i] = (g_launcherGpuMask & (1u << i)) != 0;
        launcherTextured(available, g_launcherGpuSelection);
        std::memcpy(g_frameBuffer[g_drawBuffer ^ 1], g_frameBuffer[g_drawBuffer], kFrameBytes);
        launcherReleaseGpu();
        g_launcherGpuFailed = true;
        g_probeDisplayingGxm = false;
        g_debugVisible = true;
        logging::writef("[DiscSelectorGXM] fade present failed; CPU fallback\n");
    }
    static std::vector<std::uint32_t> frozen;
    if (frames <= 0 || !g_frameBuffer[g_drawBuffer]) return;
    if (frame == 0 || frozen.size() != static_cast<std::size_t>(kWidth * kHeight)) {
        frozen.assign(g_frameBuffer[g_drawBuffer ^ 1],
                      g_frameBuffer[g_drawBuffer ^ 1] + kWidth * kHeight);
    }
    const unsigned brightness = static_cast<unsigned>(
        std::max(0, frames - std::min(frame, frames)) * 255 / frames);
    std::uint32_t* out = g_frameBuffer[g_drawBuffer];
    for (std::size_t i = 0; i < frozen.size(); ++i) {
        const std::uint32_t px = frozen[i];
        const unsigned r = (px & 255u) * brightness / 255u;
        const unsigned g = ((px >> 8) & 255u) * brightness / 255u;
        const unsigned b = ((px >> 16) & 255u) * brightness / 255u;
        out[i] = 0xFF000000u | r | (g << 8) | (b << 16);
    }
    if (frame == frames) frozen.clear();
}

void launcher_present(const bool available[4], int selected)
{
    if (launcherLoadAssets()) {
        if (launcherPrepareGpu(available)) {
            bool ok = true;
            if (!g_launcherEntered) {
                for (int frame = 0; ok && frame <= 30; ++frame)
                    ok = launcherDrawGpu(selected, 255, (30 - frame) / 30.0f);
                g_launcherEntered = ok;
            } else ok = launcherDrawGpu(selected, 255);
            if (ok) return;
        }
        launcherReleaseGpu();
        g_launcherGpuFailed = true;
        g_debugVisible = true;
        g_probeDisplayingGxm = false;
        launcherTextured(available, selected);
        return;
    }

    // Standalone pre-Azel presentation, in native 960x544 scanout space.
    // The eventual texture atlas can replace these fallback primitives.
    fill(0xFF080B0Du);
    const std::uint32_t bone = 0xFF9A9990u;
    const std::uint32_t bronze = 0xFF48403Au;
    const std::uint32_t dim = 0xFF484A49u;
    const std::uint32_t white = 0xFFE8E6DCu;
    const std::uint32_t green = 0xFF41DF52u;

    launcherRect(28, 26, 904, 4, bone);
    launcherRect(28, 514, 904, 4, bone);
    launcherRect(28, 42, 3, 458, bone);
    launcherRect(929, 42, 3, 458, bone);
    drawFrontendText(52, 55, "LAGI    SELECT DISC", white);

    // Radial mechanism: four disc positions around the central hub.
    launcherRing(268, 289, 170, 4, bronze);
    launcherRing(268, 289, 118, 5, bronze);
    launcherRing(268, 289, 74, 12, bone);
    launcherRing(268, 289, 48, 4, bronze);
    drawFrontendText(225, 284, "AZEL", white);
    const int nodeX[4] = {268, 418, 268, 118};
    const int nodeY[4] = {125, 289, 453, 289};
    for (int i = 0; i < 4; ++i) {
        const bool enabled = available[i];
        const bool active = enabled && selected == i;
        launcherRing(nodeX[i], nodeY[i], 41, 6,
                     enabled ? bone : dim);
        launcherRing(nodeX[i], nodeY[i], 31, 4,
                     active ? 0xFFB88B3Cu : bronze);
        char digit[2] = {static_cast<char>('1' + i), 0};
        drawFrontendText(nodeX[i] - 3, nodeY[i] - 3, digit,
                      active ? white : (enabled ? bone : dim));
    }

    launcherRect(530, 88, 370, 3, bone);
    for (int i = 0; i < 4; ++i) {
        const int y = 110 + i * 79;
        const bool enabled = available[i];
        const bool active = enabled && selected == i;
        launcherRect(535, y, 355, 62, active ? 0xFF41382Bu : bronze);
        launcherRect(535, y, 5, 62, active ? green : (enabled ? bone : dim));
        char name[] = "DISC 1";
        name[5] = static_cast<char>('1' + i);
        drawFrontendText(562, y + 14, name, active ? white : (enabled ? bone : dim));
        drawFrontendText(562, y + 35, enabled ? "AVAILABLE" : "NOT FOUND",
                      active ? green : dim);
    }

    launcherRect(530, 443, 370, 2, bone);
    drawFrontendText(540, 462, selected >= 0
        ? "CROSS: LOAD SELECTED DISC" : "NO VALID DISC IMAGES", white);
    drawFrontendText(540, 484, "DPAD: SELECT AVAILABLE DISC", bone);
}

void end_frame()
{
    if (g_launcherPresentedGxm) {
        g_launcherPresentedGxm = false;
        return;
    }
    if (!g_debugVisible)
        return;

    SceDisplayFrameBuf fb{};
    fb.size = sizeof(fb);
    fb.base = g_frameBuffer[g_drawBuffer];
    fb.pitch = kPitch;
    fb.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    fb.width = kWidth;
    fb.height = kHeight;

    sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStart();
    g_drawBuffer ^= 1;
}

// Private instantiations keep replay caches, sample cadence and outputs
// independent of the live lighting traversal.
struct TownLightingMetrics {
    unsigned tests=0,hits=0,maxTransient=0,lit=0,transient=0,transientHits=0,transientReuses=0;
};
#if LAGI_NATIVE_INDEXED_LIGHTING_AUDIT
#include "neptune_indexed_lighting.inc"
#endif
template<bool replay,bool collect=false>
static void traverseTownLighting(azel::SaturnGouraud555Quad* colors,
    const std::uint8_t* omitted,TownLightingMetrics& metrics)
{
#if LAGI_NATIVE_MODEL_WORK_AUDIT
    if constexpr(!replay)g_nativeModelWorkReady=false;
#endif
    metrics.tests = 0u;
    metrics.hits = 0u;
    metrics.maxTransient = 0u;
    metrics.lit = 0u;
    metrics.transient = 0u;
    metrics.transientHits = 0u;
    metrics.transientReuses = 0u;
    if (g_sceneCpuMesh.gouraud555.size() !=
            g_sceneCpuMesh.polygonRecords.size() ||
        g_liveTownPolygonLightIndices.size() !=
            g_sceneCpuMesh.polygonRecords.size())
        return;

#if LAGI_NATIVE_FRAME_CORNER_CACHE
    // Adjacent-frame slot audit, not a persistent cache or a proof of
    // object identity. Sample a pair every 120 traversals, outside the
    // per-corner loop. Count exact changes by input group.
    if constexpr(!replay) {
    struct PointKeyAudit {
        bool active=false;
        std::array<std::int32_t,26> words{};
    };
    static std::vector<PointKeyAudit> previousKeys;
    static unsigned pointKeyPhase=0;
    const unsigned keyPhase=pointKeyPhase++%120u;
    if(keyPhase==0u) {
        previousKeys.assign(g_liveTownLightStates.size(),{});
        for(std::size_t i=0;i<previousKeys.size();++i) {
            const auto& l=g_liveTownLightStates[i];
            auto& key=previousKeys[i];
            key.active=l.valid && l.additionalPointPerCorner && l.additionalLight.active;
            if(!key.active)continue;
            std::copy_n(l.additionalPointParams,5,key.words.begin());
            std::copy_n(l.additionalPointView,12,key.words.begin()+5);
            std::copy_n(l.modelBasis,9,key.words.begin()+17);
        }
    } else if(keyPhase==1u) {
        unsigned active=0,paired=0,same=0,pointChanged=0,rangeChanged=0;
        unsigned viewRotationChanged=0,viewTranslationChanged=0,basisChanged=0,commonView=0;
        const std::int32_t* firstView=nullptr;
        for(std::size_t i=0;i<g_liveTownLightStates.size();++i) {
            const auto& l=g_liveTownLightStates[i];
            if(!l.valid || !l.additionalPointPerCorner || !l.additionalLight.active)continue;
            ++active;
            if(!firstView)firstView=l.additionalPointView;
            commonView+=unsigned(std::equal(firstView,firstView+12,l.additionalPointView));
            if(i>=previousKeys.size() || !previousKeys[i].active)continue;
            ++paired;
            const auto& w=previousKeys[i].words;
            const bool p=!std::equal(w.begin(),w.begin()+3,l.additionalPointParams);
            const bool r=!std::equal(w.begin()+3,w.begin()+5,l.additionalPointParams+3);
            bool vr=false,vt=false;
            for(unsigned row=0;row<3;++row) {
                const auto first=w.begin()+5+row*4;
                vr|=!std::equal(first,first+3,l.additionalPointView+row*4);
                vt|=first[3]!=l.additionalPointView[row*4+3];
            }
            const bool b=!std::equal(w.begin()+17,w.end(),l.modelBasis);
            pointChanged+=unsigned(p);rangeChanged+=unsigned(r);
            viewRotationChanged+=unsigned(vr);viewTranslationChanged+=unsigned(vt);
            basisChanged+=unsigned(b);same+=unsigned(!(p||r||vr||vt||b));
        }
        logging::writef("[NativePointKeyAudit] publication=%llu scene=%u active=%u pairedSlots=%u same=%u point=%u range=%u viewRot=%u viewTrans=%u basis=%u commonView=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            unsigned(g_sceneGameMode),active,paired,same,pointChanged,rangeChanged,
            viewRotationChanged,viewTranslationChanged,basisChanged,commonView);
    }
    }
#endif
    const bool usePreparedVisibility =
        g_liveTownGouraudPrepValid &&
        g_liveTownGouraudPrepVertices == g_sceneCpuMesh.vertices.data() &&
        g_liveTownGouraudPrepPolygonCount ==
            g_sceneCpuMesh.polygonRecords.size() &&
        g_liveTownGouraudPrep.size() ==
            g_sceneCpuMesh.polygonRecords.size();

#if LAGI_NATIVE_MODEL_WORK_AUDIT
    const bool sampleModelWork=!replay && usePreparedVisibility && g_profileAppendSample &&
        g_viewMode==7 && (g_sceneGameMode==1u || g_sceneGameMode==2u) &&
        g_sceneSubmissionPolygonPrefix.has_value();
    if(sampleModelWork) {
        g_nativeModelWorkSlots.assign(g_sceneCpuMesh.polygonRecords.size(),{});
        g_nativeModelWorkPublication=azel_bridge::published_frame_number();
        g_nativeModelWorkReady=true;
    }
#endif
    float cameraForward[3] = {
        g_townCameraTarget[0] - g_townCameraPosition[0],
        g_townCameraTarget[1] - g_townCameraPosition[1],
        g_townCameraTarget[2] - g_townCameraPosition[2]};
    const float length = std::sqrt(
        cameraForward[0]*cameraForward[0] +
        cameraForward[1]*cameraForward[1] +
        cameraForward[2]*cameraForward[2]);
    if (length > 0.000001f)
        for (float& v : cameraForward) v /= length;

    // Match Azel GetDistanceFalloff(): m34_oneOverFarClip256 is derived
    // from the active scene's far clip. The old live path retained the Ruins
    // bring-up constant 0xF000, which is drastically too short for FLD_A3
    // (32.0 / 0x200000 raw) and pushed field polygons prematurely into the
    // darkest end of the falloff table.
    const float activeFar =
        g_nativeSceneFarPlane > 0.0f
            ? g_nativeSceneFarPlane
            : (g_staticRoomCpuReady &&
               g_staticRoomCpuMesh.cameraFar > 0.0f
                ? g_staticRoomCpuMesh.cameraFar
                : static_cast<float>(0xF000) / 65536.0f);
    const std::int64_t farRaw = std::max<std::int64_t>(
        1,
        static_cast<std::int64_t>(
            std::llround(activeFar * 65536.0f)));
    const std::int64_t oneOverFar =
        (static_cast<std::int64_t>(0x8000) << 16) / farRaw;
    const std::int64_t oneOverFar256 = oneOverFar << 8;
    const auto falloffIndexFromRaw = [&](std::int64_t rawDepth) {
        const std::int64_t viewDepth =
            std::max<std::int64_t>(0, rawDepth) << 8;
        const std::int64_t scaled = std::max<std::int64_t>(
            0, (viewDepth * oneOverFar256) >> 32);
        const int byteOffset =
            (static_cast<int>((scaled << 1) >> 8)) & ~7;
        return std::clamp(byteOffset >> 3, 0, 31);
    };
    auto falloffIndex = [&](std::size_t polygon) {
        const auto& v = g_sceneCpuMesh.vertices[polygon * 6u];
        float depth = 0.0f;
        if (g_nativeSceneViewValid) {
            depth =
                v.x * g_nativeSceneViewMatrix[8] +
                v.y * g_nativeSceneViewMatrix[9] +
                v.z * g_nativeSceneViewMatrix[10] +
                g_nativeSceneViewMatrix[11];
            depth = std::fabs(depth);
        } else {
            depth = std::fabs(
                (v.x - g_townCameraPosition[0]) * cameraForward[0] +
                (v.y - g_townCameraPosition[1]) * cameraForward[1] +
                (v.z - g_townCameraPosition[2]) * cameraForward[2]);
        }
        return falloffIndexFromRaw(
            static_cast<std::int64_t>(
                std::llround(depth * 65536.0f)));
    };

    std::uint32_t cachedFalloff[3]{0xFFFFFFFFu,0xFFFFFFFFu,0xFFFFFFFFu};
    std::int16_t falloffMap[32][3]{};
    bool haveFalloff = false;
    static bool reportedLiveLighting = false;
    // Hardware shot-light coverage diagnostic: first 24 frames with transient
    // sources; sample only every third frame and avoid per-polygon logs.
    static unsigned laserCoverageFrames=0;
    bool laserCoveragePresent=false;
    unsigned laserCoverageCandidates=0,laserCoverageRejected=0;
    unsigned laserCoverageCorners=0,laserCoverageFacing=0;
    unsigned laserCoverageQuantized=0,laserCoverageSaturated=0;
    int laserCoveragePeakDelta=0;
    // Bounded diagnostic only; no impact on native lighting arithmetic.
    // Eight samples over the first 32 point-lit frames, up to three polygons
    // per sampled frame. This spans the LCS pickup without flooding lagi.log.
    static unsigned pointTraceLitFrames = 0;
    unsigned pointTraceSamplesThisFrame = 0;
    bool pointTraceActiveThisFrame = false;

    // Adjacent polygons often submit the same authored vertex more than once.
    // A direct-mapped, frame-stamped cache reuses the complete native result
    // only for the identical light state, source slot, and float coordinates.
    // Slot four is reserved for the authored primary point source; transient
    // sources occupy slots zero through three.
    // Collisions merely cause a fresh evaluation; they cannot change color.
    struct TransientCornerCacheEntry {
        std::uint64_t frame = 0;
        std::uint32_t lightIndex = 0, sourceIndex = 0;
        std::uint32_t positionBits[3]{};
        lagi::AdditionalModelLight result{};
        bool accepted = false;
    };
    static std::array<TransientCornerCacheEntry, 4096> transientCornerCache{};
    static std::uint64_t transientCornerCacheFrame = 0;
    const std::uint64_t cacheFrame = ++transientCornerCacheFrame;
    // A light state is shared by its polygons. Its view/model rotation is
    // frame-invariant even though each corner has a different point delta.
#if LAGI_NATIVE_FRAME_CORNER_CACHE
    static lagi::NativeFrameCornerCache primaryCache;
    if constexpr(!collect)primaryCache.beginFrame(g_liveTownLightStates.size());
#elif LAGI_NATIVE_PRIMARY_CORNER_CACHE
    static lagi::NativePrimaryCornerCache primaryCache;
    primaryCache.beginFrame(g_liveTownLightStates.size());
#else
    static std::vector<lagi::PreparedPointCornerBasis> primaryCornerBasis;
    static std::vector<std::uint8_t> primaryCornerBasisReady;
    primaryCornerBasis.resize(g_liveTownLightStates.size());
    primaryCornerBasisReady.assign(g_liveTownLightStates.size(),0u);
#endif

#if LAGI_NATIVE_POINT_RANGE_REJECT
    std::size_t primaryRangeEnd=0;
    bool primaryRangeRejected=false;
    unsigned primaryRangeTests=0,primaryRangeRejects=0,primaryRangeSkipped=0;
#endif
    for (std::size_t p = 0;
         p < g_sceneCpuMesh.polygonRecords.size(); ++p) {
        if constexpr(replay && !collect)if(omitted[p])continue;
        if (usePreparedVisibility && !g_liveTownGouraudPrep[p].visible)
            continue;

        const auto& record = g_sceneCpuMesh.polygonRecords[p];
        const std::uint32_t lightIndex = g_liveTownPolygonLightIndices[p];
        const auto& light = g_liveTownLightStates[lightIndex];
        const unsigned mode = (record.lightingControl >> 8) & 3u;
#if LAGI_NATIVE_MODEL_WORK_AUDIT
        const unsigned requestsBefore=metrics.tests;
        const unsigned hitsBeforePolygon=metrics.hits;
#endif
        if constexpr(!collect)colors[p]={};
        if (light.transientLaserLightCount) {
            laserCoveragePresent=true;
            ++laserCoverageCandidates;
            if (!light.valid || mode==0u || record.lightingCount==0u)
                ++laserCoverageRejected;
        }
        if (!light.valid || mode == 0u || record.lightingCount == 0u)
            continue;
#if LAGI_NATIVE_POINT_RANGE_REJECT
        if constexpr(!collect)if(p>=primaryRangeEnd) {
            primaryRangeEnd=p+1;
            primaryRangeRejected=false;
            if(light.additionalPointPerCorner && light.additionalLight.active &&
                g_sceneCpuMesh.vertices.size()/6u==g_sceneCpuMesh.polygonRecords.size()) {
                // A contiguous span of one captured light state, not an
                // assumption that the model origin determines corner range.
                while(primaryRangeEnd<g_liveTownPolygonLightIndices.size() &&
                    g_liveTownPolygonLightIndices[primaryRangeEnd]==lightIndex)
                    ++primaryRangeEnd;
                // Avoid the bounds walk on small models or a known nearby
                // corner. Reject only when every corner is proven outside.
                if(primaryRangeEnd-p>=16u) {
                    const auto& first=g_sceneCpuMesh.vertices[p*6u];
                    const float xyz[3]={first.x,first.y,first.z};
                    if(std::isfinite(xyz[0]) && std::isfinite(xyz[1]) && std::isfinite(xyz[2])) {
                        std::int32_t pos[3],delta[3];
                        std::uint64_t squared;
                        lagi::native_corner_view_position(xyz,light.additionalPointView,pos);
                        if(!lagi::native_corner_broad_delta(pos,light.additionalPointParams,delta,squared)) {
                            ++primaryRangeTests;
                            lagi::NativePointWorldBounds bounds;
                            for(auto q=p;q<primaryRangeEnd;++q)
                                for(unsigned k:{0u,1u,2u,5u}) {
                                    const auto& v=g_sceneCpuMesh.vertices[q*6u+k];
                                    const float corner[3]={v.x,v.y,v.z};
                                    bounds.include(corner);
                                }
                            primaryRangeRejected=bounds.outside(light.additionalPointParams,
                                light.additionalPointView);
                            primaryRangeRejects+=unsigned(primaryRangeRejected);
                        }
                    }
                }
            }
        }
#endif
        if (light.transientLaserLightCount) {
            ++metrics.lit;
            metrics.maxTransient = std::max<unsigned int>(
                metrics.maxTransient,
                light.transientLaserLightCount);
        }

        if (!light.interpolatedFalloff && (!haveFalloff ||
            cachedFalloff[0] != light.falloff[0] ||
            cachedFalloff[1] != light.falloff[1] ||
            cachedFalloff[2] != light.falloff[2])) {
            cachedFalloff[0] = light.falloff[0];
            cachedFalloff[1] = light.falloff[1];
            cachedFalloff[2] = light.falloff[2];
            generateAzelFalloff(
                cachedFalloff[0], cachedFalloff[1], cachedFalloff[2],
                falloffMap);
            haveFalloff = true;
        }

        if (!replay && !reportedLiveLighting &&
            (light.vector[0] != 0 || light.vector[1] != 0 ||
             light.vector[2] != 0 || light.color[0] != 0 ||
             light.color[1] != 0 || light.color[2] != 0)) {
            logging::writef(
                "[SceneLight] active light vec=(%d,%d,%d) rgb=(%u,%u,%u) "
                "falloff=%08X/%08X/%08X\n",
                light.vector[0], light.vector[1], light.vector[2],
                static_cast<unsigned>(light.color[0]),
                static_cast<unsigned>(light.color[1]),
                static_cast<unsigned>(light.color[2]),
                static_cast<unsigned>(light.falloff[0]),
                static_cast<unsigned>(light.falloff[1]),
                static_cast<unsigned>(light.falloff[2]));
            reportedLiveLighting = true;
        }

        const int depthIndex = falloffIndex(p);
        const auto* falloffRow = lagi::native_falloff_row(
            light.interpolatedFalloff, falloffMap, static_cast<unsigned>(depthIndex));
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
        if constexpr(collect){
            g_gpuCorners.collect(p,mode,light,falloffRow);
            continue;
        }
#endif
        auto& out=colors[p];
        for (unsigned corner = 0; corner < 4u; ++corner) {
            const unsigned normalIndex = mode == 1u ? 0u : corner;
            if (normalIndex >= record.lightingCount)
                continue;

            // Native mode 1 uses the same normal and base colour at every
            // corner. With no per-corner point source, all four results are
            // identical, including falloff and RGB555 quantization.
            if (corner && mode == 1u &&
                !light.additionalPointPerCorner &&
                !light.transientLaserLightCount) {
                for (unsigned channel = 0; channel < 3u; ++channel)
                    out.corner[corner][channel] = out.corner[0][channel];
                continue;
            }

            const auto& lighting = record.lighting[normalIndex];
            const int dotProduct =
                static_cast<int>(lighting.normal[0]) * light.vector[0] +
                static_cast<int>(lighting.normal[1]) * light.vector[1] +
                static_cast<int>(lighting.normal[2]) * light.vector[2];

            int accum[3] = {
                falloffRow[0],
                falloffRow[1],
                falloffRow[2]};

            if (mode == 2u && lighting.hasColor) {
                for (unsigned channel = 0; channel < 3; ++channel)
                    accum[channel] += static_cast<std::int16_t>(
                        lighting.color[channel]);
            }

            if (dotProduct > 0 && !light.nativePrimaryPointPerCorner) {
                const int dotHi = static_cast<int>(
                    static_cast<std::uint32_t>(dotProduct) >> 16);

                // setLightVector_M stores packed RGB in reversed array order:
                // m_color[2]=R, m_color[1]=G, m_color[0]=B. Match
                // ComputeColorFromNormal exactly rather than treating the
                // captured array as natural RGB.
                accum[0] += static_cast<std::int16_t>(light.color[2]) * dotHi;
                accum[1] += static_cast<std::int16_t>(light.color[1]) * dotHi;
                accum[2] += static_cast<std::int16_t>(light.color[0]) * dotHi;
            }

            const bool pointTraceEligible = light.additionalLight.active;
            if (pointTraceEligible) pointTraceActiveThisFrame = true;
            const int beforePoint[3] = {accum[0], accum[1], accum[2]};
            if(light.additionalPointPerCorner && light.additionalLight.active) {
#if LAGI_NATIVE_POINT_RANGE_REJECT
                if(primaryRangeRejected) ++primaryRangeSkipped;
                else {
#endif
                ++metrics.tests;
                const auto& vtx=g_sceneCpuMesh.vertices[p*6u+(corner==3u?5u:corner)];
                const float world[3]={vtx.x,vtx.y,vtx.z};
#if LAGI_NATIVE_FRAME_CORNER_CACHE || LAGI_NATIVE_PRIMARY_CORNER_CACHE
                lagi::AdditionalModelLight cornerLight{};
                bool accepted=false;
                const auto scalar=[&]() {
                    const auto hitsBefore=primaryCache.hits;
                    accepted=primaryCache.evaluate(lightIndex,world,
                        light.additionalPointParams,light.additionalPointView,
                        light.modelBasis,light.additionalLight.color,cornerLight);
                    metrics.hits+=primaryCache.hits-hitsBefore;
                };
#if LAGI_NATIVE_INDEXED_LIGHTING_AUDIT
                if constexpr(replay) {
                    bool reused=false;
                    if(g_indexedLighting.lookup(p,corner,lightIndex,world,cornerLight,accepted,reused))
                        metrics.hits+=unsigned(reused);
                    else scalar();
                    if(g_indexedLighting.verify)
                        g_indexedLighting.observe(p,corner,cornerLight,accepted);
                } else
#endif
                scalar();
#else
                std::uint32_t positionBits[3];
                std::memcpy(positionBits,world,sizeof(positionBits));
                constexpr std::uint32_t primarySlot=lagi::kMaxTransientLaserLights;
                std::uint32_t hash=lightIndex*0x9E3779B9u+primarySlot;
                for(const auto bits:positionBits)
                    hash=(hash^bits)*0x85EBCA6Bu;
                auto& cached=transientCornerCache[
                    hash&(transientCornerCache.size()-1u)];
                lagi::AdditionalModelLight cornerLight{};
                bool accepted=false;
                if(cached.frame==cacheFrame &&
                    cached.lightIndex==lightIndex &&
                    cached.sourceIndex==primarySlot &&
                    std::memcmp(cached.positionBits,positionBits,
                        sizeof(positionBits))==0) {
                    ++metrics.hits;
                    accepted=cached.accepted;
                    cornerLight=cached.result;
                } else {
                    if (!primaryCornerBasisReady[lightIndex]) {
                        primaryCornerBasis[lightIndex]=lagi::prepare_point_corner_basis(
                            light.modelBasis,light.additionalPointView);
                        primaryCornerBasisReady[lightIndex]=1u;
                    }
                    std::int32_t primaryCornerMatrix[12];
                    lagi::prepare_point_corner_matrix(world,light.additionalPointView,
                        primaryCornerMatrix);
                    accepted=lagi::evaluate_point_at_corner_prepared_basis(
                        primaryCornerMatrix,light.additionalPointParams,
                        light.additionalLight.color,
                        primaryCornerBasis[lightIndex],cornerLight);
                    cached.frame=cacheFrame;
                    cached.lightIndex=lightIndex;
                    cached.sourceIndex=primarySlot;
                    std::memcpy(cached.positionBits,positionBits,
                        sizeof(positionBits));
                    cached.accepted=accepted;
                    cached.result=cornerLight;
                }
#endif
                if(accepted)
                    lagi::accumulate_additional_model_light(cornerLight,lighting.normal,accum);
#if LAGI_NATIVE_POINT_RANGE_REJECT
                }
#endif
            } else {
                lagi::accumulate_additional_model_light(light.additionalLight,lighting.normal,accum);
            }
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
            // Count an actual five-bit change before any laser terms.
            // Only quads submitted to GXM enter the comparison totals.
            if constexpr(!replay)if(g_gpuCorners.pending){
                for(unsigned k=0;k<3;++k){
                    if((std::clamp(beforePoint[k],0,0x1F00)>>8)==
                       (std::clamp(accum[k],0,0x1F00)>>8))continue;
                    ++g_gpuCorners.changed[p];
                    break;
                }
            }
#endif
            // A maximum of four extra native point contributions, per model,
            // before the already-existing single RGB555 quantization.
            const bool traceLaserCoverage=!replay && light.transientLaserLightCount &&
                laserCoverageFrames<24u && laserCoverageFrames%3u==0u;
            const int preLaserRGB[3]={accum[0],accum[1],accum[2]};
            bool laserFacing=false;
            std::int32_t transientCornerMatrix[12];
            bool transientCornerMatrixReady=false;
            const auto& transientVertex=
                g_sceneCpuMesh.vertices[p*6u+(corner==3u?5u:corner)];
            const float transientWorld[3]={
                transientVertex.x,transientVertex.y,transientVertex.z};
            std::uint32_t transientPositionBits[3]{};
            if(light.transientLaserLightCount)
                std::memcpy(transientPositionBits,transientWorld,
                    sizeof(transientPositionBits));
            for(unsigned transient=0;transient<light.transientLaserLightCount;++transient) {
                // Same native evaluator and one accumulator as collection lights.
                // A transient shot supplies world-space point parameters.
                const auto& source=light.transientLaserSources[transient];
                if(!source.range) continue;
                ++metrics.transient;
                std::uint32_t hash=lightIndex*0x9E3779B9u+transient;
                for(const auto bits:transientPositionBits)
                    hash=(hash^bits)*0x85EBCA6Bu;
                auto& cached=transientCornerCache[
                    hash&(transientCornerCache.size()-1u)];
                lagi::AdditionalModelLight vertexLight{};
                bool accepted=false;
                if(cached.frame==cacheFrame &&
                    cached.lightIndex==lightIndex &&
                    cached.sourceIndex==transient &&
                    std::memcmp(cached.positionBits,transientPositionBits,
                        sizeof(transientPositionBits))==0) {
                    ++metrics.transientReuses;
                    accepted=cached.accepted;
                    vertexLight=cached.result;
                } else {
                    if(!transientCornerMatrixReady) {
                        lagi::prepare_point_corner_matrix(transientWorld,nullptr,
                            transientCornerMatrix);
                        transientCornerMatrixReady=true;
                    }
                    const std::int32_t hi=
                        static_cast<std::int16_t>(source.range>>8);
                    const std::int32_t params[5]={
                        source.worldPosition[0],source.worldPosition[1],
                        source.worldPosition[2],
                        static_cast<std::int32_t>(source.range<<12),hi*hi};
                    accepted=lagi::evaluate_point_at_corner_prepared(
                        transientCornerMatrix,params,source.color,
                        light.modelBasis,nullptr,vertexLight);
                    cached.frame=cacheFrame;
                    cached.lightIndex=lightIndex;
                    cached.sourceIndex=transient;
                    std::memcpy(cached.positionBits,transientPositionBits,
                        sizeof(transientPositionBits));
                    cached.accepted=accepted;
                    cached.result=vertexLight;
                }
                if(!accepted)
                    continue;
                ++metrics.transientHits;
                if(traceLaserCoverage) {
                    const std::int64_t dot=
                        std::int64_t(lighting.normal[0])*vertexLight.vector[0]+
                        std::int64_t(lighting.normal[1])*vertexLight.vector[1]+
                        std::int64_t(lighting.normal[2])*vertexLight.vector[2];
                    laserFacing|=(dot>=65536);
                }
                lagi::accumulate_additional_model_light(vertexLight,lighting.normal,accum);
            }
            if(traceLaserCoverage) {
                ++laserCoverageCorners;
                laserCoverageFacing+=unsigned(laserFacing);
                bool visibleChange=false,clipped=false;
                for(unsigned channel=0;channel<3;++channel) {
                    const int before=std::clamp(preLaserRGB[channel],0,0x1F00)>>8;
                    const int after=std::clamp(accum[channel],0,0x1F00)>>8;
                    visibleChange|=after>before;
                    clipped|=accum[channel]>0x1F00;
                    laserCoveragePeakDelta=std::max(laserCoveragePeakDelta,
                        accum[channel]-preLaserRGB[channel]);
                }
                laserCoverageQuantized+=unsigned(visibleChange);
                laserCoverageSaturated+=unsigned(clipped);
            }
            if (!replay && pointTraceEligible && corner == 0u &&
                pointTraceLitFrames < 32u &&
                (pointTraceLitFrames % 4u) == 0u &&
                pointTraceSamplesThisFrame < 3u) {
                // Dot is signed 16.16 with Saturn model-space normals.
                const std::int64_t pointDot =
                    std::int64_t(lighting.normal[0]) * light.additionalLight.vector[0] +
                    std::int64_t(lighting.normal[1]) * light.additionalLight.vector[1] +
                    std::int64_t(lighting.normal[2]) * light.additionalLight.vector[2];
                logging::writef(
                    "[PointGouraudTrace] litFrame=%u polygon=%u mode=%u depthIndex=%d "
                    "normal=%d,%d,%d baseDot=%d pointDot=%lld "
                    "base=%d,%d,%d add=%d,%d,%d summed=%d,%d,%d "
                    "rgb555=%u,%u,%u clipped=%u,%u,%u pointColor=%u,%u,%u\n",
                    pointTraceLitFrames, static_cast<unsigned>(p), mode, depthIndex,
                    int(lighting.normal[0]), int(lighting.normal[1]), int(lighting.normal[2]),
                    dotProduct, static_cast<long long>(pointDot),
                    beforePoint[0], beforePoint[1], beforePoint[2],
                    accum[0]-beforePoint[0], accum[1]-beforePoint[1], accum[2]-beforePoint[2],
                    accum[0], accum[1], accum[2],
                    unsigned(std::clamp(accum[0],0,0x1F00)>>8),
                    unsigned(std::clamp(accum[1],0,0x1F00)>>8),
                    unsigned(std::clamp(accum[2],0,0x1F00)>>8),
                    unsigned(accum[0]>0x1F00),unsigned(accum[1]>0x1F00),
                    unsigned(accum[2]>0x1F00),
                    unsigned(light.additionalLight.color[2]),
                    unsigned(light.additionalLight.color[1]),
                    unsigned(light.additionalLight.color[0]));
                ++pointTraceSamplesThisFrame;
            }

            for (unsigned channel = 0; channel < 3; ++channel) {
                const int gouraud5 =
                    (std::clamp(accum[channel], 0, 0x1F00) >> 8) & 0x1F;
                out.corner[corner][channel] =
                    (static_cast<float>(gouraud5) - 16.0f) / 31.0f;
            }
        }
#if LAGI_NATIVE_MODEL_WORK_AUDIT
        if(sampleModelWork) g_nativeModelWorkSlots[p]={
            metrics.tests-requestsBefore,
            metrics.hits-hitsBeforePolygon};
#endif
    }
#if LAGI_NATIVE_GPU_LIGHTING_AB
    // Match input workloads before CPU-only broad rejection. Preserve
    // the normal evaluator counter separately for existing telemetry.
    if constexpr(!collect){
        g_lightingTrial.work=metrics.tests;
#if LAGI_NATIVE_POINT_RANGE_REJECT
        g_lightingTrial.work+=primaryRangeSkipped;
#endif
    }
#endif
    if constexpr(replay)return;
#if LAGI_NATIVE_POINT_RANGE_REJECT
    static unsigned rangeSample=0;
    if((metrics.tests || primaryRangeSkipped) && rangeSample++%60u==0u)
        logging::writef("[NativePointRange] publication=%llu scene=%u spans=%u rejected=%u skippedCorners=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            unsigned(g_sceneGameMode),primaryRangeTests,primaryRangeRejects,primaryRangeSkipped);
#endif
#if LAGI_NATIVE_FRAME_CORNER_CACHE
    static unsigned frameCacheSample=0;
    if(metrics.tests && frameCacheSample++%60u==0u) {
#if LAGI_NATIVE_TEMPORAL_POINT
        logging::writef("[NativeTemporalReuse] publication=%llu misses=%u reused=%u transformed=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            primaryCache.misses,primaryCache.previousHits,primaryCache.misses-primaryCache.previousHits);
#endif
        logging::writef("[NativeFrameCornerCache] publication=%llu scene=%u tests=%u hits=%u misses=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            unsigned(g_sceneGameMode),metrics.tests,primaryCache.hits,primaryCache.misses);
#if LAGI_NATIVE_POINT_VIEW_REUSE && LAGI_NATIVE_POINT_IDENTITY_EVAL
        logging::writef("[NativePointViewReuse] publication=%llu scene=%u hits=%u misses=%u bypass=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            unsigned(g_sceneGameMode),primaryCache.viewHits,primaryCache.viewMisses,primaryCache.viewBypasses);
#endif
    }
#elif LAGI_NATIVE_PRIMARY_CORNER_CACHE
    static unsigned primaryCacheSample=0;
    if(metrics.tests && primaryCacheSample++%60u==0u)
        logging::writef("[NativePrimaryCornerCache] publication=%llu scene=%u tests=%u hits=%u retained=%u misses=%u\n",
            static_cast<unsigned long long>(azel_bridge::published_frame_number()),
            unsigned(g_sceneGameMode),metrics.tests,
            primaryCache.hits,primaryCache.retainedHits,primaryCache.misses);
#endif
    if (laserCoveragePresent && laserCoverageFrames<24u) {
        if(laserCoverageFrames%3u==0u)
            logging::writef(
                "[FieldLaserCoverage] frame=%u candidatePolys=%u rejectedPolys=%u "
                "sampledCorners=%u facingCorners=%u changedRGB555=%u saturatedRGB555=%u peakAccumDelta=%d\n",
                laserCoverageFrames,laserCoverageCandidates,laserCoverageRejected,
                laserCoverageCorners,laserCoverageFacing,laserCoverageQuantized,
                laserCoverageSaturated,laserCoveragePeakDelta);
        ++laserCoverageFrames;
    }
    if (pointTraceActiveThisFrame && pointTraceLitFrames < 32u)
        ++pointTraceLitFrames;
}

static void publishLightingMetrics(const TownLightingMetrics& metrics);
#if LAGI_NATIVE_GPU_LIGHTING_AUDIT
#include "neptune_gpu_lighting_compare.inc"
#endif

static void publishLightingMetrics(const TownLightingMetrics& metrics)
{
    g_profilePrimaryCornerTests=metrics.tests;
    g_profilePrimaryCornerReuses=metrics.hits;
    g_profileTransientMaxPerPolygon=metrics.maxTransient;
    g_profileTransientLitPolygons=metrics.lit;
    g_profileTransientCornerTests=metrics.transient;
    g_profileTransientCornerHits=metrics.transientHits;
    g_profileTransientCornerReuses=metrics.transientReuses;
}

static void updateLiveTownAzelLighting()
{
    TownLightingMetrics metrics;
    traverseTownLighting<false>(g_sceneCpuMesh.gouraud555.data(),nullptr,metrics);
    publishLightingMetrics(metrics);
}

#if LAGI_NATIVE_INDEXED_LIGHTING_AUDIT
#include "neptune_lighting_audit.inc"
#endif
#if LAGI_NATIVE_COARSE_AUDIT
#include "neptune_coarse_pipeline.inc"
#endif

bool presentation_active()
{
    const bool sceneMode =
        g_pendingViewMode == 7 || g_pendingViewMode == 8 ||
        g_pendingViewMode == 10 || g_pendingViewMode == 9 ||
        g_pendingViewMode == 11 || g_pendingViewMode == 12 ||
        g_pendingViewMode == 18 || g_pendingViewMode == 19 ||
        g_pendingViewMode == 20 || g_pendingViewMode == 21 ||
        g_pendingViewMode == 22 || g_pendingViewMode == 23 ||
        g_pendingViewMode == 24;
    const bool nativeSceneReady =
        g_sceneGameMode != 0u && (g_nativeSceneViewValid || g_townCameraReady);
    const bool legacyRoomReady =
        g_staticRoomCpuReady && g_staticRoomCpuMesh.cameraValid;
    return !g_debugVisible && sceneMode &&
           (nativeSceneReady || legacyRoomReady);
}

void presentation_profile_tasks_us(unsigned int microseconds)
{
    g_pendingProfileTasksUs = microseconds;
}

void presentation_wait_frame_slot()
{
    const std::uint64_t waitStartUs = sceKernelGetProcessTimeWide();
    if (g_renderThreadStarted && g_renderFrameFreeSema >= 0)
        sceKernelWaitSema(g_renderFrameFreeSema, 1, nullptr);
    const std::uint64_t waitEndUs = sceKernelGetProcessTimeWide();
    g_pendingProfileGameWaitUs = static_cast<unsigned int>(waitEndUs - waitStartUs);
    g_pendingPublishStartUs = waitEndUs;
}

void presentation_set_native_vdp1_control(lagi::NativeVdp1Control control)
{
    g_pendingVdp1Control.stage(control);
}

lagi::NativeVdp1RetentionReceipt presentation_wait_vdp1_retention_receipt(lagi::NativeVdp1Control control)
{
    lagi::NativeVdp1RetentionReceipt rejected{control.epoch,control.request,0,false};
    if(!control.epoch || !control.request)return rejected;
    MovieRenderSlotGuard slot;
    if(!slot)return rejected;
    if(g_sceneVdp1Receipt.epoch!=control.epoch || g_sceneVdp1Receipt.serial!=control.request)
        return rejected;
    const auto receipt=g_sceneVdp1Receipt;
    // The render thread has retired this immutable snapshot. Do not leave a
    // consumed one-shot in a subsequent non-native/multi-present route.
    g_sceneVdp1Control.control.request=0;
    g_sceneVdp1Receipt={};
    return receipt;
}

void presentation_publish_frame()
{
#if LAGI_TEXT_BANK_TRIAL
    g_bridgeUs=g_pendingPublishStartUs ? static_cast<unsigned>(sceKernelGetProcessTimeWide()-g_pendingPublishStartUs) : 0;
#endif
#if LAGI_GROUND_PROJECTION_TRACE
    // Consume once even if this publication is rejected. No stale capture
    // can be inherited by a successor without a fresh producer sample.
    const auto groundProjection=g_pendingGroundProjection;
    g_pendingGroundProjection={};
#endif
    g_sceneVdp1Receipt={};
    if (!g_pendingTownPresentationValid) {
        g_pendingVdp1Control.discard();
        // presentation_wait_frame_slot() has already consumed the producer token.
        // Azel is allowed to spend startup frames without publishing Edge or
        // camera state, so return that token when there is no frame to queue.
        // Otherwise the next game frame waits forever and presentation stays
        // black even though the process itself is still alive.
        if (g_renderThreadStarted && g_renderFrameFreeSema >= 0)
            sceKernelSignalSema(g_renderFrameFreeSema, 1);
        g_pendingPublishStartUs = 0u;
        return;
    }

    std::memcpy(
        g_townPlayerPosition,
        g_pendingTownPlayerPosition,
        sizeof(g_townPlayerPosition));
    if (g_sceneGameMode != g_pendingSceneGameMode) {
        // Scene-mode transitions are real ownership boundaries. Defer all
        // renderer-container cleanup to LagiRender via the existing epoch.
        g_liveTownStaticIdentityResetEpoch.fetch_add(
            1u, std::memory_order_release);
    }
    g_sceneGameMode = g_pendingSceneGameMode;
    g_flightTimingContext = g_pendingFlightTimingContext;
    g_nativeFrameVblanks = g_pendingNativeFrameVblanks;
    g_scenePlayerPresent = g_pendingScenePlayerPresent;
    g_sceneRbg0Enabled = g_pendingSceneRbg0Enabled;
    g_sceneNbg0=g_pendingSceneNbg0;
    if (g_sceneRbg0Enabled || g_sceneNbg0.enabled) {
        g_sceneRbg0 = g_pendingSceneRbg0;
        // The producer owns the free-slot token here: the previous renderer
        // has finished all CPU/GPU use of this snapshot. Swap ownership,
        // rather than copying another 528 KiB before starting the next frame.
        // Unchanged/repeated publications retain the current renderer buffer.
        if (g_pendingSceneVdp2RawDirty) {
            std::swap(g_sceneVdp2Raw, g_pendingSceneVdp2Raw);
            std::swap(g_sceneVdp2BlockGenerations,
                g_pendingSceneVdp2BlockGenerations);
            g_pendingSceneVdp2RawDirty = false;
        }
    }
    g_townPlayerYaw = g_pendingTownPlayerYaw;
    g_townPlayerGrounded = g_pendingTownPlayerGrounded;
    g_townCollisionContacts = g_pendingTownCollisionContacts;
    g_townEdgeAnimation = g_pendingTownEdgeAnimation;
    g_townEdgeAnimationFrame = g_pendingTownEdgeAnimationFrame;
    g_townEdgePreviousAnimation = g_pendingTownEdgePreviousAnimation;
    g_townEdgePreviousFrame = g_pendingTownEdgePreviousFrame;
    g_townEdgeTransition = g_pendingTownEdgeTransition;

    std::memcpy(
        g_townCameraPosition,
        g_pendingTownCameraPosition,
        sizeof(g_townCameraPosition));
    std::memcpy(
        g_townCameraRawPosition,
        g_pendingTownCameraRawPosition,
        sizeof(g_townCameraRawPosition));
    std::memcpy(
        g_townCameraTarget,
        g_pendingTownCameraTarget,
        sizeof(g_townCameraTarget));
    std::memcpy(
        g_townCameraUp,
        g_pendingTownCameraUp,
        sizeof(g_townCameraUp));
    g_townCameraYaw = g_pendingTownCameraYaw;
    g_townCameraPitch = g_pendingTownCameraPitch;
    g_townCameraDistance = g_pendingTownCameraDistance;
    g_nativeSceneNearPlane = g_pendingNativeSceneNearPlane;
    g_nativeSceneFarPlane = g_pendingNativeSceneFarPlane;
    g_nativeSceneViewValid = g_pendingNativeSceneViewValid;
#if LAGI_GROUND_PROJECTION_TRACE
    g_groundProjection=groundProjection;
#endif
    if (g_nativeSceneViewValid) {
        std::memcpy(
            g_nativeSceneViewMatrix,
            g_pendingNativeSceneViewMatrix,
            sizeof(g_nativeSceneViewMatrix));
    }
    const bool fieldComparison = g_sceneGameMode == 3u &&
        (g_pendingViewMode == 18 || g_pendingViewMode == 19);
    g_viewMode = !fieldComparison && g_pendingViewMode >= 13 && g_pendingViewMode <= 24
        ? 7 : g_pendingViewMode;
    g_profileTasksUs = g_pendingProfileTasksUs;
    g_profileGameWaitUs = g_pendingProfileGameWaitUs;
    std::memcpy(g_sceneColorOffset, g_pendingSceneColorOffset, sizeof(g_sceneColorOffset));
    g_menuNbg2 = g_pendingMenuNbg2;
    g_spriteColor = g_pendingSpriteColor;
    g_sceneVdp1Control=g_pendingVdp1Control.publish(azel_bridge::published_frame_number());
    // Capture evidence from the same immutable publication as VDP1
    // commands. Bound transition logging independently of other scenes.
    static lagi::NativeVdp1Control previousVdp1Control{};
    static unsigned vdp1ControlBudget=0;
    const auto control=g_sceneVdp1Control.control;
    // Fail closed on every early return, skipped render, or failed submit.
    g_sceneVdp1Receipt={control.epoch,control.request,g_sceneVdp1Control.publication,false};
    if(control.epoch!=previousVdp1Control.epoch)vdp1ControlBudget=32;
    if(vdp1ControlBudget && (control.epoch!=previousVdp1Control.epoch ||
        control.inhibitSwap!=previousVdp1Control.inhibitSwap || control.retain!=previousVdp1Control.retain)) {
        --vdp1ControlBudget;
        logging::writef("[NativeVdp1Control] epoch=%llu publication=%llu inhibitSwap=%u retain=%u observedOnly=1\n",
            static_cast<unsigned long long>(control.epoch),
            static_cast<unsigned long long>(g_sceneVdp1Control.publication),
            unsigned(control.inhibitSwap),unsigned(control.retain));
    }
    previousVdp1Control=control;
#if LAGI_TEXT_BANK_TRIAL
    g_textExchanged=false;
    g_textBlocks=g_textUs=0;
#endif
    if (g_pendingVdp2TextValid) {
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
#if LAGI_TEXT_BANK_TRIAL
        const auto textStart=sceKernelGetProcessTimeWide();
        const bool candidate=g_sceneGameMode>=1 && g_sceneGameMode<=3 &&
            !control.request && !g_pendingVdp2MenuId && !g_pendingVdp2SaveLayout &&
            !g_textScanPolicy.previousScope && lagi::clear_trial_overlap(g_sceneVdp1Control.publication);
        g_textExchanged=g_textBanks.exchange(candidate,g_textPublishDebt.isAll());
        const unsigned publishBlocks=g_textExchanged ? 0u :
#else
        const unsigned publishBlocks=
#endif
            lagi::vdp2_snapshot::copyMarked(
            g_textBanks.front().vram,g_textBanks.pending().vram,g_textPublishDebt,0,128)+
            lagi::vdp2_snapshot::copyMarked(g_textBanks.front().cram,g_textBanks.pending().cram,g_textPublishDebt,128,1);
        unsigned verifyMismatch=0;
        if(LAGI_VDP2_INCREMENTAL_VERIFY){
            verifyMismatch+=lagi::vdp2_snapshot::repairMismatch(g_textBanks.front().vram,g_textBanks.pending().vram,sizeof(g_textBanks.front().vram));
            verifyMismatch+=lagi::vdp2_snapshot::repairMismatch(g_textBanks.front().cram,g_textBanks.pending().cram,sizeof(g_textBanks.front().cram));
            if(verifyMismatch)g_textScanPolicy.mismatch();
        }
        g_textPublishDebt.clear();
#if LAGI_TEXT_BANK_TRIAL
        g_textBlocks=publishBlocks;
        g_textUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-textStart);
#endif
        static unsigned long long publishStages=0,publishCopied=0,publishMismatch=0;
        ++publishStages;publishCopied+=publishBlocks;publishMismatch+=verifyMismatch;
        if(publishStages<=8 || publishStages%120==0 || verifyMismatch)
            logging::writef("[VDP2SnapshotTextPublish] stage=%llu copied=%u totalCopied=%llu verify=%u mismatch=%u totalMismatch=%llu\n",
                publishStages,publishBlocks,publishCopied,unsigned(LAGI_VDP2_INCREMENTAL_VERIFY!=0),verifyMismatch,publishMismatch);
#else
        std::memcpy(
            g_textBanks.front().vram,
            g_textBanks.pending().vram,
            sizeof(g_textBanks.front().vram));
        std::memcpy(
            g_textBanks.front().cram,
            g_textBanks.pending().cram,
            sizeof(g_textBanks.front().cram));
#endif
        std::memcpy(
            g_vdp2LineScroll,
            g_pendingVdp2LineScroll,
            sizeof(g_vdp2LineScroll));
        g_vdp2TextValid = true;
        g_vdp2MenuId = g_pendingVdp2MenuId;
        g_vdp2SaveLayout = g_pendingVdp2SaveLayout;
        std::memcpy(
            g_vdp2MenuScroll,
            g_pendingVdp2MenuScroll,
            sizeof(g_vdp2MenuScroll));
    }

    static unsigned int presentationTraceHeartbeat = 0u;
    if ((presentationTraceHeartbeat++ % 60u) == 0u) {
        unsigned int publishedNbg1Cells = 0u;
        unsigned int publishedTextCells = 0u;
        if (g_vdp2TextValid) {
            constexpr unsigned int kNbg1MapOffset = 0x5800u;
            constexpr unsigned int kNbg1Cells = 32u * 14u;
            constexpr unsigned int kTextMapOffset = 0x6000u;
            constexpr unsigned int kTextCells = 64u * 28u;
            for (unsigned int i = 0; i < kNbg1Cells; ++i) {
                if (readVdp2Be16(
                        g_textBanks.front().vram,
                        kNbg1MapOffset + i * 2u) != 0u)
                    ++publishedNbg1Cells;
            }
            for (unsigned int i = 0; i < kTextCells; ++i) {
                if (readVdp2Be16(
                        g_textBanks.front().vram,
                        kTextMapOffset + i * 2u) != 0u)
                    ++publishedTextCells;
            }
        }

        logging::writef(
            "[PresentationTrace][Publish] pendingVDP2=%u publishedVDP2=%u "
            "nbg1Cells=%u textCells=%u uiCmds=%u shadowPolys=%u edgePolys=%u\n",
            g_pendingVdp2TextValid ? 1u : 0u,
            g_vdp2TextValid ? 1u : 0u,
            publishedNbg1Cells,
            publishedTextCells,
            static_cast<unsigned int>(
                azel_bridge::published_vdp1_ui_commands().size()),
            static_cast<unsigned int>(g_liveTownShadowPolygonCount),
            static_cast<unsigned int>(g_liveTownEdgePolygonCount));
    }

    g_profileFramePublishUs = g_pendingPublishStartUs != 0u
        ? static_cast<unsigned int>(sceKernelGetProcessTimeWide() - g_pendingPublishStartUs)
        : 0u;
    g_pendingPublishStartUs = 0u;
#if LAGI_BATTLE_VFX_TRACE
    g_battleVfxQueuedUs=g_sceneGameMode==4u?sceKernelGetProcessTimeWide():0u;
#endif
    if (g_renderThreadStarted && g_renderFrameReadySema >= 0)
        sceKernelSignalSema(g_renderFrameReadySema, 1);
}

void presentation_set_scene_color_offset(int red, int green, int blue)
{
    g_pendingSceneColorOffset[0] = red;
    g_pendingSceneColorOffset[1] = green;
    g_pendingSceneColorOffset[2] = blue;
}

void presentation_camera_update()
{
    // Native scene pose/camera state is consumed at the publish boundary.
}

void presentation_set_scene_mode(unsigned int gameMode)
{
    if (g_pendingSceneGameMode != gameMode)
        g_pendingFlightTimingContext.area = kUnknownFieldScene;
    g_pendingSceneGameMode = gameMode;
    g_pendingNativeSceneViewValid = false;
    g_pendingScenePlayerPresent = false;
    g_pendingTownPresentationValid = true;
}

void presentation_set_field_scene_key(unsigned int key)
{
    g_pendingFlightTimingContext.area = key;
}

void presentation_profile_field_phase(bool sceneTransition, bool battleCover,
    bool fieldPaused, bool fadeActive)
{
    // Diagnostic evidence only. A pause or fade does not prove loading.
    g_pendingFlightTimingContext.phase = unsigned(sceneTransition) |
        (unsigned(battleCover) << 1) | (unsigned(fieldPaused) << 2) |
        (unsigned(fadeActive) << 3);
}

void presentation_set_clip_planes(float nearPlane, float farPlane)
{
    if (nearPlane > 0.0f && farPlane > nearPlane) {
        g_pendingNativeSceneNearPlane = nearPlane;
        g_pendingNativeSceneFarPlane = farPlane;
        g_pendingTownPresentationValid = true;
    }
}

#if LAGI_GROUND_PROJECTION_TRACE
void presentation_set_ground_projection_trace(int widthPx,int heightPx,std::uint32_t producerFrame) {
    g_pendingGroundProjection={widthPx,heightPx,producerFrame};
}
#endif

void presentation_set_native_view_matrix(const std::int32_t matrix[12])
{
    if (!matrix)
        return;
    for (unsigned int i = 0; i < 12u; ++i)
        g_pendingNativeSceneViewMatrix[i] =
            static_cast<float>(matrix[i]) / 65536.0f;
    g_pendingNativeSceneViewValid = true;
    g_pendingTownPresentationValid = true;
}

unsigned presentation_player_animation_frames(unsigned animation)
{
    if (animation >= g_edgeIdleCpuMesh.edgeAnimationClips.size()) return 0;
    const auto& clip = g_edgeIdleCpuMesh.edgeAnimationClips[animation];
    return clip.valid ? static_cast<unsigned>(clip.frames.size()) : 0;
}

void presentation_set_player(
    float x, float y, float z, float yaw,
    bool grounded, unsigned contacts,
    unsigned animation, unsigned frame,
    unsigned previousAnimation, unsigned previousFrame,
    float transition)
{
    g_townPlayerReady = true;
    g_pendingScenePlayerPresent = true;
    g_pendingTownPlayerPosition[0] = x;
    g_pendingTownPlayerPosition[1] = y;
    g_pendingTownPlayerPosition[2] = z;
    g_pendingTownPlayerYaw = yaw;
    g_pendingTownPlayerGrounded = grounded;
    g_pendingTownCollisionContacts = contacts;
    g_pendingTownEdgeAnimation = animation;
    g_pendingTownEdgeAnimationFrame = frame;
    g_pendingTownEdgePreviousAnimation = previousAnimation;
    g_pendingTownEdgePreviousFrame = previousFrame;
    g_pendingTownEdgeTransition = transition;
    g_pendingTownPresentationValid = true;
}

void presentation_set_camera(
    const float position[3],
    const float rawPosition[3],
    const float target[3],
    const float up[3],
    float yaw, float pitch, float distance)
{
    const float dx = target[0] - position[0];
    const float dy = target[1] - position[1];
    const float dz = target[2] - position[2];
    const float viewLenSq = dx*dx + dy*dy + dz*dz;
    const float ux = up[0] - position[0];
    const float uy = up[1] - position[1];
    const float uz = up[2] - position[2];
    const float upLenSq = ux*ux + uy*uy + uz*uz;
    const bool cameraReady =
        viewLenSq > 0.000001f && upLenSq > 0.000001f;

    static bool loggedValidCamera = false;
    static unsigned int invalidCameraSamples = 0u;
    if (!cameraReady) {
        if (invalidCameraSamples < 4u) {
            logging::writef(
                "[PresentationCamera] invalid sample=%u "
                "pos=(%.5f,%.5f,%.5f) raw=(%.5f,%.5f,%.5f) "
                "target=(%.5f,%.5f,%.5f) up=(%.5f,%.5f,%.5f)\n",
                invalidCameraSamples,
                position[0], position[1], position[2],
                rawPosition[0], rawPosition[1], rawPosition[2],
                target[0], target[1], target[2],
                up[0], up[1], up[2]);
        }
        ++invalidCameraSamples;
        g_townCameraReady = false;
        return;
    }

    g_townCameraReady = true;
    if (!loggedValidCamera) {
        logging::writef(
            "[PresentationCamera] valid "
            "pos=(%.5f,%.5f,%.5f) target=(%.5f,%.5f,%.5f) "
            "up=(%.5f,%.5f,%.5f)\n",
            position[0], position[1], position[2],
            target[0], target[1], target[2],
            up[0], up[1], up[2]);
        loggedValidCamera = true;
    }

    std::memcpy(
        g_pendingTownCameraPosition,
        position,
        sizeof(g_pendingTownCameraPosition));
    std::memcpy(
        g_pendingTownCameraRawPosition,
        rawPosition,
        sizeof(g_pendingTownCameraRawPosition));
    std::memcpy(
        g_pendingTownCameraTarget,
        target,
        sizeof(g_pendingTownCameraTarget));
    std::memcpy(
        g_pendingTownCameraUp,
        up,
        sizeof(g_pendingTownCameraUp));
    g_pendingTownCameraYaw = yaw;
    g_pendingTownCameraPitch = pitch;
    g_pendingTownCameraDistance = distance;
    g_pendingTownPresentationValid = true;
}

void presentation_set_vdp2_text(
    const unsigned char* vram,
    const unsigned char* cram,
    const unsigned char* lineScroll,
    unsigned int menuId,
    bool saveLayout,
    int nbg0ScrollX,
    int nbg0ScrollY,
    int nbg1ScrollX,
    int nbg1ScrollY,
    int nbg3ScrollX,
    int nbg3ScrollY,
    unsigned incrementalScope,std::uint32_t producerFrame)
{
#if !LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    (void)incrementalScope;(void)producerFrame;
#endif
    // Each VRAM/text publication starts without an NBG2 plane. Only its
    // native scene capture can attach matching register/scroll state after it.
    g_pendingMenuNbg2 = {};
    g_pendingSceneNbg0 = {};
    g_pendingSpriteColor = {};
    if (!vram || !cram || !lineScroll) {
        g_pendingVdp2TextValid = false;
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
        g_textScanPolicy.skipped();
#endif
        return;
    }

#if LAGI_VDP2_STAGING_TRACE
    auto& trace=g_vdp2StagingTrace;
    const bool measure=trace.active;
    if(measure)++trace.textCalls;
    auto stageStart=measure?sceKernelGetProcessTimeWide():0u;
#endif
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    using namespace lagi::vdp2_dirty;
#if LAGI_TEXT_BANK_TRIAL
    // Scope zero forces a full overwrite with no old-image comparison.
    g_textBanks.beginStage(incrementalScope==0);
#endif
    const auto candidates=textCandidates;
    const bool sameScope=g_textScanPolicy.frameValid &&
        (producerFrame==g_textScanPolicy.previousFrame || producerFrame==g_textScanPolicy.previousFrame+1u) &&
        incrementalScope && incrementalScope==g_textScanPolicy.previousScope;
    g_textScanPolicy.noteFrame(producerFrame);
    const bool full=g_textScanPolicy.begin(incrementalScope,g_textStageInitialized,
        LAGI_VDP2_INCREMENTAL_VERIFY!=0 || candidates.isAll() || saveLayout || menuId!=0);
    unsigned missed=0;
    const bool verifyCopy=LAGI_VDP2_INCREMENTAL_VERIFY && sameScope &&
        g_textStageInitialized && !g_textScanPolicy.latched && !candidates.isAll() && !saveLayout && menuId==0;
    Mask referenceChanges{};
    if(full && sameScope && g_textStageInitialized){
        for(unsigned b=0;b<blockCount;++b){
            if(candidates.has(b) && !verifyCopy)continue;
            const auto* src=b<128?vram+b*blockBytes:cram;
            const auto* old=b<128?g_textBanks.pending().vram+b*blockBytes:g_textBanks.pending().cram;
#if LAGI_VDP2_NEON_BLOCK_COMPARE
            const bool different=!lagi::vdp2BlockEqual(old,src,blockBytes);
#else
            const bool different=std::memcmp(old,src,blockBytes)!=0;
#endif
            if(different){referenceChanges.set(b);missed+=!candidates.has(b);}
        }
        if(missed)g_textScanPolicy.mismatch();
    }
    Mask copy=candidates;
    if(verifyCopy)copy=referenceChanges;
    else if(full)copy.all();
    const unsigned textVramBlocks=lagi::vdp2_snapshot::copyMarked(
        g_textBanks.pending().vram,vram,copy,0,128);
#else
    std::memcpy(
        g_textBanks.pending().vram,
        vram,
        sizeof(g_textBanks.pending().vram));
#endif
#if LAGI_VDP2_STAGING_TRACE
    if(measure){const auto now=sceKernelGetProcessTimeWide();trace.textVramUs+=now-stageStart;stageStart=now;}
#endif
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    const unsigned textCramBlocks=lagi::vdp2_snapshot::copyMarked(
        g_textBanks.pending().cram,cram,copy,128,1);
    unsigned verifyMismatch=0;
    if(verifyCopy){
        verifyMismatch+=lagi::vdp2_snapshot::repairMismatch(g_textBanks.pending().vram,vram,sizeof(g_textBanks.pending().vram));
        verifyMismatch+=lagi::vdp2_snapshot::repairMismatch(g_textBanks.pending().cram,cram,sizeof(g_textBanks.pending().cram));
        if(verifyMismatch){copy.all();g_textScanPolicy.mismatch();}
    }
    lagi::vdp2_snapshot::merge(g_textPublishDebt,copy);
    textCandidates.clear();g_textStageInitialized=true;
    static unsigned long long textStages=0,textCopied=0,textPartial=0,textMissed=0,textMismatch=0;
    static unsigned textMissReports=0;
    ++textStages;textCopied+=textVramBlocks+textCramBlocks;textPartial+=!full || verifyCopy;
    textMissed+=missed;textMismatch+=verifyMismatch;
    if(textStages<=8 || textStages%120==0 || ((missed||verifyMismatch)&&textMissReports<16)){
        if(missed||verifyMismatch)++textMissReports;
        logging::writef("[VDP2SnapshotText] stage=%llu frame=%u scope=%u full=%u copied=%u missed=%u latched=%u totalCopied=%llu partialStages=%llu totalMissed=%llu verify=%u mismatch=%u totalMismatch=%llu\n",
            textStages,unsigned(producerFrame),incrementalScope,unsigned(full),
            textVramBlocks+textCramBlocks,missed,unsigned(g_textScanPolicy.latched),textCopied,textPartial,textMissed,
            unsigned(verifyCopy),verifyMismatch,textMismatch);
    }
#else
    std::memcpy(
        g_textBanks.pending().cram,
        cram,
        sizeof(g_textBanks.pending().cram));
#endif
#if LAGI_VDP2_STAGING_TRACE
    if(measure){const auto now=sceKernelGetProcessTimeWide();trace.textCramUs+=now-stageStart;stageStart=now;}
#endif
    std::memcpy(
        g_pendingVdp2LineScroll,
        lineScroll,
        sizeof(g_pendingVdp2LineScroll));
#if LAGI_VDP2_STAGING_TRACE
    if(measure)trace.textLineUs+=sceKernelGetProcessTimeWide()-stageStart;
#endif
    g_pendingVdp2TextValid = true;
    g_pendingVdp2MenuId = menuId;
    g_pendingVdp2SaveLayout = saveLayout;
    g_pendingVdp2MenuScroll[0] = nbg0ScrollX;
    g_pendingVdp2MenuScroll[1] = nbg0ScrollY;
    g_pendingVdp2MenuScroll[2] = nbg1ScrollX;
    g_pendingVdp2MenuScroll[3] = nbg1ScrollY;
    g_pendingVdp2MenuScroll[4] = nbg3ScrollX;
    g_pendingVdp2MenuScroll[5] = nbg3ScrollY;

    static unsigned int setVdp2TraceHeartbeat = 0u;
    if ((setVdp2TraceHeartbeat++ % 60u) == 0u) {
        logging::writef(
            "[PresentationTrace][SetVDP2] snapshot staged vram=%u cram=%u lineScroll=%u\n",
            static_cast<unsigned int>(sizeof(g_textBanks.pending().vram)),
            static_cast<unsigned int>(sizeof(g_textBanks.pending().cram)),
            static_cast<unsigned int>(sizeof(g_pendingVdp2LineScroll)));
    }
}

void presentation_set_menu_nbg2(const lagi::MenuNbg2State& state)
{
    g_pendingMenuNbg2 = state;
}

void presentation_set_scene_nbg0(const lagi::SceneNbg0State& state)
{
    g_pendingSceneNbg0=state;
}

void presentation_set_sprite_color_state(const lagi::Vdp2SpriteColorState& state)
{
    g_pendingSpriteColor=state;
    // Bounded native-state evidence, not a claim that composition is enabled.
    static unsigned budget=32;
    static lagi::Vdp2SpriteColorState previous{};
    if (budget && (state.ccctl!=previous.ccctl || state.spctl!=previous.spctl ||
        state.ratio[0]!=previous.ratio[0] || state.priority[0]!=previous.priority[0] ||
        state.rbgRatio!=previous.rbgRatio || state.prir!=previous.prir)) {
        --budget;
        logging::writef("[VDP2SpriteColor] CCCTL=%04X SPCTL=%04X PRISA=%04X CCRSA=%04X CCRSB=%04X window=%02X CCRR=%04X PRIR=%04X selectors=captured\n",
            state.ccctl,state.spctl,state.priority[0],state.ratio[0],state.ratio[1],state.colorWindow,state.rbgRatio,state.prir);
        previous=state;
    }
}

void presentation_set_native_frame_vblanks(unsigned int count)
{
    // The native paths currently request1/2. An unset/corrupt source must
    // not create a zero-tick spin or an unbounded display wait.
    g_pendingNativeFrameVblanks = count==1u ? 1u : 2u;
    static unsigned int lastRequested=0xFFFFFFFFu;
    if(count!=lastRequested) {
        logging::writef("[NativeFrameCadence] requested=%u intervalVblanks=%u\n",
            count,g_pendingNativeFrameVblanks);
        lastRequested=count;
    }
}

} // namespace lagi::platform::renderer
