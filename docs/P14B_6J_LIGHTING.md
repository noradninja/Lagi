# P1.4B.6J — production lighting candidate

## J.1 — decision from fd9c442

Device log 20261220-011532 passed 16 controls and 8192 grid cells.
85 checks matched 60571 quads (51839 visibly lit corners). Visual
acceptance remains open. 251 of 335 groups matched. GPU lost 111/111
heavy and 75/75 light groups. Heavy CPU/GPU medians 35252.5/37090 us
for render plus tasks. Paired penalty 1850.5 us, CPU first 1929.25 us,
GPU first 1789 us. All 97 heavy groups with identical request and
visibility counts favored CPU. The only overall GPU win was group 411
with a large first CPU spike. Neither heavy path met 33333 us.

Heavy GPU gather, emission and upload cost 7249 us combined by paired
median. Even subtracting wait and readback at fixed other costs leaves
35611 us. Keep the verified separate pass available for diagnostics.
No workload switch. Preserve CPU defaults.

## J.2 — original shades and subdivision

In src/platform/vita/neptune_renderer.cpp, traverseTownLighting reads
the visible record, current light slot and native depth falloff. ABCD
use vertices 0,1,2,5. Mode 1 shares a normal, not the point delta.
The original corner RGB555 values reach g_sceneCpuMesh.gouraud555
before subdivision. The renderer already compares all 12 shade words
in CPU memory against g_sceneSubdivShadeStates. Unchanged shades skip
grid reconstruction and mapped writes. Position validity is separate.

fillMidpointGrid3x3 puts ABCD at 0,2,8,6. Top and bottom are (A+B)/2
and (D+C)/2. The center averages those two results in that order.
Lighting/quantization precedes each average. For example two endpoint
accumulators of 255 and 257 give five-bit codes 0 and 1. Averaging
the codes yields 0.5 while quantizing the average yields 1.

The active interleaved program binds aPosition, aTexcoord and aShade
as F32 attributes, plus wvp. shaders/gouraud_subdiv_v.cg transforms
position and passes UV and shade through. The split variant changes
stream placement, not these dependencies. The existing inputs cannot
recover the four independent, already rounded corner samples at the
center. Do not introduce nine independent light evaluations.

## J.3 — compile-only direct alternative

Run python tests/native_direct_lighting_probe.py with PSP2CGC set.
The sce_vp_psp2 -O3 compiler accepts the four-corner formulation
(3140-byte GXP, 15 named attributes and two uniforms retained).
It applies the 6H arithmetic before midpoint selection. This proves
compilation only. No program patch, precision or device timing claim.

For a straightforward interleaved F32 implementation each vertex needs
43 floats (XYZ, UV, grid coordinate, four delta/normal/base triples).
Nine vertices require 1548 bytes per quad versus 288 for the current
32-byte geometry layout. The probe expresses 36 corner evaluations per
quad before compiler optimizations. Even specializing for the grid
points needs 4 + 8 + 4 original samples without sharing. A persistent
normal stream alone leaves new deltas, falloff and per-light uniforms.
This is a cost model for that layout, not a limit on GXM. Defer a
live direct variant until shared results can avoid that repetition.

## J.4 — persistent input choice

The earlier E5_CAMP_CARAVAN_MORPH_AUDIO_AUDIT.md records zero full
key repeats across 18966 pairs. The light range changed every time.
6I NativePointKeyAudit at publication 2889 likewise found 302 range
changes and zero view changes in 302 paired slots. Reject persistent
final colors and light vectors. Leave existing geometry, shade and
material ownership intact. Reuse only the rounded world-to-view
position on a primary frame-cache miss. No extra position hash or
cross-slot lookup as in the earlier common-view experiment.

Require a consecutive traversal, same slot, identical world XYZ bits
and all 12 view words. Clear generation stamps on wrap. Bounds,
attenuation, basis, normals, current color and falloff remain live.
A changing camera can eliminate reuse. Added storage is 12 bytes
per 8192 entries (96 KiB per cache), plus per-slot view and validity.
NativeTemporalReuse partitions the existing misses into reused and
transformed positions, sampled alongside NativeFrameCornerCache.
The opt-in path leaves the default unchanged.

Host differential test native_temporal_point_test.cpp compared
152218 accepted and 110050 rejected results with the original
evaluator, including moving views, changing basis, range and color,
signed zero, dropped slots and overwrites. 25068 reuses in the
collision stress loop. This is correctness evidence only.
