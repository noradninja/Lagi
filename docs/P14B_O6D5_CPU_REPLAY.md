# P1.4B.4O.6D.5 — balanced CPU replay

## Hardware receipt for 90be689

The Dec 19 logs ending in 201627 and 201805 have identical line content.
Count one experiment. The [previous gate](P14B_O6D_MODEL_AUDIT.md)
passed startup, 61/61 paired samples, eight references and zero extra
coarse decisions. Both populated holds and three pans passed. The flame
control was untested. The 41 rebuilds cost a median 2.863 ms, the 20
retained samples 2.318 ms. Net primary medians were -2.925 and -1.917 ms.
All 61 net results were negative.

At publications 3720–4560 there were 1241 survivors, 111 potential
removals and 444 associated requests per sample. Median gross difference
was +874 us full first versus -308.5 us reduced first. Across 31 samples
with zero removals, order medians were +167 and -220 us. The effect of
order prevents attribution of these differences to skipped work alone.
Retain 4b8dbb4 as the comparison baseline. The twelve-source cap and
hardware-tested positive sign remain unchanged.

## Changes

* 9fba84f warms both variants and measures ABBA or BAAB. A means full,
  B omits candidate slots in scratch only. The control uses an all-zero
  omission table. Both variants use identical lookup code.
* 1c4b148 replaces per-vertex static keys with an epoch incremented on
  every static prefix rebuild, including unsampled frames. Retain physical
  source descriptors only when the scene, epoch and exact membership
  agree. Recheck mutable opaque, mesh, bias and origin eligibility.
  Coverage additionally requires identical WVP bits at fixed resolution.
  A source hit with a grid miss is expected during panning.
* 8efa9d0 uses the immutable snapshot generation verified by
  published_geometry_resource. Cache up to 512 local boxes. A collision
  rebuilds the entry. The two extremal input corners for each output
  axis suffice for an affine world AABB. Negative coefficients reverse
  the choice of extrema. The fixed-point conversion and operation order
  follow appendSceneModel. Six-quad and unversioned cases use the
  assembled-world fallback. Every cached-box query is checked against
  assembled vertices after timing. A mismatch clears the mask and
  invalidates the sample. No grouping by assumed actor identity.
* 2893158 separates the live and scratch lighting traversals using shared
  arithmetic and distinct cache instances, counters and output arrays.
* 13827e8 alternates primary-only and wider CPU replay on sampled
  publications after closing the live render timer. This reduces
  instrumentation bursts compared with running both benchmarks together.
  Each measured series has two warmups and four timed passes.
  The wider replay times position transforms of supported dynamic
  snapshots, the full lighting traversal, midpoint grid generation for
  captured position/shade write flags and run coalescing on captured
  commands. It checks positions, visible lighting colors, finite grids,
  primary counts, repeatability and the full run count. It does not
  reproduce all model assembly, normal transforms, GPU memory writes,
  command classification, GXM submission, GPU execution or presentation.
  Reduced later stages use original captured inputs. Results estimate
  CPU opportunities only. Never add the two replay series together.

## Device gate

Use the [offline checker](Lagi_O6D5_validation.html) with the fresh log.
Build from the O.6D cache with coarse, fast, model work, retained probe
and frame corner cache enabled, winding 1, existing Build A arithmetic.
Cold start, load, hold each populated view 30 seconds, make three slow
pans and hold flames against sky 30 seconds. Brief hitches are expected.
Return the entire log even when the checker flags a discrepancy.

1. Verify startup +1, applied=0, zero boundsErrors and coarseOnly,
   valid=1 on every matched replay, no skips or exhausted budgets,
   reference agreement and unchanged visuals. Inspect missing pairs.
2. Compare buildUs + queryUs to 1500 us on rebuilds and 500 us on hits.
   Check localHits, localBuilds, fallback and sourceHit before attributing
   changes. verifyUs is the extra containment walk, outside candidate cost.
3. For each replay type, split control=1 by reducedFirst. Compare the
   median gross difference and spread around zero with the candidate
   signal. Missing control samples or a large order split are inconclusive.
4. Each pair is averaged and rounded to integer microseconds. Gross equals
   full minus reduced. Net also subtracts coverage preparation and queries.
   Stage deltas can differ from total by rounding. benchUs includes warmups
   and in-benchmark checks. Trace construction, full reference and logging
   add further instrumentation overhead. Never use sampled FPS as the
   production gain. Keep O.6E disabled pending order and coverage safety.

## Build receipt

MSVC C++17 /O2 /fp:strict with assertions passed raster, audit, coarse
bounds and sampler tests. Includes 256 affine matrices, invalidation,
collisions, ABBA/BAAB, synthetic pipeline, mismatched lighting and live
buffer isolation. Vita Release compiled, linked and packaged. Separate
ARM syntax check with coarse diagnostics disabled passed. Archive CRC,
embedded SELF and diagnostic markers checked. No device execution yet.
VPK SHA-256 e7ada433eb70fb0b8ca1989bf1f5afed68dc52bf768bde8304c765a158a85858.