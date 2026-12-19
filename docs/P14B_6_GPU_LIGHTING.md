# P1.4B.6 - original-corner GPU lighting

## 6A. Indexed lighting receipt

The 2026-12-19 214243 Vita log from 47db1d2 passed all 42 correctness
samples (112428 requests, no skips, mismatches or scalar fallbacks).
Of these, eight were reference-only controls and two had zero work.
Both candidates lost all 32 timed comparisons with active lighting.
Above 4400 requests, 11 paired medians cost an extra 493 us direct
and 1282 us batched. Control median offsets were +50 and +11.5 us
in the savings convention. The 53204 heavy requests produced 20212
frame-cache misses vs 22988 distinct indexed evaluations. Equal world
positions can share results across native indices in one light slot.
Neither candidate advances. Keep frame cache, identity and range checks.
No visual checklist was supplied.

Ordinary heavy render plus tasks had a 35780 us median (n=27). The
8497 us live lighting and 6252 us replay medians were sampled differently.
Their difference is not a measured optimization. GXM wait is not free
GPU headroom. Target a later end-to-end comparison with diagnostics off.

## 6B-C. Arithmetic and subdivision boundary

The [architecture](ARCHITECTURE.md) deferred GPU lighting. The current
gouraud_subdiv_v.cg passes through prepared shade. stochastic_gouraud_f.cg
applies texture transparency, correction and RGB555 clamp. The CPU uses
traverseTownLighting, native_point_corner_exact.h and lagi_additive_light.h.
Azel supplies the current basis, normal and light state. Mode 1 repeats
one normal, mode 2 may include signed base color. Use physical ABCD slots
0,1,2,5. Keep the native depth row, prepared model/view basis and rounded
view-space position on CPU for the first experiment. Move point range,
near/far attenuation, rotation, normal dots, directional and point RGB
contributions and five-bit quantization to the vertex program.

Evaluate four original corners before the existing 3x3 midpoint grid.
Nine independent evaluations change nonlinear attenuation. Fragment
lighting changes both the sample locations and workload. A private GXM
surface permits same-publication comparison before subdivision and avoids
adding material switches to the ordered pass. Readback and retirement
are diagnostic costs and must be measured separately.

Follow [PowerVR precision guidance](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/demystifying-precision.html)
and the [project standard](NEPTUNE_POWERVR_GRAPHICS_STANDARD.md). Start
with float inputs and no fastprecision. FP32 dot products, square roots,
truncation, signed narrowing and quotient boundaries need device evidence
against CPU integer math. A successful shader compile cannot establish
the result of those operations on SGX. No visual tolerance is assumed.

## 6D-F. First live implementation

The opt-in program is shaders/native_corner_light_v.cg. PSP2CGC 3.5.0
accepted sce_vp_psp2 -Wperf -O3. All eight named inputs survived in the
1068-byte GXP. The header and code in the build output were checked
against the linked ELF. Program patching, arithmetic and the render
surface still require hardware. The generic compiler checks and
[attribute recommendations](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/choosing-attribute-data-types.html)
do not prove throughput or precision on a Vita.

* Native modes 1/2, Full, no menu, every 60th publication. Use current
  prepared visibility and the same falloff generator as the CPU. Only
  active per-corner primary point polygons are eligible. Preserve native
  directional suppression, signed base color and reversed RGB. Extra
  transient lights, incomplete records, nonrepresentable inputs and
  excess quads stay on CPU. Other views retain their existing behavior.
* The gather specialization skips CPU light evaluation. It emits 128
  bytes per corner into mapped memory. Eight controls precede up to
  2046 complete quads in a private 256x128 linear RGBA surface. Use
  point centers first, then three identical lighting inputs at different
  clip positions per cell if the initial point draw or controls fail.
  Both use the same vertex program and existing pass-through color
  fragment program. No fragment lighting or new material grouping.
* Hardware contract checked against the installed VitaSDK psp2/gxm.h,
  renderer program patcher, NBG0 resolve and retained-color probe.
  GXM registration, attribute lookup, stream, draw and scene errors
  fail closed. An explicit finish retires the submitted stream before
  readback or reuse. Alpha zero flags missing pixels. The central
  byte of each eight-level interval encodes a five-bit channel, so byte
  rounding within that interval does not alter the decoded RGB555.
* The production CPU reference still runs. After its timer closes, read
  the GPU surface and compare all twelve original channel values.
  Only complete, identical quads enter the live mesh from GPU readback.
  Failed quads retain CPU results. Use the existing 3x3 midpoint grid,
  shade cache, ordered submission and texture/mesh shaders unchanged.
  No previous publication can supply a result. Existing shade caching
  may skip a stream write when identical colors are already present.
* GpuLightDelta records the first differing input per failing sample.
  GpuLight reports eligible, tested, applied and fallback quads. Missing,
  corners and lit count corners. Channels counts mismatched RGB lanes.
  Peak is in five-bit levels. Lit measures a CPU point contribution
  that survives quantization, before any transient contributions.
  LitApplied counts these corners on accepted quads. Idle is legal for
  zero eligible geometry. Investigate any other idle, overflow or skip.

## 6G. Validation gate

Vita Release 84b1028. Keep the P1.4B.5 baseline cache and use:

```powershell
cmake -S . -B cmake-build-vita-release `
  -DLAGI_NATIVE_INDEXED_LIGHTING_AUDIT=OFF -DLAGI_NATIVE_GPU_LIGHTING_AUDIT=ON
cmake --build cmake-build-vita-release --target Lagi.vpk-vpk -j 18
```

The new option defaults off. The retained-color probe, frame cache,
identity evaluator, range reject, full resolution, stochastic filter,
dither lookup and Caravan activation are on in the supplied package.
Occlusion, competing lighting experiments and serialized pass timing are off.

Use the [interactive test](Lagi_P14B6_validation.html). Cold start, check
Camp for 15 seconds, then hold the Caravan entrance and reverse NPC
views for 30 seconds each. Make three slow pans. Finish with the flame
and sky view for 30 seconds. Return the original full log and report.
Check for viewport changes, flashes, geometry loss and color differences.
A visible regression warrants video. If startup or the first probe fails,
return the available log without trying to finish the route.

Require retained-color and GPU controls, no missing results, mismatches,
skips or overflow, meaningful litApplied in heavy views, and visual parity.
Report the coverage fallback separately. An exact live image alone cannot
certify the shader because discrepant quads always keep CPU colors.

packUs includes setup and input writes. submitUs includes clearing the
private surface and ending its scene. waitUs measures the explicit finish,
including preceding outstanding work. verifyUs includes comparison and
conditional application. cpuUs is the live reference with instrumentation.
The audit is synchronous and duplicates work on purpose. Do not subtract
these measurements to infer a production speedup. Defer unrestricted
CPU bypass and the production frame-time A/B until device evidence
supports the arithmetic, transport and scope.

Ten MSVC host suites passed, including the control expectations, all 32
codes, both placement layouts, missing pixels and corrupted channels.
ARM syntax passed with the option disabled. Release link and packaging,
54 archive entries, CRC, embedded SELF, build GXP and diagnostic markers
checked. Nine offline log fixtures passed. Hardware execution pending.

VPK SHA-256 d38f3f705525872eac2368922f23cd4a4493780c9281c02fa1aa961af929a7b9.
