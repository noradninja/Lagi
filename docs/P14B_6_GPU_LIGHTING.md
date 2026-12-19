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
