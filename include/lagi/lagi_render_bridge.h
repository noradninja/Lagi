#pragma once

#include <cstdint>
#include <array>
#include <vector>
#include <memory>
#include "lagi/lagi_additive_light.h"
#include "lagi/lagi_transient_laser_lights.h"
#include "lagi/native_color_animation.h"
#include "lagi/native_falloff_snapshot.h"
#include "neptune/geometry_resource_key.h"

struct sProcessed3dModel;
void addObjectToDrawListWithColorAnimation(sProcessed3dModel*,const std::uint8_t*);

namespace lagi::azel_bridge {

struct LiveVdp1Model;

struct RegisteredModelResource {
    std::uint64_t bundleGeneration = 0;
    std::int8_t bundleIndex = -1;
    std::uint32_t modelOffset = 0;
    std::shared_ptr<const LiveVdp1Model> model;
    // Immutable Saturn VDP1 address space captured after this bundle's load.
    // Palette state remains frame-owned and must be resolved by the consumer.
    std::shared_ptr<const std::vector<std::uint8_t>> textureMemory;
    std::uint64_t textureWriteEpoch = 0;
};

// Registration is not a draw submission. Call after native bundle/character
// loading completes; publish immutable resources only at publish_frame().
void notify_native_bundle_loaded(std::int8_t bundleIndex);
void register_native_model_resource(std::int8_t bundleIndex,
    std::uint32_t modelOffset, sProcessed3dModel* model);
const std::vector<RegisteredModelResource>& published_model_resources();
void notify_native_texture_write();
std::uint64_t native_texture_write_epoch();
std::uint64_t published_resource_revision();

struct SubmissionState {
    std::uint32_t animatedColorStart=0,animatedColorCount=0;
    // VDP1 local origin at the draw boundary, not the restored end-frame state.
    std::int16_t localCoordinatesX = 176;
    std::int16_t localCoordinatesY = 112;
    std::int32_t modelMatrix[12]{};
    std::int32_t lightVector[3]{};
    // Original point evaluator has already transformed/quantized this light
    // through the native view/model matrix; never rotate it a second time.
    std::int16_t nativeModelLight[3]{};
    bool hasNativeModelLight = false;
    AdditionalModelLight additionalLight{};
    // Native point source retained for the optional per-corner evaluator.
    std::int32_t additionalPointParams[5]{};
    std::int32_t additionalPointView[12]{};
    bool additionalPointPerCorner = false;
    bool nativePrimaryPointPerCorner = false;
    std::array<AdditionalModelLight, lagi::kMaxTransientLaserLights> transientLaserLights{};
    std::uint8_t transientLaserLightCount = 0;
    // Raw Azel world-space shot positions for optional per-corner evaluation.
    std::array<lagi::TransientLaserLight, lagi::kMaxTransientLaserLights> transientLaserSources{};
    std::uint16_t lightColor[3]{};
    std::uint32_t lightFalloff[3]{};

    // Diagnostic-only native object-origin depth captured from Azel's actual
    // view-space pCurrentMatrix at addObjectToDrawList(). 16.16 fixed point.
    std::int32_t nativeViewDepthRaw = 0;
    bool hasNativeViewDepth = false;

    bool hasModelMatrix = false;
    bool hasLight = false;
    bool billboard = false;

    // Task-owned objects can move independently of the cell/static cache.
    // The backend still consumes the same normal Azel model submission.
    bool dynamic = false;
    // Explicit native field-grid geometry, not inferred from texture/model IDs.
    // May receive the frame's field special point light after native cleanup.
    bool fieldEnvironment = false;
    // Non-null only when the native interpolated generator owns falloff.
    NativeFalloffSnapshot interpolatedFalloff;
};

struct Vdp1UiCommand {
    std::uint16_t cmdCtrl = 0;
    std::uint16_t cmdPmod = 0;
    std::uint16_t cmdColr = 0;
    std::uint16_t cmdSrca = 0;
    std::uint16_t cmdSize = 0;
    bool hasGouraud = false;
    std::uint16_t gouraud[4]{0x4210, 0x4210, 0x4210, 0x4210};
    // Azel attaches normalized VDP1 depth to scene-space sprites. Preserve it
    // so Neptune can compose far-plane sprites between VDP2 and 3D geometry
    // without classifying commands by field/texture identity.
    float depth = 0.0f;
    bool hasDepth = false;
    // Explicit scene depth from the native producer, in engine world units.
    // Do not derive it from the lossy Saturn bucket key or texture identity.
    float viewZ[4]{};
    bool hasWorldDepth = false;
    // Native packet ordering metadata is distinct from desktop normalized
    // depth. Preserve it without guessing a world/HUD class from texture IDs.
    std::uint16_t nativeSortKey = 0;
    bool hasNativeSortKey = false;
    bool fieldRadar = false;
    // 1=upper decoration, 2=lower connector; explicit native HUD draw tag.
    std::uint8_t battleHudExtension = 0;
    bool leftEdgeAnchored = false;
    std::int16_t leftEdgeOrigin = 0;
    std::int16_t xa = 0, ya = 0;
    std::int16_t xb = 0, yb = 0;
    std::int16_t xc = 0, yc = 0;
    std::int16_t xd = 0, yd = 0;
};

struct RenderSubmission {
    sProcessed3dModel* model = nullptr;
    std::uint64_t modelGeneration = 0;
    std::int32_t adaptedModelIndex = -1;
    std::int8_t bundleIndex = -1;
    std::uint32_t cellIndex = 0;
    std::uint32_t objectIndex = 0;
    std::uint32_t modelTableOffset = 0;
    SubmissionState state{};
    // Proven producer role; independent of material, model pointer and
    // physical polygon slot. The same model could be submitted normally.
    // Optional one-shot, frame-owned provenance only. Never used for rendering decisions.
    std::uint32_t submissionAuditId=0;
    bool nativeTownShadow=false;
    std::uint16_t nativeTownShadowOffset=0;
};

// Same native model submission boundary, with an explicit authored role.
// No change to transform, light, visibility, or ordering.
void submit_native_town_shadow(sProcessed3dModel* model,std::uint16_t offset);

// Reset per-frame submission diagnostics before Azel task draw execution.
void begin_frame(bool forceDynamicSubmissions = false);
// Producer-only diagnostic scope. Zero disables; return previous scope for restoration.
std::uint32_t set_submission_audit_id(std::uint32_t id);

// Call on the task/producer thread before destroying a temporary native model.
// Published geometry remains owned by its frame; the raw identity is opaque.
void retire_native_model(sProcessed3dModel* model);

// User-requested environment extension of the accepted field special light.
// Called after native point setup/color/falloff, before its normal cleanup.
// Frame-owned: begin_frame clears it, leaving menus/towns and later frames alone.
void capture_field_environment_point_light();
void stage_battle_point_light(const std::array<std::int32_t,3>& viewPosition,
    std::uint32_t packedColor,std::uint32_t range);
void clear_battle_point_light();
// Producer thread only: Azel owns shot position, color and lifetime.
// The shared transient-light frame is cleared at begin_frame().
void record_transient_field_laser_light(std::uint64_t source,
    std::int32_t x,std::int32_t y,std::int32_t z,std::uint32_t packedColor);
// Native battle homing-laser and gunshot source handoff; shares the four-slot
// pool and a single per-corner accumulator with field shots.
void record_transient_battle_attack_light(std::uint64_t source,
    std::int32_t x,std::int32_t y,std::int32_t z,std::uint32_t packedColor);
// Native setupLight inputs for the ordinary actor directional light. Preserve
// its direction and packed RGB while the point selector is temporarily active.
void capture_field_actor_base_light(std::int32_t x,std::int32_t y,
    std::int32_t z,std::uint32_t packedColor);

// Number of model submissions observed through Azel's native render boundary
// during the current frame.
std::uint32_t submission_count();

// Bounded callers may inspect native actor/view transforms without changing
// the matrix stack, visibility, or submitted model.
void trace_actor_submission_matrix(const char* label);
#if LAGI_BATTLE_MATRIX_TRACE
// Only generated native battleDragon Draw enters this diagnostic scope.
void begin_battle_dragon_matrix_trace();
void end_battle_dragon_matrix_trace();
struct BattleDragonMatrixTraceScope {
    BattleDragonMatrixTraceScope(){begin_battle_dragon_matrix_trace();}
    ~BattleDragonMatrixTraceScope(){end_battle_dragon_matrix_trace();}
    BattleDragonMatrixTraceScope(const BattleDragonMatrixTraceScope&)=delete;
    BattleDragonMatrixTraceScope& operator=(const BattleDragonMatrixTraceScope&)=delete;
};
#endif

// Most recently submitted Azel processed model. This remains opaque at the
// bridge layer until the live-model adapter converts it to Vdp1ModelSource.
sProcessed3dModel* last_model();

// CPU-side VDP1 model produced from the last live Azel submission.
// Null until a submitted sProcessed3dModel has been adapted successfully.
const LiveVdp1Model* last_adapted_model();

// Transform/light state captured at the same addObjectToDrawList boundary.
const SubmissionState& last_submission_state();

// Ordered submissions being produced by the current Azel task frame.
const std::vector<RenderSubmission>& submissions();
const LiveVdp1Model* adapted_model(std::uint32_t index);

// Publish the completed task frame for renderer consumption. The published
// vectors are not modified by the next begin_frame()/task pass, which gives
// the renderer a stable frame boundary for the later threaded handoff.
void publish_frame(bool retainPreviousScene=false);
void record_vdp1_ui_command(const Vdp1UiCommand& command);
const std::vector<Vdp1UiCommand>& published_vdp1_ui_commands();

const std::vector<RenderSubmission>& published_submissions();
const std::vector<lagi::NativeAnimatedPolygonColor>& published_animated_colors();
const LiveVdp1Model* published_adapted_model(std::uint32_t index);

// Resource identity is attached to the immutable published snapshot, not
// the native address. Weak ownership permits renderer-side retirement only
// after both producer and published frames release that exact snapshot.
struct PublishedGeometryResource {
    neptune::GeometryResourceKey key{};
    std::weak_ptr<const void> owner;
    // Borrowed only while the consumer holds this published frame.
    const LiveVdp1Model* model=nullptr;
};
PublishedGeometryResource published_geometry_resource(std::uint32_t index,
    std::uint64_t expectedGeneration);
std::uint64_t published_frame_number();

// Number of previously unseen native model identities adapted while building
// the published Azel frame. Used only for field-streaming diagnostics.
std::uint32_t published_model_cache_misses();

// Diagnostic counts for explicitly supplied non-dynamic submission contexts.
// "Set" proves the generated draw hook ran; "consumed" proves the following
// native model submission received that context at the bridge boundary.
std::uint32_t published_explicit_static_contexts_set();
std::uint32_t published_explicit_static_contexts_consumed();

// Copy Azel's current lighting payload into an explicitly constructed
// submission state without also inheriting pCurrentMatrix (which may already
// contain the camera/view transform).
// Native generators run on the game/task thread; published submissions retain
// immutable tables independently of subsequent generator writes.
void publish_native_interpolated_falloff(const std::int16_t (&table)[32][4]);
void clear_native_interpolated_falloff();
void capture_current_light(SubmissionState& state);

// Begin/end a draw scope where Azel's pCurrentMatrix is already view-space.
// Submissions inside the scope are converted back to world space before they
// are published to Neptune.
void begin_view_relative_submission_scope(bool replaceSceneView = false);
void end_view_relative_submission_scope();

// Field mode publishes Azel's native view matrix explicitly. The camera task
// captures it after applyCameraStatusToEngine(), then normal mode-3 model
// submissions can remove that view transform before reaching Neptune.
void capture_native_scene_view_matrix();
bool native_scene_view_matrix(std::int32_t out[12]);

void set_town_submission_context(
    std::int8_t bundleIndex,
    std::uint32_t cellIndex,
    std::uint32_t objectIndex,
    std::uint32_t modelTableOffset,
    const SubmissionState& state);

} // namespace lagi::azel_bridge
