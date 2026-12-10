# Neptune: PowerVR SGX543MP4+ graphics engineering standard

**Adopted 2026-12-10.** Applies to all new Neptune graphics work and review of existing rendering paths: Cg fragment/vertex programs, CPU decode and upload, GXM submission, geometry, render targets, texture formats and synchronization. Read together with the [graphics optimization ledger](GRAPHICS_OPTIMIZATION_LEDGER.md). This standard is prospective and an audit checklist, not a claim that all existing shaders have already been converted or optimized.

## 1. Target the actual Vita GPU

Sony identifies the Vita GPU as SGX543MP4+. Design for PowerVR **Series5XT**, a tile-based deferred renderer (TBDR), not for a desktop immediate-mode GPU or a later Rogue/Furian/Volcanic part. The primary vendor references below describe precision, vector swizzles and dependent sampling specifically for SGX/Series5XT. Modern PowerVR guides also discuss other generations; do not import their exact ALU issue rates, FP16 SOP/MAD throughput, register counts, texture unit counts, Vulkan subpasses or API features into Vita without independent evidence.

Lagi uses native SceGxm and Cg compiled with PSP2CGC (sce_vp_psp2 / sce_fp_psp2). The vendor's GL/GLSL examples explain architectural principles, not literal GXM APIs or guaranteed Cg lowering. Record the actual target profile, compiler version/options and available compiler warnings/disassembly. PVRShaderEditor with a Series5XT offline compiler may help evaluate an equivalent GLSL kernel; it does not substitute for the actual Vita GXP binary or hardware timing.

**Non-negotiable:** Azel owns native decisions; Neptune preserves Saturn pixels, priorities, mesh patterns, transparency, authored timing and resource lifetimes. The accepted full-resolution output stays 960x544 with native-resolution VDP2 resolves where appropriate. A faster incorrect render is a failed candidate.

## 2. Precision is a first-class design choice

Select the smallest precision that preserves the required range, intermediate values, rounding and decisions. Review the entire expression chain, not just its destination type.

| Domain | Preferred starting point for review | Required exception/proof |
| --- | --- | --- |
| Normalized display-only color, opacity, bounded color modulation | Cg fixed or half candidate | SGX lowp is a small fixed-point format (approximately -2 to +2, step 1/256). Prove intermediate range and quantization; do not assume fixed is suitable for palette bytes or exact alpha metadata. |
| Bounded continuous arithmetic, normals, light factors, suitable varyings | half candidate | Check interpolation, cancellation, thresholds, normal accuracy and output quantization. Half precision has limited significant bits even when the range fits. |
| Vertex positions, world/view/projection transforms, depth, perspective, precise texture coordinates | float | Keep high precision unless an explicit error bound and hardware test show identical required behavior. |
| Saturn register fields, VRAM/CRAM addresses, tile/palette indices, coefficient accumulators and wrap | Existing exact integer/fixed-point CPU or proven FP32 shader math | Never mechanically demote these. FP16 cannot represent every integer beyond 2048 or large raw addresses. FP32 is not an exact replacement for arbitrary 32-bit integer accumulators either. |
| RGB555 channel recovery, ratio/additive/mesh decisions, sprite priority/coverage | Proven exact arithmetic, FP32 initially | FP16 can exactly represent some bounded integer intermediates (e.g. RGB555 ratio numerator <=992), but normalized input recovery, rounding, output conversion and thresholds still require exhaustive tests. Lowp is not suitable for values like 31, 255 or a byte address. |
| Samplers and storage formats | Match the payload and required sampling precision | Color, decision/metadata, FP16 offsets, FP32 affine LUTs, and raw bytes are different data domains. Texture storage format, sample-result precision and UV precision are distinct. |

GLSL ES highp/mediump/lowp guidance corresponds conceptually to FP32/FP16/SGX low precision. In Cg use explicit float/half/fixed where supported and verified by PSP2CGC; these names are not evidence of the generated representation. Do not assume -fastprecision alone makes a shader optimally typed. Avoid blanket precision flags or global search-and-replace.

### No accidental mixed-precision arithmetic

- Keep operands, constants, helper parameters/returns, temporary vectors and destination within one intended precision for a calculation. Use typed constants or explicitly converted constants where necessary; inspect compiler behavior rather than assume a literal suffix is honored.
- Keep a vector's components in the same precision domain. Do not repeatedly combine a high-precision coordinate, a half factor and a low-precision output in one expression, or accidentally promote an entire vector through one operand.
- Group full-precision address/coordinate work, then convert once at the boundary to a proven bounded color computation. Preserve separate high-precision values for later address/priority work. Conversely, promote a small payload once when an exact computation requires it.
- Avoid unnecessary channel permutations. Series5XT can pay a cost for swizzles at all precisions; prefer compatible attribute/texture layout and natural component order. Required endian/lane decoding is correctness, not optional work.
- Keep varyings and temporaries minimal. Do not pack a second sampled UV into .zw of a float4 varying on SGX5/5XT just to save an interpolator: that can force dependent sampling. Match the vertex/fragment interface precision and actual GXM attribute layout.

Illustrative Cg pattern (not an approved replacement for an exact Saturn color path):

```cg
// FP32 coordinate domain. Keep the address expression together.
float2 sampleUV = uv * scale + bias;
// One conversion to the bounded color domain, if the sampler/result
// lowering and output tolerance have been verified.
half4 color = half4(tex2D(source, sampleUV));
half4 result = color * half4(tint);
```

Prefer the narrower domain only after testing. For a byte-coded texture, decision lookup, exact palette decode or native color blend, keep the existing representation until its oracle passes under the candidate precision model and on device.

## 3. Arithmetic and MAD-friendly expressions

Prefer multiply-add-shaped expressions (a*b+c) when mathematically and numerically valid. Use an explicit mad intrinsic only if the target Cg profile supports it and compiler output shows a benefit. A compiler may combine operations already; MAD does not necessarily imply IEEE fused semantics. Do not assume any modern PowerVR FP16 SOP/MAD cycle count applies to SGX543.

- Precompute draw/frame constants, reciprocal dimensions and invariant address parameters on CPU where economical; avoid per-fragment divides by variable values and repeated expensive scalar operations. Constant division may already be folded.
- Use exact power-of-two wrap / aligned packed-word addressing instead of general fmod/byte-boundary logic where range, sign, alignment and wrap are proven. Existing raw RBG/cloud improvements provide examples.
- Prefer native vector operations and compatible component masks where the compiler can exploit them; avoid needless swizzles, pack/unpack and long-lived intermediate vectors. Narrowing precision and reducing register pressure are related but not identical.
- Prefer compile-time or CPU-selected shader specialization for genuinely distinct modes rather than a large always-resident dynamic mode tree. Balance shader/program storage and draw-state costs; shader splitting is not automatically faster (cloud G16 failed to provide meaningful gain).
- Never reassociate, contract or approximate a calculation across floor, truncation, wrap, palette/texel selection, depth/coverage or Saturn ratio rounding without proving parity. In particular, P1.1 map admission rejects projected-dot boundary disagreements between fused and separate arithmetic. Do not relax CPU -fno-fast-math / -ffp-contract=off contracts or enable global fast-math to force MAD. Test candidates independently.

For example, a display-only affine modulation can be a MAD candidate; a projected Saturn dot followed by floor is not automatically safe. Compare at exact boundary values, not just visually similar averages.

## 4. Texture sampling and fragment workload

SGX5/5XT can fetch interpolated-coordinate samples early. Fragment-computed coordinates, samples dependent on other samples and texture reads within dynamic branches can lose this advantage. Treat these as explicit review items.

- Pass naturally interpolated UVs directly in TEXCOORD.xy when appropriate. Move constant affine UV preparation to vertex stage only if interpolation/perspective and texel-center equivalence are proven.
- Reduce dependent texture-read chains, repeated palette/address decoding and conditional sampling. Compare unconditional/early reads versus conditional reads by actual hit rate and bandwidth; do not blindly sample both sides of a branch. Avoid extra dependent lookup merely to reduce ALU unless measured (accepted dither G01 is a counterexample where a tiny lookup helped).
- Hoist invariants from per-fragment to per-line, per-tile, per-draw or per-frame work. Prefer a compact native 352x224 resolve / row representation to repeating Saturn decoding at 960x544, when exact output allows. Account for CPU prep, upload and GPU sampling together (P1.1 initially regressed overall).
- Use point sampling for native geometry textures, palette/decision tables, indices, coefficients and exact native pixel resolves; retain accepted UI/video filtering and dither. Do not switch filtering or lossy compression to mask performance problems.
- Choose minimal sufficient texture and vertex formats; consider 8/16-bit colors/indices, packed attributes and smaller lookup payloads when exact. Do not compress byte-addressed VRAM, selector data or palettes with lossy PVRTC. FP32/F32F32 textures remain when numeric range/precision requires them. Validate supported GXM format, pitch/alignment, endian layout, alpha metadata, cache and transfer effects before changing.
- Limit register pressure and varying count; inspect actual PSP2CGC -Wperf reports and GXP code where available. An instruction-count reduction is not proof of lower GPU time; check bandwidth and dependent sampling too.

## 5. TBDR, bandwidth and scene submission

PowerVR bins geometry and resolves visibility per tile, avoiding much opaque overdraw when depth/coverage are known. External reads/writes, render-target round trips and order-dependent blending can defeat those savings. Optimize the whole scene, not just individual fragment code.

- Minimize full-screen passes, target switches and color/depth/stencil stores/loads. Combine compatible work only when Saturn VDP1 completed-image and VDP2 priority semantics stay intact. Keep required intermediate surfaces, history/replay and raw second-image inputs. Never assume tile-local storage survives a GXM scene boundary.
- Clear or initialize targets through supported GXM mechanisms and omit unnecessary loads/stores where the actual API allows and the data is dead. Do not use a framebuffer clear/discard rule to destroy data needed for native mesh/history or composition.
- Prefer ordinary opaque depth-tested/writing work when native semantics permit. Avoid needless depth prepasses, duplicate geometry and alpha-test/discard on otherwise opaque draws. Discard/alpha test can delay visibility resolution; blend can also add overdraw and destination reads. Do not replace transparent-dot, mesh or priority discards with alpha blending unless exact depth, coverage and ordering behavior is preserved. Native VDP1 draw order can be semantically significant; do not globally sort by material or opacity.
- Use conservative bounds/scissor/region clip when there is real covered-area reduction. The prior cloud full-raster clip produced no benefit. Reduce redundant submissions/state/uniform updates and use stable resident geometry with explicit generation/retirement. Batch only compatible native draws; preserve order, lighting state, priority, mesh and texture identity. Keep original Azel LOD/culling decisions.
- Budget mapped memory, vertex/index/attribute stride, texture format and upload bytes, render-target reads/writes, sampled area and pass count. Count logical bytes before claiming a bandwidth win; physical traffic depends on tiling, caching, stride, overdraw and compression. Example: a 960x544 RGBA8888 surface is 2,088,960 logical bytes (about 1.99 MiB). One full-surface read plus write at 30 Hz represents about 125.3 MB/s logical payload, not a measurement of Vita DRAM traffic. A 352x224 RGBA8888 map is 315,392 bytes; rebuilding/uploading it every 30 Hz costs about 9.46 MB/s logical uploads alone, before staging and sampling. Reuse or update only proven changed data. Measure actual time, not just theoretical byte reductions.
- Existing probeGpuAlloc returns USER_RW_UNCACHE memory. Favor cached CPU decode with measured bulk upload rather than random writes into GPU-visible uncached storage; compare CDRAM versus other mappings only with real measurements and correct alignment/lifetime. Do not assume the 128 MB video memory specification gives a guaranteed bandwidth or free allocation budget.

## 6. CPU/GPU overlap and safe synchronization

Avoid additional forced finishes, readbacks and serialized per-pass waits in production. Keep GPU completion and producer-slot ownership until a replacement fence/ring design proves correct on all draw, failure, mode-switch, resource-release and shutdown paths. CPU writes must never overwrite queued GPU texture/geometry inputs. Cache invalidation is a correctness contract, not a timing shortcut.

- Keep diagnostic GPU pass serialization OFF in acceptance builds; use a separate capture when needed.
- Track CPU preparation, upload, submission, GXM finish wait, presentation and actual vblank intervals separately. Finish wait is not an isolated GPU execution timer; CPU and GPU spans overlap.
- Account for task, audio worker and renderer contention when moving work to CPU. Never reduce the game clock, skip simulation or drop original effects to manufacture a stable FPS.

## 7. Required review/acceptance for every graphics change

Before coding, read the ledger, identify prior experiments and select a measured bottleneck. For shader changes, write down the proposed precision domain of each new or changed intermediate, its maximum/minimum range, rounding/quantization requirements, sampler/format and conversion boundary. For geometry/composition changes, record draw order and resource ownership, expected byte/area/pass deltas and fallback. Justify retained FP32 and any deliberately mixed boundary; justify new branches, dependent reads, discard, synchronization or full-screen passes.

Review gates:

- [ ] Correct target: SGX543 Series5XT / PSP2CGC, no unverified newer architecture assumptions.
- [ ] Minimum sufficient precision, coherent vector and expression types, conversion only at intentional boundaries.
- [ ] MAD or reciprocal/aligned-address opportunities considered without changing exact rounding, indexing or wrap.
- [ ] Register/varying pressure, swizzles, dependent/conditional fetches and unnecessary texture reads reviewed.
- [ ] GPU memory bandwidth, formats, target passes, discard/blend and visibility/order reviewed.
- [ ] CPU prep/upload overhead and exact cache invalidation/resource ownership accounted for.
- [ ] Host oracle tests for exact operations including precision-specific quantization (normal C++ float tests alone cannot validate Cg half/fixed lowering); boundary cases, signed wrap, palette changes, ratio/priority/mesh, texel centers, camera/LOD and fallback.
- [ ] Actual Vita shader compile/link with warnings reviewed; compare compiler output when accessible. Record unavailable tooling instead of claiming inspected ISA or register use.
- [ ] On-device visual parity against original Saturn and accepted Vita baseline, and matched-scene frame timing/presentation evidence. Log both failures and wins in the ledger.
- [ ] No accepted fullres, Gouraud, filtering, audio or gameplay regression.

Atomic changes with independent switches where practical. Do not combine several speculative precision changes into one untraceable performance patch. A passing visual checklist is not a performance acceptance. Target 30 FPS (33.33 ms interval), typical render around 28 ms or lower with headroom. See ledger for measurement rules.

## 8. Initial shader audit queue (not implemented)

Inspected at ee44e93 (runtime 561e205). This is a targeted review, not a complete shader audit; no existing shader or GXM code changed by this document.

| Path | Opportunity | Guard / proposed test |
| --- | --- | --- |
| shaders/rgba_present_f.cg | Simple premultiplied display sample times opacity currently uses float. Evaluate coherent half color/opacity and possibly fixed only for bounded display-only use. | UV remains high precision; compare premultiplied alpha, blend/edge output and compiled fragment program. |
| shaders/rbg_line_map_composite_f.cg | P1.1A–C uses float throughout; evaluate bounded RGB555 color arithmetic separately from code/decision/UV work. Review conditional decision/map fetches; consider direct native-grid point coordinates only if exact. | First obtain current 561e205 hardware baseline. Exhaustive RGB555 ratio/additive and metadata recovery, texel selection at 960x544, priority ties and camera rotations. Do not change two variables at once. |
| shaders/rbg_ratio_composite_f.cg | Legacy row/lookup/raw program restored byte-for-byte after regression. Later evaluate row-only specialization or precision if same-frame timing shows need. | Preserve original shader as baseline/fallback; do not blindly demote affine lookup FP32 or reintroduce shared map branch. |
| shaders/stochastic_f.cg | FP16 offset table already compact; color/modulation domain candidate for narrower types. WPOS parity, precise UV/texel clamp, priority and coverage remain distinct. | Preserve accepted dither performance and point/mesh/priority semantics. Conditional discard is intentional until equivalent replacement proven. |
| shaders/vdp2_rbg0_f.cg and vdp2_common.cginc | Exact aligned packed reads, register decoding and native resolve already optimized in parts; audit for further invariant math, type boundaries and texture chains. | Full precision for raw addresses/words/coefficients, original wrap/window/over-pattern/CRAM behavior. No blanket half conversion. |

After P1.1A–C device validation, prioritize the currently measured bottleneck using this standard; do not alter the pending build or contaminate its baseline with additional shader work.

## 9. Primary references and scope

- Sony Interactive Entertainment, [Vita official specifications, 2011](https://sonyinteractive.com/en/press-releases/2011/sony-computer-entertainment-announces-playstationvita-as-the-official-name-for-next-generation-portable-entertainment-system-wi-fi-model-24980-yen-including-tax-249-and-249-3gwi-fi-model-29980-yen/). GPU model confirmation; see also [European launch specifications](https://sonyinteractive.com/en/corporate/release/2011/111019b.html).
- Imagination Technologies, [Demystifying Precision](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/demystifying-precision.html). SGX lowp, FP32/FP16, conversion cost, vector/varying/sampler guidance; distinguish generation-specific sections.
- Imagination Technologies, [Texture Sampling](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/texture-sampling.html) and [Flow Control on PowerVR](https://blog.imaginationtech.com/flow-control-on-powervr-optimising-shaders/). Series5/5XT dependent read and conditional sampling considerations; specialization and discard tradeoffs.
- Imagination Technologies, [TBDR architecture](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/tile-based-deferred-rendering-index.html), [Series5XT architecture efficiency](https://blog.imaginationtech.com/understanding-powervr-series5xt-powervr-tbdr-and-architecture-efficiency-part-4/), [clear/load-store](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/rules/do-perform-clear.html), [discard](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/rules/do-not-use-discard.html), [synchronization](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/rules/do-not-force-unnecessary-synchronisation.html). Apply architecture recommendations through verified SceGxm capabilities, not literal GL/Vulkan APIs.
- Imagination Technologies, [Choosing Attribute Data Types](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/choosing-attribute-data-types.html), [PVRShaderEditor](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/pvrshadereditor.html), [Profile the Application](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/rules/do-profile-the-application.html). Compiler/format/profiling references; offline GLSL results not actual Vita GXP measurements.

The MAD rule above is our target-compiler review policy, not a vendor-proven SGX543 cycle-count assertion. Project-specific precision boundaries, byte budgets, acceptance gates and audit priorities are Neptune engineering decisions derived from these references and the existing renderer. No official Vita-specific PSP2CGC instruction scheduling/precision manual or device compiler dump was available for this documentation pass; verify exact lowering empirically.
