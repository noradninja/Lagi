# P1.4B.6I - independent lighting comparison

## I.1. Acceptance of ce054ce

The 2026-12-20 003443 device log passed the one-pixel program first,
all 16 controls including six archived discrepancies, and all 8192
grid cells. 110 active observations, 3 empty, 80110 exact quads,
320440 corners, 61047 visibly point-lit. No missing pixels, channel
errors, fallback, skips, overflow or unsupported polygons. Accept
observed device arithmetic and point coverage. No manual checklist
was supplied and this cannot prove all possible inputs.

In 32 heavy observations (>4400 primary tests), median pack plus upload
was 6249.5 us vs 13535.5 previously. Median through retirement was
8248 us vs 15985.5 previously. CPU reference was 7859.5 us. Within
each observation, GPU through retirement lost by a median 207 us.
Only three heavy observations favored the GPU before comparison.
Readback/verification still cost a median 2396 us. All 32 ordinary
heavy ScenePerf samples exceeded 33333 us in render plus tasks
(median 35566.5). The CPU path remained active on every frame.

At 4892 requests, 12 frame-cache reports had median 3046 hits, 1846
misses. The compact GPU gather transformed every requested corner.
Retain the exact slot + world-bit identity rule. Earlier per-native-index
and cross-light experiments are recorded separately and stay off.

## Decision

Run a diagnostic comparison of independent paths, gated by full checks
on the same publication. Preserve the CPU default outside this build.
Require device evidence for performance, errors and visual behavior
before the subsequent production test. A shorter GPU wait by itself
does not establish a faster frame.

## I.2 through I.6. Implementation fd9c442

Start from H.6 Release at full resolution, with competing audits off.
Enable `-DLAGI_NATIVE_GPU_LIGHTING_AUDIT=ON -DLAGI_NATIVE_GPU_LIGHTING_AB=ON`
and build `Lagi.vpk-vpk`. Disable both for the CPU default in a reused
build directory.

* I.2 gathers visible source polygons and copies the current falloff
  row. Time gathering, corner emission and mapped upload separately.
* I.3 reuses rounded deltas only within a publication, keyed by light
  slot and all three position bit patterns. Rebuild per-face normals,
  base colors and materials on every hit.
* I.4 combines adjacent draws across slots only if the complete 80-byte
  uniform block matches. Preserve corner order.
* I.5 submits into private storage, overlaps independent CPU work and
  retires before readback or the next scene, even on preparation failure.
* I.6 requires one-pixel coverage, 16 controls, a CPU comparison for
  every submitted corner and agreement between the two decoders.
  Check again after a break in eligibility, mode change, publication
  gap or interrupted render and every 81 continuous publications.
  Empty submissions stay on CPU and cannot unlock a timed group.

In eligible native modes in Full view outside menus, alternate 20
four-frame groups in CPU/GPU/GPU/CPU and GPU/CPU/CPU/GPU order.
On independent GPU frames, CPU lighting skips the submitted polygons
and handles the remaining work. Controls run on every dispatch.
Missing pixels trigger full CPU recomputation before drawing. Control,
coverage, unsupported input, overflow, initialization, draw, decoder
or parity failures lock the launch to CPU. Invalid layout skips the
sample. A covered but incorrect RGB value between verification frames
can escape detection. Watch for alternating brightness or shading.

## I.7. Device decision pending

Use [the offline checklist](Lagi_P14B6I_validation.html) with fd9c442.
The VPK SHA-256 is
`deddf3fb515b84370003a37fa4f583bba0b7a4eedad0ee225afbd9e608fe14cf`.
Return a full cold-start log, saved report, device, clocks and observed
FPS. Hold each view for 30 seconds. Check shadow crossings, populated
views and three slow pans. Capture video for regressions.

Exclude verification frames. After closing the render timer, log
every fifth completed quartet (starts 1, 21, 41 and 61 after a check).
Four-element arrays follow publication order. Stage pairs follow GPU
frames chronologically. Work counts primary requests before CPU range
rejection. The existing evaluator counter still counts CPU work only.
The visible count comes from prepared source geometry. Lighting time
includes preparation, upload, submission, CPU residual work, exposed
wait and decoding. Never add these components to render plus tasks.
A fence can include earlier queued work.

Require positive workloads and visible counts with each spread at most
2% of its maximum. For each matched quartet subtract mean GPU render
plus tasks from mean CPU render plus tasks. Report the median saving
and split by order. Heavy requires all workloads above 4400, light
requires 800–1400. Both describe load independently of scene identity.
Five matched groups per order per class is a diagnostic minimum for
review. The report cannot establish displayed FPS.

Target a production-style test next if comparisons stay exact, manual
checks pass and heavy views gain in both orders without a material
light-view regression. If only heavy views benefit, evaluate a workload
threshold from the crossover data. If heavy views lose, retain CPU
lighting and use stage costs to choose the next change. Remove trial
alternation, periodic reference work and comparison logging for the
candidate. Keep startup validation and safe fallback. Recheck sustained
frame pacing, the 33.33 ms budget, menus and gameplay on hardware.

### Verification

All 12 host suites passed, including forced delta-cache collisions,
per-word uniform changes, interrupted schedules, all 2044 readback
positions and missing alpha in each corner. Vita syntax checks passed
with both features on, H audit only, and both off. The comparison VPK
linked and all 54 archive entries passed CRC checks. Its executable
matched the built SELF. The ELF contained all three compiled vertex
variants and the trial markers. Run
`node tests/native_gpu_lighting_report_test.cjs` for both timing signs
and 14 negative cases against the actual offline checker.
I-series hardware validation remains open.
