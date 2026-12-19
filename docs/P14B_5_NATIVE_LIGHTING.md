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
