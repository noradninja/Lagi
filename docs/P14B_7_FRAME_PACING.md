# P1.4B.7 — native frame pacing

## 7A — 6J disposition

8a0ebc3, device log 20261220-163012, all nine manual checks passed.
Video still showed 20 FPS on both populated angles and 30 on open
views. Heavy transforms reused 23173 of 56373 misses. Heavy lighting
median 8877 us, render 31734 us, final finish interval 7850 us.
Keep temporal point reuse off (already default). No measured win.

Correction to the earlier estimate of a 2510 us deficit. The 35843 us
median of render plus tasks describes work. It is not a measurement of
elapsed frame time. Producer tasks can overlap the previous render.
Use display intervals and measure the gap before the next render.

## 7B — ownership and synchronization audit

Checked the 6J tree, VitaSDK psp2/gxm.h and psp2/display.h. See
[GXM declarations](https://docs.vitasdk.org/group__SceGxmUser.html)
and [display declarations](https://docs.vitasdk.org/group__SceDisplayUser.html).
TransferFill, TransferFinish and context Finish are separate calls.
Their existence does not guarantee concurrent progress or free bandwidth.

| Boundary | Live data and dependency | Decision |
|---|---|---|
| lagi_runtime.cpp, presentation_wait_frame_slot | Tasks write staging before acquiring free. Publish replaces the bridge, scene, VDP2 and control snapshot. | Keep producer/consumer semaphores. Movie transitions and retention receipts use the same token. |
| renderThreadMain | Ready token protects the snapshot through invalidation, drawing, presentation and readbacks. | Release only on render return. |
| prepareSceneVdp2Background, RBG/NBG resolves | Current textures and intermediate surfaces feed the world/final passes. | Keep scene order. No extra profiling drains. |
| prepareSpriteComposite or direct target | TransferFill clears the pitched bank or display back buffer. BeginScene is its first consumer. Retained in-place frames may skip clear. | Only independent CPU mesh lighting may enter this gap. Keep TransferFinish before binding. |
| finishSpriteComposite | World EndScene feeds the final composite. Bounded priority/pixel audits explicitly Finish before CPU reads. | Preserve reads, order and failure drains. GPU_PASS_TIMING adds artificial drains and remains off. |
| Final EndScene and Finish | Existing prepareRegisteredNativeMaterial decodes while pending. Texture append, geometry epoch retirement, RBG reuse and CPU overlays depend on completion. | Preserve the drain. gxmwait includes other work. gxmfinish also includes retirement bookkeeping. |
| Display | NEXTFRAME, vblank wait, retained receipt, markPresented and draw-buffer flip protect scanout and history. | Do not release at queue time. Vcount measures observed vblank spacing, not optical latency. |

Other Finish sites cover startup scene and retained/raster probes, GPU
lighting audit, replay/geometry/composite failure, history release,
non-gameplay presentation and teardown. They are not removable steady
world waits. The 6I private pass already overlapped background prep and
still lost. FLIGHT_MODE_BRINGUP.md documents E006 upload stalls and
the existing asynchronous material decode. NEPTUNE_ARCHITECTURE.md
documents overlapping producer metrics. Avoid repeating those changes.

Small visible counts cannot identify the final bottleneck. Full-size
targets, background, texture coverage, transparency and final composition
can still be active. A long Finish can also reflect *less* CPU work
between submission and the fence. No specific Valley or Garil cause
can be assigned without paired location and timing observations.

## 7C–D — clear schedule and hardware candidate e49d971

The shared clear submits the existing pitched transfer, runs the same
CPU-only lighting closure at most once, then checks TransferFinish.
Lighting touches the published CPU mesh and caches, not the surface.
Only a successful transfer takes this route. Rejected submissions
use the original memset and late lighting. On a failed drain abort
before binding. Preserve BeginScene, draw order, final context Finish,
retention, queue and scanout. No change to game tasks or light math.
Both direct and sprite targets participate. Exclude menus, non-Full
views, control requests and modes outside 1–3. No extra worker or
surface. Earlier lighting may reduce useful overlap elsewhere.

Trial uses floor(publication / 30) modulo four, ordinary, overlap,
overlap, ordinary. In eligible two-vblank gameplay sample publications
ending in 2 modulo 5 after a consecutive successful presentation in
the same area/mode. No claim that every presented frame is sampled.
ClearPace pre + render + post + present = observed interval in us.
Pre includes any uncovered producer delay. Do not add tasks or publish.
Clear excludes the intervening lighting, wait is only TransferFinish.
Finish is the existing final context interval. Visible is the Gouraud
counter and bbox sums sprite bounds, not actual fragment coverage.
Unknown field halves can be 65535. Check FlightPresentOutlier for
field context. Small geometry alone does not identify GPU cost.

## 7E — live gate pending

From 6J Release Full use LAGI_NATIVE_TEMPORAL_POINT=OFF,
LAGI_NATIVE_CLEAR_OVERLAP=ON and LAGI_NATIVE_CLEAR_TRIAL=ON.
Leave GPU lighting audits and GPU_PASS_TIMING off. Build Lagi.vpk-vpk.
Both new options default off. Overlap alone enables the candidate
without alternating or emitting trial records.

[Offline checklist](Lagi_P14B7_validation.html). Hold the two populated
Caravan angles and an open view. At the Valley and Garil trouble spots
compare slow and smooth views nearby. Separate logs per launch.
Match ordinary and overlap records 30 publications apart in the same
block pair, mode/area, target and workload band with <=3% spread in
visible, polygon and primary counts. Five matches per order in a group
allow review, not automatic acceptance. Compare render savings in
both orders, raw late shares, final wait, pre-render gaps and visual
checks. Require fewer missed deadlines without regressions. A shorter
clear wait alone is insufficient.

14 MSVC host suites passed including schedule and error sequencing.
Vita syntax passed for default and overlap-only paths. Trial Release
linked and packaged. Verified 54 archive entries, SELF equality and
trial markers. Node checker test covered both orders and ten negative
cases. VPK SHA-256
a4a36e5c8bc3ef0cb75516662b980d44a9b142a4003fedc1ab5970a31122dafc.
