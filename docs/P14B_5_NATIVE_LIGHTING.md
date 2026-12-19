# P1.4B.5 — native lighting

## 5A. O.6D.5 receipt and decision

The 2026-12-19 211741 device log for the [balanced replay](P14B_O6D5_CPU_REPLAY.md)
has 48 valid publications, six reference comparisons, no out-of-bounds
vertices, extra coarse decisions or replay mismatches. The 31 rebuilt grids
cost a median 2736 us. The 17 retained grids cost 1199 us. Local boxes saw
3821 hits, 77 builds, 368 fallbacks. None of the 48 CPU pairs broke even.
Among wider CPU samples with candidates, median net was -2720.5 us
(rebuilt, n=8) and -1233.5 us (retained, n=4). Even publication 2040
with 237 candidate quads saved 1414 us before 3666 us of detection.
These are CPU replays. GPU and actual draw submission savings are unknown.
Keep the diagnostics available and defer O.6E. Disable occlusion for 5G.

34 ordinary ScenePerf observations above 4400 primary requests had
median light 8171.5 us and estimated render plus tasks 34763 us. The
29 light observations at 800–1400 requests and over 1200 polygons had
median light 2394 us. This motivates reducing the cost per requested
corner across views. The earlier quotient, NEON rotation, shade-grid
and cross-light view reuse experiments remain off.

## 5B. Trace and identity boundary

* lagi_live_model_adapter.cpp validates native indices and emits ABC/ACD.
  positionSources already caches the first expanded slot for each native
  index, even when a face is reversed. Its lifetime is the adapted snapshot.
* published_geometry_resource in lagi_render_bridge.cpp checks the current
  publication index and immutable generation. Model identity alone cannot
  identify a placement, light state or animation frame.
* appendSceneModel uses the same position map to transform shared vertices.
  SceneSubmissionRange proves a physical model extent. The descriptors
  are later sorted by Azel order, so lighting cannot walk them as a
  physical-order array. Edge and synthesized shadows can lie outside it.
* traverseTownLighting filters visibility, record mode, authored normals,
  light validity and conservative range. NativeFrameCornerCache currently
  hashes three world-coordinate words and the frame-local light index.
  Only the primary per-position contribution may be shared. Preserve each
  corner's normal, base color, falloff, transient lights and RGB555 output.
* Keep all decisions inside Neptune. No changes to Azel producers, scene
  timing policy, shader precision, rendering resolution or draw ordering.

## 5C-D. Two primary lookup strategies

Use the cached first vertex of each native position as an index into
a placement-local table. ABCD use expanded slots 0, 1, 2 and 5. The
first slot can be hidden. Only the first eligible visible use needs
to supply coordinates. Check all three float words on every reuse.
Preserve accepted and rejected results. Equal position bits on two
different native indices need not share a job.

Direct evaluates on demand. Batch prewalks eligible visible corners of
the current submission after its first actual point request, evaluates
the dense job array, then serves corners from that array. Include setup,
resource resolution, range ownership, table resets and batch work in
the timing. Unowned polygons, stale or unversioned resources, mixed
light slots and missing topology retain scalar evaluation. Invalid
source references and position mismatches also fall back and invalidate
the sample. Release borrowed references at the end of each traversal.

## 5E-F. Comparison and instrumentation

On eligible publications divisible by 120, after the live render timer,
run three verification traversals and six timed traversals. No omission
mask bits are set. Replay has private frame caches and color storage.
Each warm candidate must match the reference point decision, active
state, vector and color at every request. Compare all visible RGB555
quads to the live output after every pass, outside timing. Compare
reference requests and hits to live counts. Require equal candidate
request, group and unique counts. Mark any discrepancy invalid.

A is the existing frame cache, B direct and C batch. Rotate ABCCBA,
BCAACB and CABBAC. Every fifth publication sampled runs A in all
six timed slots to measure order effects. Its warm verification still
checks B and C. Pair means round up at half a microsecond. Positive
net is reference minus candidate. Controls measure drift, never savings.
The same replay dispatch and timing harness serve all variants. A
production implementation could differ in code layout and cache cost.
scratchBytes tracks vector capacity for the audit and batch, excluding
renderer caches, allocator overhead and stack. benchUs includes warmup
and checks up to logging. No measurements of GPU cost or production FPS.

## 5G. Hardware gate

Implementation 47db1d2. Vita Release, full resolution, stochastic
filtering, dither lookup, optimized Neptune and render bridge, retained
color probe and Caravan including shop enabled. With the O.6D.5 cache,
use these CMake overrides and rebuild Lagi.vpk-vpk.

```powershell
cmake -S . -B cmake-build-vita-release `
  -DLAGI_NATIVE_OCCLUSION_AUDIT=OFF -DLAGI_NATIVE_OCCLUSION_FAST_AUDIT=OFF `
  -DLAGI_NATIVE_COARSE_AUDIT=OFF -DLAGI_NATIVE_MODEL_WORK_AUDIT=OFF `
  -DLAGI_NATIVE_FRAME_CORNER_CACHE=ON -DLAGI_NATIVE_POINT_IDENTITY_EVAL=ON `
  -DLAGI_NATIVE_POINT_RANGE_REJECT=ON -DLAGI_NATIVE_POINT_VIEW_REUSE=OFF `
  -DLAGI_NATIVE_POINT_EXACT_QUOTIENT=OFF -DLAGI_NATIVE_POINT_NEON_ROTATE=OFF `
  -DLAGI_NATIVE_NEON_SHADE_GRID=OFF -DLAGI_NATIVE_INDEXED_LIGHTING_AUDIT=ON
cmake --build cmake-build-vita-release --target Lagi.vpk-vpk -j 18
```

Use the [offline checklist](Lagi_P14B5_validation.html) with one fresh
startup log. Check Camp and Caravan. Hold the entrance and reverse NPC
views 30 seconds each, make three slow pans, then hold flame and sky
30 seconds. Expect periodic diagnostic pauses. Return the original
log and checklist, plus video for a visible regression.

1. Require the startup settings, no skips or invalid publications,
   zero point and color errors, applied=0 and no visual regressions.
2. Separate controls. Compare paired net medians and spread by order,
   request band and scene. Check indexed coverage and fallback counts.
   The checker pools scenes for its initial summary. The 800-1400 band
   does not impose the earlier ScenePerf polygon filter.
3. Require populated views above 4400 requests and controls across
   all three orders. A sign change with order or savings within control
   drift is inconclusive. Check lighter views for regressions. The prior
   34763 us estimate exceeded 33333 us by about 1430 us. This is scale
   for comparison, not a prediction of delivered frames.
4. Keep both candidates diagnostic until the device comparison supports
   a separate live A/B. Never infer a frame-rate win from this audit.

MSVC host tests passed for raster, occlusion, coarse bounds, sampler,
frame cache, exact point, topology, indexed lookup and replay. Across
both indexed paths 63488 accepted and 21168 rejected requests matched.
The coordinator fixture catches injected point and RGB555 errors,
invalid topology, wrong light slot and missing visibility preparation.
ARM syntax with the option off passed. Vita Release with the option on
compiled, linked and packaged. Verified archive CRC, embedded SELF,
indexed markers and absence of coarse replay and raster audit markers.
VPK SHA-256 2dc8634d7b57c84def6caf3668428c69efa40ed4f4e8115df41677ab3dbc4705.
Hardware results pending.
