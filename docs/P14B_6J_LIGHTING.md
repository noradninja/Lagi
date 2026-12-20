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
