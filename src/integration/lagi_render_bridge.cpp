#include "lagi/lagi_compat.h"
#include "lagi/lagi_render_bridge.h"
#include "lagi/lagi_live_model_adapter.h"
#include "lagi/model_snapshot_cache.h"
#include "lagi/platform.h"
#include "lagi/lagi_point_light.h"
#include "lagi/lagi_scene_bridge.h"
#include "lagi/native_sprite_order.h"
#if LAGI_NATIVE_VIEW_EXACT_INVERSE
#include "lagi/native_view_inverse.h"
#endif

#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <atomic>
#include <cmath>

struct sProcessed3dModel;
extern unsigned char* getVdp1Pointer(unsigned int address) __attribute__((weak));

// Minimal layout mirrors for the live Azel globals we capture. These match the
// portable prefix used by upstream Azel but avoid including common.h, which
// also depends on task/VDP2 types not present in Lagi's stripped Vita build.
struct LagiMatrix4x3
{
    fixedPoint m[3][4];
};

struct LagiCurrentLightVector
{
    fixedPoint lightVector[3];
    u16 color[3];
};

struct LagiLightSetup
{
    fixedPoint direction[4];
    u32 falloff[3];
};

// Full Azel builds provide these globals. They are weak here so the current
// smoke runtime can link before 3dEngine.cpp/menu_dragonMorph.cpp are part of
// the Vita executable.
extern LagiMatrix4x3* pCurrentMatrix __attribute__((weak));
extern LagiCurrentLightVector currentLightVector_M __attribute__((weak));
extern LagiLightSetup lightSetup __attribute__((weak));
extern u16 loc_601FA9E __attribute__((weak));
extern s32 pointLightParams[5] __attribute__((weak));

namespace lagi::azel_bridge {

#ifndef LAGI_RENDER_BRIDGE_OPTIMIZED
#define LAGI_RENDER_BRIDGE_OPTIMIZED 0
#endif
#if LAGI_RENDER_BRIDGE_OPTIMIZED
#define LAGI_BRIDGE_OPTIMIZATION_TEXT "1"
#else
#define LAGI_BRIDGE_OPTIMIZATION_TEXT "0"
#endif
static std::uint32_t g_submissionCount = 0;
static std::uint32_t g_submissionAuditId=0;
std::uint32_t set_submission_audit_id(std::uint32_t id)
{
    const auto previous=g_submissionAuditId;
    g_submissionAuditId=id;
    return previous;
}
static std::uint32_t g_modelCacheMisses = 0;
static std::uint32_t g_publishedModelCacheMisses = 0;
static std::uint32_t g_explicitStaticContextsSet = 0;
static std::uint32_t g_explicitStaticContextsConsumed = 0;
static std::uint32_t g_publishedExplicitStaticContextsSet = 0;
static std::uint32_t g_publishedExplicitStaticContextsConsumed = 0;
static sProcessed3dModel* g_lastModel = nullptr;
static const LiveVdp1Model* g_lastAdaptedModel = nullptr;
static SubmissionState g_lastState{};
using NativeModelCache = lagi::ModelSnapshotCache<sProcessed3dModel*, LiveVdp1Model>;
static NativeModelCache g_modelCache;
static std::uint64_t g_resourceGeneration = 0;
static std::unordered_map<std::int8_t, std::uint64_t> g_bundleGenerations;
static std::unordered_map<std::int8_t,
    std::shared_ptr<const std::vector<std::uint8_t>>> g_bundleTextureMemory;
static std::unordered_map<std::uint64_t, RegisteredModelResource> g_registeredResources;
static std::vector<RegisteredModelResource> g_publishedResources;
static bool g_resourceInventoryDirty = false;
static std::atomic<std::uint32_t> g_textureWriteEpoch{0};
static std::unordered_map<std::int8_t, std::uint64_t> g_bundleTextureEpochs;
static std::uint64_t g_publishedResourceRevision = 0;
static std::vector<NativeModelCache::Handle> g_adaptedModels;
static std::vector<RenderSubmission> g_submissions;
static std::vector<lagi::NativeAnimatedPolygonColor> g_animatedColors,g_publishedAnimatedColors;
static std::vector<NativeModelCache::Handle> g_publishedAdaptedModels;
static std::vector<RenderSubmission> g_publishedSubmissions;
static std::vector<Vdp1UiCommand> g_vdp1UiCommands;
static std::vector<Vdp1UiCommand> g_publishedVdp1UiCommands;
static std::uint64_t g_publishedFrameNumber = 0;
static RenderSubmission g_pendingTownSubmission{};
static bool g_hasPendingTownSubmission = false;
static bool g_reportedFirstSubmission = false;
static bool g_reportedFirstAdaptedModel = false;
static bool g_viewRelativeScope = false;
static bool g_forceDynamicSubmissions = false;
static std::int32_t g_viewScopeMatrix[12]{};
static bool g_nativeSceneViewValid = false;
static std::int32_t g_nativeSceneViewMatrix[12]{};
struct FieldEnvironmentPointLight {
    std::int32_t params[5]{};
    std::uint16_t color[3]{};
    bool active=false;
};
static FieldEnvironmentPointLight g_fieldEnvironmentPointLight{};
struct FieldActorBaseLight {
    std::int32_t vector[3]{};
    std::uint16_t color[3]{};
    bool active=false;
};
static FieldActorBaseLight g_fieldActorBaseLight{};
static struct {
    std::array<std::int32_t,3> position{};
    std::uint16_t color[3]{};
    std::uint32_t range{};
    bool active{};
} g_battlePointLight;
static lagi::TransientLaserLightFrame g_fieldLaserLights{};
// Azel field geometry is submitted before laser task updates. Retain one
// completed frame so those shot positions can illuminate the next submission.
static lagi::TransientLaserLightFrame g_completedFieldLaserLights{};

// Bounded FLD_A3 diagnostic: compare the static-grid state synthesized by the
// generated hook with Azel's actual pCurrentMatrix/currentLightVector_M at the
// native addObjectToDrawList() boundary. This is observation only; it never
// changes submission state or rendering.
static unsigned int g_staticLightingCompareBudget = 96u;

static void copyMatrixRaw(const LagiMatrix4x3& source, std::int32_t out[12])
{
    for (unsigned int row = 0; row < 3; ++row)
        for (unsigned int col = 0; col < 4; ++col)
            out[row * 4u + col] = source.m[row][col].asS32();
}

static void removeViewTransformLegacy(
    const std::int32_t view[12],
    const LagiMatrix4x3& current,
    std::int32_t out[12])
{
    // Azel's town actor draw path builds pCurrentMatrix as view * world.
    // Town cameras are rigid transforms, so inverse(view) is R^T with
    // translation -R^T*t. Keep the calculation in 16.16 fixed point.
    std::int32_t inv[12]{};
    inv[0] = view[0]; inv[1] = view[4]; inv[2] = view[8];
    inv[4] = view[1]; inv[5] = view[5]; inv[6] = view[9];
    inv[8] = view[2]; inv[9] = view[6]; inv[10] = view[10];

    for (unsigned int row = 0; row < 3; ++row) {
        std::int64_t t = 0;
        t += static_cast<std::int64_t>(inv[row * 4u + 0]) * view[3];
        t += static_cast<std::int64_t>(inv[row * 4u + 1]) * view[7];
        t += static_cast<std::int64_t>(inv[row * 4u + 2]) * view[11];
        inv[row * 4u + 3] = static_cast<std::int32_t>(-(t >> 16));
    }

    std::int32_t cur[12]{};
    copyMatrixRaw(current, cur);
    for (unsigned int row = 0; row < 3; ++row) {
        for (unsigned int col = 0; col < 3; ++col) {
            std::int64_t v = 0;
            for (unsigned int k = 0; k < 3; ++k)
                v += static_cast<std::int64_t>(inv[row * 4u + k]) *
                     cur[k * 4u + col];
            out[row * 4u + col] = static_cast<std::int32_t>(v >> 16);
        }

        std::int64_t t = static_cast<std::int64_t>(
            inv[row * 4u + 3]) << 16;
        for (unsigned int k = 0; k < 3; ++k)
            t += static_cast<std::int64_t>(inv[row * 4u + k]) *
                 cur[k * 4u + 3];
        out[row * 4u + 3] = static_cast<std::int32_t>(t >> 16);
    }
}

static void removeViewTransform(
    const std::int32_t view[12],const LagiMatrix4x3& current,std::int32_t out[12])
{
#if LAGI_NATIVE_VIEW_EXACT_INVERSE
    // Producer-owned, exact basis key: scene and scoped roots can alternate.
    // Explicit authored world-space submissions do not enter this path.
    static lagi::NativeViewInverse inverse;
    std::int32_t raw[12]{};
    copyMatrixRaw(current,raw);
    if(inverse.remove(view,raw,out)) {
        static bool reported=false;
        if(!reported) {
            reported=true;
            lagi::platform::logging::writef("[NativeViewInverse] exact=1 cache=2 precision=double final=16.16\n");
        }
        return;
    }
    static unsigned fallbackBudget=8;
    if(fallbackBudget) {
        --fallbackBudget;
        lagi::platform::logging::writef("[NativeViewInverse] fallback=legacy singular-or-range\n");
    }
#endif
    removeViewTransformLegacy(view,current,out);
}

#if LAGI_BATTLE_MATRIX_TRACE
// Store only raw producer-side evidence; no heap allocation, no mutation of
// submitted state, and no renderer thread reads. Every 30th publication.
struct BattleMatrixSample {
    std::int32_t native[12]{}, root[12]{}, world[12]{};
    unsigned ordinal=0;
};
static std::array<BattleMatrixSample,128> g_battleMatrixSamples{};
static unsigned g_battleMatrixCount=0,g_battleMatrixMissing=0,g_battleMatrixOverflow=0;
static bool g_battleMatrixScope=false;
void begin_battle_dragon_matrix_trace() {
    g_battleMatrixScope=((g_publishedFrameNumber+1u)%30u)==0u;
}
void end_battle_dragon_matrix_trace(){g_battleMatrixScope=false;}
static void captureBattleMatrixSample(const SubmissionState& state) {
    if(!g_battleMatrixScope)return;
    if(!state.hasModelMatrix || !(&pCurrentMatrix && pCurrentMatrix) ||
       (!g_viewRelativeScope && !g_nativeSceneViewValid)) {++g_battleMatrixMissing;return;}
    if(g_battleMatrixCount==g_battleMatrixSamples.size()){++g_battleMatrixOverflow;return;}
    auto& s=g_battleMatrixSamples[g_battleMatrixCount++];
    copyMatrixRaw(*pCurrentMatrix,s.native);
    std::copy_n(g_viewRelativeScope?g_viewScopeMatrix:g_nativeSceneViewMatrix,12,s.root);
    std::copy_n(state.modelMatrix,12,s.world);
    s.ordinal=g_submissionCount;
}
// Error is measured in raw fixed-point units; use double only in sampled
// diagnostics to avoid overflow and extra rounding of the reference product.
static double battleMatrixError(const BattleMatrixSample& s,const std::int32_t* view,bool translation) {
    double maximum=0;
    for(unsigned row=0;row<3;++row) {
        for(unsigned col=translation?3u:0u;col<(translation?4u:3u);++col) {
            double v=col==3u?double(view[row*4+3]):0.0;
            for(unsigned k=0;k<3;++k)v+=double(view[row*4+k])*s.world[k*4+col]/65536.0;
            maximum=std::max(maximum,std::fabs(v-double(s.native[row*4+col])));
        }
    }
    return maximum;
}
static void reportBattleMatrixSamples(bool retainPreviousScene) {
    if(retainPreviousScene || !g_battleMatrixCount)return;
    double localT=0,localB=0,finalT=0,finalB=0;
    unsigned changedRoots=0,worst=0;
    for(unsigned i=0;i<g_battleMatrixCount;++i) {
        const auto& s=g_battleMatrixSamples[i];
        const double t=battleMatrixError(s,s.root,true);
        localT=std::max(localT,t);
        localB=std::max(localB,battleMatrixError(s,s.root,false));
        if(g_nativeSceneViewValid) {
            changedRoots+=unsigned(std::memcmp(s.root,g_nativeSceneViewMatrix,sizeof(s.root))!=0);
            const double e=battleMatrixError(s,g_nativeSceneViewMatrix,true);
            if(e>=finalT){finalT=e;worst=i;}
            finalB=std::max(finalB,battleMatrixError(s,g_nativeSceneViewMatrix,false));
        } else if(t>=localT)worst=i;
    }
    const auto& s=g_battleMatrixSamples[worst];
    lagi::platform::logging::writef("[BattleMatrix] frame=%llu count=%u missing=%u overflow=%u finalValid=%u rootsChanged=%u "
        "localTranslation=%.3f localBasis=%.3f finalTranslation=%.3f finalBasis=%.3f ordinal=%u "
        "nativeOrigin=%d,%d,%d worldOrigin=%d,%d,%d\n",
        static_cast<unsigned long long>(g_publishedFrameNumber+1u),g_battleMatrixCount,g_battleMatrixMissing,g_battleMatrixOverflow,
        unsigned(g_nativeSceneViewValid),changedRoots,localT,localB,finalT,finalB,s.ordinal,
        s.native[3],s.native[7],s.native[11],s.world[3],s.world[7],s.world[11]);
    const auto matrix=[](const char* kind,const std::int32_t* m) {
        lagi::platform::logging::writef("[BattleMatrixWords] frame=%llu kind=%s m=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            static_cast<unsigned long long>(g_publishedFrameNumber+1u),kind,
            m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9],m[10],m[11]);
    };
    matrix("native",s.native);matrix("root",s.root);matrix("world",s.world);
    if(g_nativeSceneViewValid)matrix("final",g_nativeSceneViewMatrix);
}
#endif

void retire_native_model(sProcessed3dModel* model)
{
    if (!model) return;
    g_modelCache.retire(model);
    if (g_lastModel == model) {
        g_lastModel = nullptr;
        g_lastAdaptedModel = nullptr;
    }
}

void begin_frame(bool forceDynamicSubmissions)
{
    g_submissionAuditId=0;
#if LAGI_BATTLE_MATRIX_TRACE
    g_battleMatrixCount=g_battleMatrixMissing=g_battleMatrixOverflow=0;
    g_battleMatrixScope=false;
#endif
    g_fieldEnvironmentPointLight={};
    g_fieldActorBaseLight={};
    clear_battle_point_light();
    g_completedFieldLaserLights=g_fieldLaserLights;
    g_fieldLaserLights.clear();
    g_forceDynamicSubmissions = forceDynamicSubmissions;
    g_nativeSceneViewValid = false;
    g_viewRelativeScope = false;
    g_submissionCount = 0;
    g_modelCacheMisses = 0;
    g_explicitStaticContextsSet = 0;
    g_explicitStaticContextsConsumed = 0;
    g_lastModel = nullptr;
    g_lastAdaptedModel = nullptr;
    g_lastState = {};
    g_adaptedModels.clear();
    g_submissions.clear();
    g_animatedColors.clear();
    g_vdp1UiCommands.clear();
    g_pendingTownSubmission = {};
    g_hasPendingTownSubmission = false;
}

std::uint32_t submission_count()
{
    return g_submissionCount;
}

void trace_actor_submission_matrix(const char* label)
{
    std::int32_t current[12]{};
    const bool valid = &pCurrentMatrix && pCurrentMatrix;
    if (valid)
        copyMatrixRaw(*pCurrentMatrix, current);
    const auto report = [&](const char* space, const std::int32_t* m) {
        lagi::platform::logging::writef(
            "[NativeActorMatrix] kind=%s space=%s currentValid=%u viewValid=%u scoped=%u "
            "matrix=%d,%d,%d,%d;%d,%d,%d,%d;%d,%d,%d,%d\n",
            label, space, valid ? 1u : 0u, g_nativeSceneViewValid ? 1u : 0u,
            g_viewRelativeScope ? 1u : 0u,
            m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9],m[10],m[11]);
    };
    report("actorBoundary", current);
    report("nativeView", g_nativeSceneViewMatrix);
}

sProcessed3dModel* last_model()
{
    return g_lastModel;
}

const LiveVdp1Model* last_adapted_model()
{
    return g_lastAdaptedModel;
}

const SubmissionState& last_submission_state()
{
    return g_lastState;
}

const std::vector<RenderSubmission>& submissions()
{
    return g_submissions;
}

const LiveVdp1Model* adapted_model(std::uint32_t index)
{
    return index < g_adaptedModels.size()
        ? &g_adaptedModels[index]->value
        : nullptr;
}

void publish_frame(bool retainPreviousScene)
{
    // This is the game-side publication boundary. Refresh immutable texture
    // bytes once per write epoch, not per model. No renderer container is
    // mutated by the asynchronous invalidation callback.
    const auto writeEpoch = native_texture_write_epoch();
    const bool staleMemory = std::any_of(g_registeredResources.begin(),
        g_registeredResources.end(), [&](const auto& entry) {
            return entry.second.textureWriteEpoch != writeEpoch;
        });
    if (staleMemory && &getVdp1Pointer) {
        if (const auto* bytes = getVdp1Pointer(0x25C00000u)) {
            auto snapshot = std::make_shared<const std::vector<std::uint8_t>>(
                bytes, bytes + 0x80000u);
            for (auto& entry : g_registeredResources) {
                entry.second.textureMemory = snapshot;
                entry.second.textureWriteEpoch = writeEpoch;
            }
            for (auto& entry : g_bundleTextureMemory) {
                entry.second = snapshot;
                g_bundleTextureEpochs[entry.first] = writeEpoch;
            }
            g_resourceInventoryDirty = true;
        }
    }
    if (g_resourceInventoryDirty) {
        std::vector<RegisteredModelResource> snapshot;
        snapshot.reserve(g_registeredResources.size());
        for (const auto& entry : g_registeredResources)
            snapshot.push_back(entry.second);
        g_publishedResources.swap(snapshot);
        g_resourceInventoryDirty = false;
        ++g_publishedResourceRevision;
        lagi::platform::logging::writef("[NativeResourceInventory] generation=%llu models=%u optimizedBridge="
            LAGI_BRIDGE_OPTIMIZATION_TEXT "\n",
            static_cast<unsigned long long>(g_resourceGeneration),
            static_cast<unsigned>(g_publishedResources.size()));
    }
    // Retain immutable geometry even if the producer retires a native model
    // before the renderer consumes this frame.
    if (!retainPreviousScene) {
        g_publishedSubmissions = g_submissions;
        g_publishedAnimatedColors = g_animatedColors;
        g_publishedVdp1UiCommands = g_vdp1UiCommands;
        lagi::orderNativeSprites(g_publishedVdp1UiCommands);
        g_publishedAdaptedModels = g_adaptedModels;
    }
    g_publishedModelCacheMisses = g_modelCacheMisses;
    g_publishedExplicitStaticContextsSet = g_explicitStaticContextsSet;
    g_publishedExplicitStaticContextsConsumed =
        g_explicitStaticContextsConsumed;
 #if LAGI_BATTLE_MATRIX_TRACE
    reportBattleMatrixSamples(retainPreviousScene);
#endif
    ++g_publishedFrameNumber;
}

void notify_native_bundle_loaded(std::int8_t bundleIndex)
{
    g_bundleGenerations[bundleIndex] = ++g_resourceGeneration;
    g_bundleTextureMemory.erase(bundleIndex);
    g_bundleTextureEpochs.erase(bundleIndex);
    if (&getVdp1Pointer) {
        if (const auto* memory = getVdp1Pointer(0x25C00000u)) {
            g_bundleTextureMemory.emplace(bundleIndex,
                std::make_shared<const std::vector<std::uint8_t>>(
                    memory, memory + 0x80000u));
            g_bundleTextureEpochs[bundleIndex] = native_texture_write_epoch();
        }
    }
    for (auto it = g_registeredResources.begin(); it != g_registeredResources.end();) {
        if (it->second.bundleIndex == bundleIndex)
            it = g_registeredResources.erase(it);
        else
            ++it;
    }
    // Published shared ownership protects the renderer's prior frame until
    // the existing frame-slot wait allows publish_frame() to replace it.
    g_resourceInventoryDirty = true;
}

void register_native_model_resource(std::int8_t bundleIndex,
    std::uint32_t modelOffset, sProcessed3dModel* model)
{
    const auto generation = g_bundleGenerations.find(bundleIndex);
    const auto memory = g_bundleTextureMemory.find(bundleIndex);
    if (!model || !modelOffset || generation == g_bundleGenerations.end() ||
        memory == g_bundleTextureMemory.end())
        return;
    const std::uint64_t key =
        (static_cast<std::uint64_t>(static_cast<std::uint8_t>(bundleIndex)) << 32) |
        modelOffset;
    if (g_registeredResources.find(key) != g_registeredResources.end())
        return;
    LiveVdp1Model adapted;
    if (!adapt_processed_model(model, adapted))
        return;
    // Registration has fresh native resource authority. Replace any old
    // address identity, then let inventory and first draw share this immutable
    // adaptation. Aliasing ownership retains the entire snapshot for published
    // inventory even after native retirement/address reuse.
    g_modelCache.retire(model);
    auto snapshot=g_modelCache.insert(model,std::move(adapted));
    std::shared_ptr<const LiveVdp1Model> sharedModel(snapshot,&snapshot->value);
    g_registeredResources.emplace(key, RegisteredModelResource{
        generation->second, bundleIndex, modelOffset, std::move(sharedModel), memory->second,
        g_bundleTextureEpochs.at(bundleIndex)});
    g_resourceInventoryDirty = true;
}

const std::vector<RegisteredModelResource>& published_model_resources()
{
    return g_publishedResources;
}

void notify_native_texture_write()
{
    g_textureWriteEpoch.fetch_add(1, std::memory_order_release);
}

std::uint64_t native_texture_write_epoch()
{
    return g_textureWriteEpoch.load(std::memory_order_acquire);
}

std::uint64_t published_resource_revision()
{
    return g_publishedResourceRevision;
}

void record_vdp1_ui_command(const Vdp1UiCommand& command)
{
    g_vdp1UiCommands.push_back(command);
}

const std::vector<Vdp1UiCommand>& published_vdp1_ui_commands()
{
    return g_publishedVdp1UiCommands;
}

const std::vector<RenderSubmission>& published_submissions()
{
    return g_publishedSubmissions;
}

const LiveVdp1Model* published_adapted_model(std::uint32_t index)
{
    return index < g_publishedAdaptedModels.size()
        ? &g_publishedAdaptedModels[index]->value
        : nullptr;
}

PublishedGeometryResource published_geometry_resource(std::uint32_t index,
    std::uint64_t expectedGeneration)
{
    if (!expectedGeneration || index >= g_publishedAdaptedModels.size()) return {};
    const auto& snapshot = g_publishedAdaptedModels[index];
    if (!snapshot || snapshot->generation != expectedGeneration) return {};
    // This producer namespace belongs to the single process-lifetime native
    // model cache. Snapshot generations identify immutable content; replacement
    // (including native address reuse) gets a different resource ID, not a
    // mutable revision of a previous snapshot. Do not reset/recreate the cache.
    constexpr std::uint64_t nativeSnapshotProducer = 1u;
    return {{nativeSnapshotProducer, snapshot->generation, 1u},
        std::weak_ptr<const void>{snapshot}, &snapshot->value};
}

std::uint64_t published_frame_number()
{
    return g_publishedFrameNumber;
}

std::uint32_t published_model_cache_misses()
{
    return g_publishedModelCacheMisses;
}

std::uint32_t published_explicit_static_contexts_set()
{
    return g_publishedExplicitStaticContextsSet;
}

std::uint32_t published_explicit_static_contexts_consumed()
{
    return g_publishedExplicitStaticContextsConsumed;
}

static void capture_native_point_light(SubmissionState& state)
{
    state.hasNativeModelLight = false;
    if (!&loc_601FA9E || loc_601FA9E != 0xA11D ||
        !&pointLightParams || !&pCurrentMatrix || !pCurrentMatrix) return;
    std::int32_t nativeMatrix[12];
    copyMatrixRaw(*pCurrentMatrix, nativeMatrix);
    const auto light = lagi::native_point_light(nativeMatrix, pointLightParams);
    // Sampling is limited to the first 48 point-lit model submissions
    // selected every 13th eligible submission; preserve the native evaluator.
    static unsigned pointFalloffEligible = 0;
    static unsigned pointFalloffReports = 0;
    if (pointFalloffReports < 48u && (pointFalloffEligible++ % 13u) == 0u) {
        lagi::platform::logging::writef(
            "[PointFalloffTrace] sample=%u environment=%u distance=%08X divisor=%08X "
            "zone=%s outside=%u overflow=%u source=%08X,%08X,%08X "
            "modelOrigin=%08X,%08X,%08X radius2=%08X maxDistance2=%08X "
            "vector=%d,%d,%d\n",
            pointFalloffReports, unsigned(state.fieldEnvironment),
            light.distance, light.divisor,
            light.distance < std::uint32_t(pointLightParams[4]) ? "near" : "outer",
            unsigned(light.outside), unsigned(light.divisionOverflow),
            unsigned(pointLightParams[0]), unsigned(pointLightParams[1]),
            unsigned(pointLightParams[2]),
            unsigned(nativeMatrix[3]), unsigned(nativeMatrix[7]), unsigned(nativeMatrix[11]),
            unsigned(pointLightParams[4]), unsigned(pointLightParams[3]),
            int(light.vector[0]), int(light.vector[1]), int(light.vector[2]));
        ++pointFalloffReports;
    }
    const auto* pointColor=&currentLightVector_M ? currentLightVector_M.color : state.lightColor;
    if(g_fieldActorBaseLight.active && !state.fieldEnvironment) {
        if(g_nativeSceneViewValid) {
            std::copy(pointLightParams,pointLightParams+5,state.additionalPointParams);
            std::copy(g_nativeSceneViewMatrix,g_nativeSceneViewMatrix+12,
                state.additionalPointView);
            state.additionalPointPerCorner=true;
        }
        state.additionalLight={};
        if(!light.outside) {
            std::copy(light.vector.begin(),light.vector.end(),state.additionalLight.vector);
            // Point color comes from the live native setup, not the base
            // directional color selected by capture_current_light below.
            std::copy(pointColor,pointColor+3,state.additionalLight.color);
            state.additionalLight.active=true;
        }
        if(state.additionalPointPerCorner) {
            std::copy(pointColor,pointColor+3,state.additionalLight.color);
            state.additionalLight.active=true;
        }
    } else {
        std::copy(light.vector.begin(), light.vector.end(), state.nativeModelLight);
        state.hasNativeModelLight = true;
        // This native primary point already occupies the normal light slot.
        // Transfer it into the shared corner evaluator and suppress the
        // origin-vector diffuse path to avoid doubling the contribution.
        if(g_nativeSceneViewValid) {
            state.nativePrimaryPointPerCorner=true;
            state.additionalPointPerCorner=true;
            state.additionalLight.active=true;
            std::copy(pointLightParams,pointLightParams+5,state.additionalPointParams);
            std::copy(g_nativeSceneViewMatrix,g_nativeSceneViewMatrix+12,
                state.additionalPointView);
            std::copy(pointColor,pointColor+3,state.additionalLight.color);
        }
    }
    static unsigned reports = 0;
    if (reports < 8) {
        lagi::platform::logging::writef("[NativePointLight] distance=%08X divisor=%08X outside=%u overflow=%u vector=%d,%d,%d position=%08X,%08X,%08X rangeParams=%08X,%08X color=%u,%u,%u origin=%08X,%08X,%08X\n",
            light.distance, light.divisor, light.outside ? 1u : 0u,
            light.divisionOverflow ? 1u : 0u, int(light.vector[0]), int(light.vector[1]), int(light.vector[2]),
            unsigned(pointLightParams[0]), unsigned(pointLightParams[1]), unsigned(pointLightParams[2]),
            unsigned(pointLightParams[3]), unsigned(pointLightParams[4]),
            unsigned(pointColor[2]), unsigned(pointColor[1]), unsigned(pointColor[0]),
            unsigned(nativeMatrix[3]), unsigned(nativeMatrix[7]), unsigned(nativeMatrix[11]));
        ++reports;
    }
}

void capture_field_environment_point_light()
{
    g_fieldEnvironmentPointLight={};
    if(!&loc_601FA9E || loc_601FA9E!=0xA11D || !&pointLightParams ||
       !&currentLightVector_M) return;
    std::copy(pointLightParams,pointLightParams+5,g_fieldEnvironmentPointLight.params);
    for(unsigned axis=0;axis<3;++axis) {
        g_fieldEnvironmentPointLight.color[axis]=currentLightVector_M.color[axis];
    }
    g_fieldEnvironmentPointLight.active=true;
}

static void record_transient_laser_light(std::uint64_t source,
    std::int32_t x,std::int32_t y,std::int32_t z,
    std::uint32_t packedColor,std::uint32_t range)
{
    lagi::TransientLaserLight light{};
    light.source=source;
    light.worldPosition[0]=x;
    light.worldPosition[1]=y;
    light.worldPosition[2]=z;
    // Native setupLight's packed RGB is converted to the reversed color
    // array consumed by ComputeColorFromNormal (B,G,R).
    light.color[0]=packedColor&0xFFu;
    light.color[1]=(packedColor>>8)&0xFFu;
    light.color[2]=(packedColor>>16)&0xFFu;
    light.range=range;
    const bool accepted=g_fieldLaserLights.upsert(light);
    static unsigned emitted=0;
    if (emitted<28u) {
        lagi::platform::logging::writef(
            "[FieldLaserEmit] src=%08X accepted=%u count=%u pos=%08X,%08X,%08X rgb=%u,%u,%u\n",
            unsigned(source),unsigned(accepted),unsigned(g_fieldLaserLights.count),
            unsigned(x),unsigned(y),unsigned(z),
            unsigned(light.color[2]),unsigned(light.color[1]),unsigned(light.color[0]));
        ++emitted;
    }
}

void record_transient_field_laser_light(std::uint64_t source,
    std::int32_t x,std::int32_t y,std::int32_t z,std::uint32_t packedColor)
{
    // Field special-light parameter from Azel A11D.
    record_transient_laser_light(source,x,y,z,packedColor,0x14000u);
}

void record_transient_battle_attack_light(std::uint64_t source,
    std::int32_t x,std::int32_t y,std::int32_t z,std::uint32_t packedColor)
{
    // Same four sources and one-frame latch as field effects. The battle
    // task's own active Draw callback supplies native lifecycle semantics.
    // Native projectile sprites retain their authored color; only the added
    // illumination is quarter strength to avoid RGB555 saturation.
    const std::uint32_t appliedColor=lagi::quarter_rgb888(packedColor);
    // Combat's smaller local pool retains the native point evaluator but
    // narrows the source parameter to avoid lighting distant surfaces.
    constexpr std::uint32_t kBattleRange=0x5000u;
    record_transient_laser_light(source,x,y,z,appliedColor,kBattleRange);
    static unsigned battleReports=0;
    if(battleReports++<32u)
        lagi::platform::logging::writef(
            "[BattleLightEmit] task=%08X pos=%08X,%08X,%08X nativeRgb=%06X appliedRgb=%06X range=%05X pool=%u\n",
            unsigned(source),unsigned(x),unsigned(y),unsigned(z),
            unsigned(packedColor&0xFFFFFFu),unsigned(appliedColor),
            unsigned(kBattleRange),
            unsigned(g_fieldLaserLights.count));
}

static void apply_transient_field_laser_lights(SubmissionState& state)
{
    static unsigned rejectedFrames=0;
    if (!g_completedFieldLaserLights.count) return;
    if (state.billboard || !state.hasModelMatrix) {
        if (rejectedFrames++<12u)
            lagi::platform::logging::writef("[FieldLaserSkip] billboard=%u matrix=%u viewValid=%u candidates=%u\n",
                unsigned(state.billboard),unsigned(state.hasModelMatrix),
                unsigned(g_nativeSceneViewValid),unsigned(g_completedFieldLaserLights.count));
        return;
    }
    std::int32_t nativeMatrix[12]{};
    if(g_nativeSceneViewValid && &pCurrentMatrix && pCurrentMatrix)
        copyMatrixRaw(*pCurrentMatrix,nativeMatrix);
    else
        std::copy(state.modelMatrix,state.modelMatrix+12,nativeMatrix);
    for (std::size_t i=0;i<g_completedFieldLaserLights.count;++i) {
        const auto& source=g_completedFieldLaserLights.lights[i];
        std::int32_t params[5]{};
        // Use Azel's current camera view to convert the world-space beam
        // head to the same view-space basis as the native model matrix.
        for (unsigned axis=0;axis<3;++axis) {
            if(!g_nativeSceneViewValid) {
                params[axis]=source.worldPosition[axis];
                continue;
            }
            std::int64_t value=std::int64_t(g_nativeSceneViewMatrix[axis*4+3])<<16;
            for (unsigned column=0;column<3;++column)
                value+=std::int64_t(g_nativeSceneViewMatrix[axis*4+column])*
                    source.worldPosition[column];
            params[axis]=static_cast<std::int32_t>(value>>16);
        }
        params[3]=static_cast<std::int32_t>(source.range<<12);
        const std::int32_t hi=static_cast<std::int16_t>(source.range>>8);
        params[4]=hi*hi;
        const auto result=lagi::native_point_light(nativeMatrix,params);
        static unsigned evaluations=0;
        if (evaluations++<28u)
            lagi::platform::logging::writef(
                "[FieldLaserEval] source=%08X,%08X,%08X model=%08X,%08X,%08X distance=%08X outside=%u overflow=%u vector=%d,%d,%d\n",
                unsigned(params[0]),unsigned(params[1]),unsigned(params[2]),
                unsigned(nativeMatrix[3]),unsigned(nativeMatrix[7]),unsigned(nativeMatrix[11]),
                unsigned(result.distance),unsigned(result.outside),unsigned(result.divisionOverflow),
                int(result.vector[0]),int(result.vector[1]),int(result.vector[2]));
        // A model origin may be outside the native range while individual
        // polygon corners remain inside it. Keep the source for per-corner
        // evaluation; the renderer will reject each actual corner by range.
        const unsigned slot=state.transientLaserLightCount++;
        state.transientLaserSources[slot]=source;
        auto& target=state.transientLaserLights[slot];
        std::copy(result.vector.begin(),result.vector.end(),target.vector);
        std::copy(source.color,source.color+3,target.color);
        target.active=true;
        if (state.transientLaserLightCount==lagi::kMaxTransientLaserLights)
            break;
    }
    static unsigned reports=0;
    if (reports<12 && state.transientLaserLightCount) {
        lagi::platform::logging::writef(
            "[FieldLaserLight] selected=%u candidates=%u modelOrigin=%08X,%08X,%08X\n",
            unsigned(state.transientLaserLightCount),
            unsigned(g_completedFieldLaserLights.count),
            unsigned(nativeMatrix[3]),unsigned(nativeMatrix[7]),unsigned(nativeMatrix[11]));
        ++reports;
    }
}

static void apply_field_environment_point_light(SubmissionState& state)
{
    if(!state.fieldEnvironment || state.billboard || state.hasNativeModelLight ||
       !g_fieldEnvironmentPointLight.active || !&pCurrentMatrix || !pCurrentMatrix)
        return;
    std::int32_t nativeMatrix[12];
    copyMatrixRaw(*pCurrentMatrix,nativeMatrix);
    const auto light=lagi::native_point_light(nativeMatrix,g_fieldEnvironmentPointLight.params);
    // Keep ordinary directional/ambient/material lighting. The additional
    // point contributes only positive diffuse light, before final quantization.
    // Per-corner shading still uses the same native point parameters. The
    // model-origin evaluation remains available as a compatibility fallback.
    if(g_nativeSceneViewValid) {
        std::copy(g_fieldEnvironmentPointLight.params,
            g_fieldEnvironmentPointLight.params+5,state.additionalPointParams);
        std::copy(g_nativeSceneViewMatrix,g_nativeSceneViewMatrix+12,
            state.additionalPointView);
        state.additionalPointPerCorner=true;
    }
    if(!light.outside) {
        std::copy(light.vector.begin(),light.vector.end(),state.additionalLight.vector);
        for(unsigned axis=0;axis<3;++axis) {
            state.additionalLight.color[axis]=g_fieldEnvironmentPointLight.color[axis];
        }
        state.additionalLight.active=true;
    }
    // A source outside a model origin can still light its nearest corners.
    if(state.additionalPointPerCorner) {
        std::copy(g_fieldEnvironmentPointLight.color,
            g_fieldEnvironmentPointLight.color+3,state.additionalLight.color);
        state.additionalLight.active=true;
    }
    static unsigned reports=0;
    if(reports<8) {
        lagi::platform::logging::writef(
            "[EnvironmentPointLight] applied=%u distance=%08X vector=%d,%d,%d\n",
            light.outside?0u:1u,light.distance,
            int(light.vector[0]),int(light.vector[1]),int(light.vector[2]));
        ++reports;
    }
}

void capture_field_actor_base_light(std::int32_t x,std::int32_t y,
    std::int32_t z,std::uint32_t packedColor)
{
    const std::int32_t direction[3]={x,y,z};
    for(unsigned axis=0;axis<3;++axis) {
        // Match setupLight -> setLightVector_M, including native RGB order.
        g_fieldActorBaseLight.vector[axis]=static_cast<std::int32_t>((-std::int64_t(direction[axis]))>>4);
        g_fieldActorBaseLight.color[axis]=(packedColor>>((2-axis)*8))&0xFF;
    }
    g_fieldActorBaseLight.active=true;
}

void stage_battle_point_light(const std::array<std::int32_t,3>& viewPosition,
    std::uint32_t packedColor,std::uint32_t range)
{
    g_battlePointLight.position=viewPosition;
    g_battlePointLight.range=range;
    for (unsigned channel=0;channel<3;++channel) {
        const int byte=(packedColor>>(8*channel))&0xFFu;
        g_battlePointLight.color[channel]=static_cast<std::uint16_t>(byte<128?byte:byte-256);
    }
    g_battlePointLight.active=true;
}

void clear_battle_point_light()
{
    g_battlePointLight.active=false;
}

static NativeFalloffPublisher g_nativeFalloffPublisher;

void publish_native_interpolated_falloff(const std::int16_t (&table)[32][4])
{
    g_nativeFalloffPublisher.publish(table);
}

void clear_native_interpolated_falloff()
{
    g_nativeFalloffPublisher.clear();
}

void capture_current_light(SubmissionState& state)
{
    state.interpolatedFalloff = g_nativeFalloffPublisher.current();
    if (&currentLightVector_M) {
        const bool actorBase=g_fieldActorBaseLight.active && !state.fieldEnvironment &&
            &loc_601FA9E && loc_601FA9E==0xA11D;
        for (unsigned int i = 0; i < 3; ++i) {
            state.lightVector[i] =
                actorBase ? g_fieldActorBaseLight.vector[i] : currentLightVector_M.lightVector[i].asS32();
            state.lightColor[i] =
                actorBase ? g_fieldActorBaseLight.color[i] : currentLightVector_M.color[i];
        }

        // Native scene currentLightVector_M is paired with view-relative
        // model matrices. With W=R^-1*M, the light is a covector and must
        // transform as Lworld=R^T*Lview: W^T*Lworld=M^T*Lview.
        // Keep the existing transpose (including native quantization) rather
        // than using the geometric inverse for directional light.
        if (g_viewRelativeScope || g_nativeSceneViewValid) {
            // Geometry removes the scope's own root, which can differ from
            // the last scene-camera capture for early cinematic actors. Use
            // that same basis for light so native model-space dot products
            // survive the view removal; mixing two camera roots rotates light.
            const auto* lightView = g_viewRelativeScope
                ? g_viewScopeMatrix : g_nativeSceneViewMatrix;
            const std::int32_t in[3] = {
                state.lightVector[0],
                state.lightVector[1],
                state.lightVector[2]};
            for (unsigned int axis = 0; axis < 3; ++axis) {
                std::int64_t value = 0;
                value += static_cast<std::int64_t>(
                    lightView[axis]) * in[0];
                value += static_cast<std::int64_t>(
                    lightView[4u + axis]) * in[1];
                value += static_cast<std::int64_t>(
                    lightView[8u + axis]) * in[2];
                state.lightVector[axis] =
                    static_cast<std::int32_t>(value >> 16);
            }
        }

        if (&lightSetup) {
            state.lightFalloff[0] = lightSetup.falloff[0];
            state.lightFalloff[1] = lightSetup.falloff[1];
            state.lightFalloff[2] = lightSetup.falloff[2];
        }
        state.hasLight = true;
    }
    if (g_battlePointLight.active && pCurrentMatrix) {
        std::int32_t matrix[12];
        copyMatrixRaw(*pCurrentMatrix,matrix);
        const auto light=lagi::native_battle_point_light(
            matrix,g_battlePointLight.position.data(),g_battlePointLight.range);
        std::copy(light.vector.begin(),light.vector.end(),state.nativeModelLight);
        std::copy_n(g_battlePointLight.color,3,state.lightColor);
        state.hasNativeModelLight=true;
        return;
    }
    capture_native_point_light(state);
}

void begin_view_relative_submission_scope(bool replaceSceneView)
{
    g_viewRelativeScope = false;
    if (&pCurrentMatrix && pCurrentMatrix) {
        copyMatrixRaw(*pCurrentMatrix, g_viewScopeMatrix);
        g_viewRelativeScope = true;
        // Scoped callers enter before their local model transforms. Early
        // town actors can precede this frame's camera Draw task; retain that
        // native root for presentation as well as removing it at submission.
        // A later authored camera capture remains free to replace this view.
        if (!g_nativeSceneViewValid || replaceSceneView) {
            std::memcpy(g_nativeSceneViewMatrix, g_viewScopeMatrix,
                sizeof(g_nativeSceneViewMatrix));
            g_nativeSceneViewValid = true;
        }
    }
}

void end_view_relative_submission_scope()
{
    g_viewRelativeScope = false;
}

void capture_native_scene_view_matrix()
{
    if (&pCurrentMatrix && pCurrentMatrix) {
        copyMatrixRaw(*pCurrentMatrix, g_nativeSceneViewMatrix);
        g_nativeSceneViewValid = true;
    }
}

bool native_scene_view_matrix(std::int32_t out[12])
{
    if (!out || !g_nativeSceneViewValid)
        return false;
    std::memcpy(out, g_nativeSceneViewMatrix, sizeof(g_nativeSceneViewMatrix));
    return true;
}

void set_town_submission_context(
    std::int8_t bundleIndex,
    std::uint32_t cellIndex,
    std::uint32_t objectIndex,
    std::uint32_t modelTableOffset,
    const SubmissionState& state)
{
    g_pendingTownSubmission = {};
    g_pendingTownSubmission.bundleIndex = bundleIndex;
    g_pendingTownSubmission.cellIndex = cellIndex;
    g_pendingTownSubmission.objectIndex = objectIndex;
    g_pendingTownSubmission.modelTableOffset = modelTableOffset;
    g_pendingTownSubmission.state = state;
    g_hasPendingTownSubmission = true;
    if (!state.dynamic)
        ++g_explicitStaticContextsSet;
}

static void capture_runtime_state(bool billboard)
{
    g_lastState = {};
    g_lastState.billboard = billboard;
    // Field mode still defaults task-owned submissions to dynamic, but the
    // native field view is now removed below so every submission presented by
    // Neptune uses world-space geometry. Explicit environment-grid contexts
    // can therefore opt into the static cache without affecting actors,
    // effects, moving machinery, or billboards.
    g_lastState.dynamic =
        g_forceDynamicSubmissions || g_viewRelativeScope || billboard;

    // Azel's pCurrentMatrix contains camera/view and model transforms at the
    // normal submission boundary. All native scenes strip the captured view;
    // town view-relative scopes use their existing scoped view snapshot.
    if (&pCurrentMatrix && pCurrentMatrix) {
        if (g_viewRelativeScope) {
            removeViewTransform(
                g_viewScopeMatrix,
                *pCurrentMatrix,
                g_lastState.modelMatrix);
        } else if (g_nativeSceneViewValid) {
            // Native submissions are authored under Azel's current view matrix.
            // Remove only that native camera transform so Neptune receives a
            // stable world-space model transform and can apply the native
            // camera exactly once at presentation.
            removeViewTransform(
                g_nativeSceneViewMatrix,
                *pCurrentMatrix,
                g_lastState.modelMatrix);
        } else {
            copyMatrixRaw(*pCurrentMatrix, g_lastState.modelMatrix);
        }
        g_lastState.hasModelMatrix = true;
    }

    capture_current_light(g_lastState);
    apply_transient_field_laser_lights(g_lastState);
}

const std::vector<lagi::NativeAnimatedPolygonColor>& published_animated_colors()
{
    return g_publishedAnimatedColors;
}

static void record_submission(sProcessed3dModel* model, bool billboard,
    const std::uint8_t* animatedColors=nullptr,
    bool nativeTownShadow=false,std::uint16_t nativeTownShadowOffset=0)
{
    if (!model)
        return;

    ++g_submissionCount;
    g_lastModel = model;
    if (g_hasPendingTownSubmission &&
        !g_pendingTownSubmission.state.dynamic &&
        !billboard)
        ++g_explicitStaticContextsConsumed;
    if (g_hasPendingTownSubmission) {
        // Capture Azel's actual object-origin view depth before the explicit
        // static context replaces the normal runtime-captured submission state.
        // For a rigid model, pCurrentMatrix[2][3] is the model origin's view Z
        // in 16.16 fixed point; retain the absolute depth for diagnostics.
        if (!g_pendingTownSubmission.state.dynamic &&
            !billboard &&
            &pCurrentMatrix && pCurrentMatrix) {
            const std::int32_t viewZ = pCurrentMatrix->m[2][3].asS32();
            g_pendingTownSubmission.state.nativeViewDepthRaw =
                viewZ < 0 ? -viewZ : viewZ;
            g_pendingTownSubmission.state.hasNativeViewDepth = true;
        }

        // For rigid FLD_A3 environment submissions, validate that the
        // generated static hook's world-space matrix/light pair is equivalent
        // to the native Azel view-space pair at this exact draw boundary.
        if (g_staticLightingCompareBudget != 0u &&
            !g_pendingTownSubmission.state.dynamic &&
            !billboard &&
            g_forceDynamicSubmissions &&
            g_nativeSceneViewValid &&
            &pCurrentMatrix && pCurrentMatrix &&
            &currentLightVector_M) {
            std::int32_t actualWorld[12]{};
            removeViewTransform(
                g_nativeSceneViewMatrix, *pCurrentMatrix, actualWorld);

            std::int32_t nativeModelLight[3]{};
            std::int32_t syntheticModelLight[3]{};
            for (unsigned int axis = 0; axis < 3; ++axis) {
                std::int64_t native = 0;
                native += static_cast<std::int64_t>(
                    pCurrentMatrix->m[0][axis].asS32()) *
                    currentLightVector_M.lightVector[0].asS32();
                native += static_cast<std::int64_t>(
                    pCurrentMatrix->m[1][axis].asS32()) *
                    currentLightVector_M.lightVector[1].asS32();
                native += static_cast<std::int64_t>(
                    pCurrentMatrix->m[2][axis].asS32()) *
                    currentLightVector_M.lightVector[2].asS32();
                nativeModelLight[axis] =
                    static_cast<std::int32_t>(native >> 16);

                std::int64_t synthetic = 0;
                synthetic += static_cast<std::int64_t>(
                    g_pendingTownSubmission.state.modelMatrix[axis]) *
                    g_pendingTownSubmission.state.lightVector[0];
                synthetic += static_cast<std::int64_t>(
                    g_pendingTownSubmission.state.modelMatrix[4u + axis]) *
                    g_pendingTownSubmission.state.lightVector[1];
                synthetic += static_cast<std::int64_t>(
                    g_pendingTownSubmission.state.modelMatrix[8u + axis]) *
                    g_pendingTownSubmission.state.lightVector[2];
                syntheticModelLight[axis] =
                    static_cast<std::int32_t>(synthetic >> 16);
            }

            std::int32_t maxBasisDelta = 0;
            std::int32_t maxTranslationDelta = 0;
            for (unsigned int row = 0; row < 3; ++row) {
                for (unsigned int col = 0; col < 3; ++col) {
                    const unsigned int i = row * 4u + col;
                    const std::int32_t delta = static_cast<std::int32_t>(
                        std::llabs(
                            static_cast<long long>(actualWorld[i]) -
                            static_cast<long long>(
                                g_pendingTownSubmission.state.modelMatrix[i])));
                    maxBasisDelta = std::max(maxBasisDelta, delta);
                }
                const unsigned int i = row * 4u + 3u;
                const std::int32_t delta = static_cast<std::int32_t>(
                    std::llabs(
                        static_cast<long long>(actualWorld[i]) -
                        static_cast<long long>(
                            g_pendingTownSubmission.state.modelMatrix[i])));
                maxTranslationDelta =
                    std::max(maxTranslationDelta, delta);
            }

            const std::int32_t lightDelta0 =
                std::abs(nativeModelLight[0] - syntheticModelLight[0]);
            const std::int32_t lightDelta1 =
                std::abs(nativeModelLight[1] - syntheticModelLight[1]);
            const std::int32_t lightDelta2 =
                std::abs(nativeModelLight[2] - syntheticModelLight[2]);

            lagi::platform::logging::writef(
                "[FieldLightCompare] cell=%u obj=%08X model=%08X "
                "basisDelta=%d transDelta=%d "
                "nativeLight=(%d,%d,%d) synthLight=(%d,%d,%d) "
                "lightDelta=(%d,%d,%d)\n",
                g_pendingTownSubmission.cellIndex,
                g_pendingTownSubmission.objectIndex,
                g_pendingTownSubmission.modelTableOffset,
                maxBasisDelta,
                maxTranslationDelta,
                nativeModelLight[0],
                nativeModelLight[1],
                nativeModelLight[2],
                syntheticModelLight[0],
                syntheticModelLight[1],
                syntheticModelLight[2],
                lightDelta0,
                lightDelta1,
                lightDelta2);
            --g_staticLightingCompareBudget;
        }

        g_lastState = g_pendingTownSubmission.state;
        g_lastState.billboard = billboard;
        // Explicit environment contexts carry world-space geometry, but the
        // point evaluator needs the live original native matrix at this draw.
        capture_native_point_light(g_lastState);
        apply_field_environment_point_light(g_lastState);
        apply_transient_field_laser_lights(g_lastState);
    } else {
        capture_runtime_state(billboard);
    }

    lagi::scene_bridge::capture_local_coordinates(
        g_lastState.localCoordinatesX, g_lastState.localCoordinatesY);
    // A post-projection offset depends on the current view, not a static
    // world mesh cache. Normal centered environment submissions stay cached.
    if (g_lastState.localCoordinatesX != 176 ||
        g_lastState.localCoordinatesY != 112)
        g_lastState.dynamic = true;

    std::int32_t adaptedIndex = -1;
    auto cached = g_modelCache.find(model);
    if (!cached) {
        ++g_modelCacheMisses;
        LiveVdp1Model adapted{};
        if (adapt_processed_model(model, adapted))
            cached = g_modelCache.insert(model, std::move(adapted));
        else {
            // Bound failure reporting by model identity; a failed actor must
            // not turn this diagnostic into a per-frame logging workload.
            static const sProcessed3dModel* rejected[16]{};
            static unsigned rejectedCount = 0;
            bool reported = false;
            for (unsigned i = 0; i < rejectedCount; ++i)
                reported |= rejected[i] == model;
            if (!reported && rejectedCount < 16u) {
                rejected[rejectedCount++] = model;
                lagi::platform::logging::writef(
                    "[NativeModelAdaptRejected] model=%p billboard=%u explicit=%u\n",
                    model, billboard, g_hasPendingTownSubmission);
            }
        }
    }
    if (cached) {
        g_lastAdaptedModel = &cached->value;
        g_adaptedModels.push_back(cached);
        adaptedIndex = static_cast<std::int32_t>(g_adaptedModels.size() - 1u);

    } else {
        g_lastAdaptedModel = nullptr;
    }
    // Camp floor-effect source audit. Identify the two authored six-quad
    // models by their VDP1 material pattern, not by frame-local polygon IDs.
    // Capture Azel's actual 16.16 submission matrix BEFORE camera removal
    // is evaluated again, alongside the view and resulting world matrix.
    // Read-only, bounded, and shared across the whole run (not per frame).
    static unsigned campCircleMatrixAuditBudget=8u;
    if(campCircleMatrixAuditBudget && cached &&
       cached->value.polygons.size()==6u && !billboard) {
        const auto& quads=cached->value.polygons;
        unsigned matching=0u, flat=0u;
        for(const auto& q:quads)
            if(q.cmdColr==0x2100u &&
               (q.cmdPmod==0x0480u || q.cmdPmod==0x0440u))
                ++matching;
        for(const auto& vertex:cached->value.vertices)
            if(vertex.y==0.0f)++flat;
        if(matching==6u && flat==cached->value.vertices.size()) {
            --campCircleMatrixAuditBudget;
            std::int32_t current[12]{};
            const bool hasCurrent=(&pCurrentMatrix && pCurrentMatrix);
            if(hasCurrent)copyMatrixRaw(*pCurrentMatrix,current);
            const bool hasView=g_viewRelativeScope || g_nativeSceneViewValid;
            const std::int32_t* view=g_viewRelativeScope ?
                g_viewScopeMatrix : g_nativeSceneViewMatrix;
            std::int32_t reconstructed[12]{};
            if(hasCurrent && hasView)
                removeViewTransform(view,*pCurrentMatrix,reconstructed);
            lagi::platform::logging::writef(
                "[CampCircleMatrix] model=%p submission=%u explicit=%u "
                "viewScope=%u hasView=%u hasCurrent=%u "
                "sourceY=%.8f currentY=%d viewY=%d recomputedY=%d "
                "publishedY=%d deltaPublished=%d "
                "currentYBasis=(%d,%d,%d) "
                "viewYBasis=(%d,%d,%d) "
                "worldYBasis=(%d,%d,%d) "
                "worldT=(%d,%d,%d) local=(%d,%d)\n",
                static_cast<void*>(model),g_submissionCount,
                unsigned(g_hasPendingTownSubmission),
                unsigned(g_viewRelativeScope),unsigned(hasView),
                unsigned(hasCurrent),double(cached->value.vertices[0].y),
                current[7],hasView?view[7]:0,
                hasCurrent&&hasView?reconstructed[7]:0,
                g_lastState.modelMatrix[7],
                hasCurrent&&hasView ?
                    g_lastState.modelMatrix[7]-reconstructed[7]:0,
                current[4],current[5],current[6],
                hasView?view[4]:0,hasView?view[5]:0,hasView?view[6]:0,
                g_lastState.modelMatrix[4],g_lastState.modelMatrix[5],
                g_lastState.modelMatrix[6],
                g_lastState.modelMatrix[3],g_lastState.modelMatrix[7],
                g_lastState.modelMatrix[11],
                int(g_lastState.localCoordinatesX),int(g_lastState.localCoordinatesY));
            // Diagnostic only: forward-project the published world matrix
            // through the SAME captured Azel view and compare it against the
            // original pCurrentMatrix. A nonzero residual distinguishes an
            // invalid inverse/scope from a later compositor problem.
            if (hasCurrent && hasView) {
                std::int32_t roundTrip[12]{};
                std::int32_t basisMaxError=0;
                for(unsigned row=0;row<3;++row) {
                    for(unsigned col=0;col<4;++col) {
                        std::int64_t sum=col==3 ?
                            (std::int64_t(view[row*4+3])*65536) : 0;
                        for(unsigned k=0;k<3;++k)
                            sum+=std::int64_t(view[row*4+k]) *
                                 g_lastState.modelMatrix[k*4+col];
                        roundTrip[row*4+col]=std::int32_t(sum>>16);
                        if(col<3) {
                            const auto difference=std::int64_t(
                                roundTrip[row*4+col])-current[row*4+col];
                            const auto absolute=difference<0?-difference:difference;
                            if(absolute>basisMaxError)
                                basisMaxError=std::int32_t(absolute);
                        }
                    }
                }
                const auto& vertex=cached->value.vertices[0];
                const double source[3]={double(vertex.x),double(vertex.y),
                    double(vertex.z)};
                double original[3]{},reprojected[3]{};
                for(unsigned row=0;row<3;++row) {
                    original[row]=double(current[row*4+3])/65536.0;
                    reprojected[row]=double(roundTrip[row*4+3])/65536.0;
                    for(unsigned col=0;col<3;++col) {
                        original[row]+=source[col]*
                            (double(current[row*4+col])/65536.0);
                        reprojected[row]+=source[col]*
                            (double(roundTrip[row*4+col])/65536.0);
                    }
                }
                lagi::platform::logging::writef(
                    "[CampCircleRoundTrip] model=%p submission=%u "
                    "scope=%u viewValid=%u explicit=%u "
                    "viewT=(%d,%d,%d) currentT=(%d,%d,%d) "
                    "worldT=(%d,%d,%d) returnT=(%d,%d,%d) "
                    "translationError=(%lld,%lld,%lld) basisMaxError=%d "
                    "source=(%.8f,%.8f,%.8f) "
                    "azelView=(%.8f,%.8f,%.8f) "
                    "neptuneView=(%.8f,%.8f,%.8f) "
                    "delta=(%.8f,%.8f,%.8f)\n",
                    static_cast<void*>(model),g_submissionCount,
                    unsigned(g_viewRelativeScope),unsigned(g_nativeSceneViewValid),
                    unsigned(g_hasPendingTownSubmission),
                    view[3],view[7],view[11],current[3],current[7],current[11],
                    g_lastState.modelMatrix[3],g_lastState.modelMatrix[7],
                    g_lastState.modelMatrix[11],roundTrip[3],roundTrip[7],
                    roundTrip[11],
                    static_cast<long long>(std::int64_t(roundTrip[3])-current[3]),
                    static_cast<long long>(std::int64_t(roundTrip[7])-current[7]),
                    static_cast<long long>(std::int64_t(roundTrip[11])-current[11]),
                    basisMaxError,source[0],source[1],source[2],
                    original[0],original[1],original[2],
                    reprojected[0],reprojected[1],reprojected[2],
                    reprojected[0]-original[0],
                    reprojected[1]-original[1],
                    reprojected[2]-original[2]);
            }
        }
    }
    RenderSubmission submission = g_hasPendingTownSubmission
        ? g_pendingTownSubmission : RenderSubmission{};
    submission.model = model;
    submission.modelGeneration = cached ? cached->generation : 0;
    submission.adaptedModelIndex = adaptedIndex;
    submission.submissionAuditId=g_submissionAuditId;
    if (g_submissionAuditId) {
        unsigned mesh=0, polygons=0;
        if(cached) {
            polygons=unsigned(cached->value.polygons.size());
            for(const auto& polygon:cached->value.polygons)
                mesh+=bool(polygon.cmdPmod&0x0100u);
        }
        lagi::platform::logging::writef("[NativeEffectSubmit] id=%u model=%p generation=%llu accepted=%u polygons=%u mesh=%u\n",
            unsigned(g_submissionAuditId),static_cast<void*>(model),
            static_cast<unsigned long long>(submission.modelGeneration),unsigned(cached!=nullptr),polygons,mesh);
    }
    submission.state = g_lastState;
    submission.nativeTownShadow=nativeTownShadow;
    submission.nativeTownShadowOffset=nativeTownShadow?nativeTownShadowOffset:0;
    if(animatedColors && cached) {
        const auto start=g_animatedColors.size();
        const bool valid=lagi::nativeColorRecords(animatedColors,cached->value.polygons.size(),
            [](const lagi::NativeAnimatedPolygonColor& c){g_animatedColors.push_back(c);});
        if(!valid)g_animatedColors.resize(start);
        submission.state.animatedColorStart=static_cast<std::uint32_t>(start);
        submission.state.animatedColorCount=static_cast<std::uint32_t>(g_animatedColors.size()-start);
        submission.state.dynamic=true;
        static unsigned colorReports=0;
        if(colorReports<8 && (!valid || submission.state.animatedColorCount)) {
            ++colorReports;
            lagi::platform::logging::writef(
                "[NativeColorAnimation] valid=%u polygons=%u updates=%u extraPasses=0\n",
                valid?1u:0u,static_cast<unsigned>(cached->value.polygons.size()),
                submission.state.animatedColorCount);
        }
    }
#if LAGI_BATTLE_MATRIX_TRACE
    if(g_battleMatrixScope) {
        if(g_hasPendingTownSubmission)++g_battleMatrixMissing;
        else captureBattleMatrixSample(submission.state);
    }
#endif
    g_submissions.push_back(submission);
    g_pendingTownSubmission = {};
    g_hasPendingTownSubmission = false;

    if (!g_reportedFirstSubmission) {
        lagi::platform::renderer::status(
            billboard
                ? "[PASS] AZEL LIVE BILLBOARD SUBMISSION"
                : "[PASS] AZEL LIVE MODEL SUBMISSION",
            0xFF70E0A0u);
        g_reportedFirstSubmission = true;
    }

    if (g_lastAdaptedModel && !g_reportedFirstAdaptedModel) {
        lagi::platform::renderer::status(
            "[PASS] AZEL MODEL -> VDP1 SOURCE",
            0xFF70E0A0u);
        g_reportedFirstAdaptedModel = true;
    }
}

void submit_native_town_shadow(sProcessed3dModel* model,std::uint16_t offset)
{
    record_submission(model,false,nullptr,true,offset);
}

} // namespace lagi::azel_bridge

// These are the same render-boundary symbols used throughout Azel field,
// town, battle, dragon, and menu code. Desktop Azel implements them in
// 3dEngine_flush.cpp; that implementation is excluded by USE_NULL_RENDERER.
// Lagi owns the Vita implementation.
void addObjectToDrawList(sProcessed3dModel* model)
{
    lagi::azel_bridge::record_submission(model, false);
}

void addObjectToDrawListWithColorAnimation(sProcessed3dModel* model,const std::uint8_t* colors)
{
    lagi::azel_bridge::record_submission(model,false,colors);
}

void addBillBoardToDrawList(sProcessed3dModel* model)
{
    lagi::azel_bridge::record_submission(model, true);
}

sProcessed3dModel* drawCurrentObjectInstanced(
    sProcessed3dModel* model,
    sProcessed3dModel*)
{
    lagi::azel_bridge::record_submission(model, false);
    return model;
}
