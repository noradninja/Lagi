# P1.4B.10 | Field rebuilds

## 10A | Production baseline

87c8e6b, 20261220-214518, 11 PASS, 1 FAIL, 1 N/T. Boot, Camp,
Caravan holds and pans, Valley holds, dialogue, menus, palette changes,
battle return and stability passed. Garil A5 slow stretch failed.
Movie subtitles and return remain untested. Promote fixed clear
overlap and complete text exchange to compatible fresh configurations.
Existing caches retain explicit settings. Use cmake/P14B9FixedPacing.cmake
to select both and clear experiment switches in older build trees.
See [ownership and fallback rules](P14B_9_FIXED_PACING.md).

In phase 4 Full view, excluding boundaries, Garil A5 missed 273/1988.
269 of those misses had rebuild=1, as did 251 on-time outliers.
Outliers omit most fast frames, so this cannot estimate the probability
of a miss given a rebuild. Valley missed 76/6144, only two with a
rebuild. The same remedy may not help both. 9E contained no placement
change classification. The phase bitmask is diagnostic only.

## 10B | Reuse audit and decision

Follow [field cache history](FIELD_GEOMETRY_CACHE.md), the
[1D ownership audit](NEPTUNE_1D0_AUDIT.md) and the
[9D source trace](P14B_9_FIXED_PACING.md).

* Azel selects cell records and model offsets before the bridge. A
  changed offset on a surviving placement is a variant signal. An
  absent submission can reflect culling or a zero offset. Preserve
  order, native LOD, task motion, light state and mesh ranges.
* buildNativeSceneFrame classifies dynamic work before hashing the
  ordered static sequence. It already retains an exact quad prefix,
  can keep same-slot suffix vertices and eligible ordinary records,
  and looks up prepared placement vertices on other eligible misses.
  Do not add another transform cache. Resource epochs and mapped
  prefix validity are independent gates.
* prepare_vdp1_model separately checks texture residency, allocation
  capacity and payload validity. Position slots, UV prefix, UV templates
  and topology already have independent reuse paths. A placement hit
  does not prove its subdivision destination or material remained valid.
  A prepare call does not establish a texture upload.
* Existing FIELD_CACHE_TRACE aggregates 120 builds. Its windows mix
  changed and retained frames and cannot identify the work on a late
  display. Join the existing classifier and counters at successful
  presentation. Compare all eligible frames including fast controls.
  Do not change geometry until we can distinguish variant switches,
  membership changes, relative reorder, resource and matrix changes.

## 10C and 10D | Diagnostic gate

Run the [offline checker](Lagi_P14B10D_validation.html) on one launch.
Use Full view and the same clocks, hold a smooth A5 view, repeat the
slow stretch in both directions three times and include a slow pan.
Valley is an optional contrast. Use the prior untraced build for FPS
acceptance. The classifier, per-placement clocks and logging can perturb
this build. Report classUs as a cost, never subtract it from vblanks.

With the existing Vita toolchain and Release cache configure with
`-C cmake/P14B9FixedPacing.cmake -DLAGI_FIELD_CACHE_TRACE=ON -DLAGI_FIELD_REBUILD_TRACE=ON`
in that order. Field placement and subdivision caches must stay on.
Reloading the 9 profile alone turns both diagnostics off. A fresh
configuration enables the pacing optimizations without these traces.

The renderer emits FieldRebuild after presentation for consecutive
Full field publications with a two-vblank target. It skips context
boundaries and comparison baselines. History resets on ownership epoch,
field area change or build gap. The classifier compares explicit field
placements by bundle/cell/object. A different offset is a variant
signal, resource changes count only at equal offset, and a matrix
change can accompany either. Entry/exit and relative reorder are
independent. Duplicate identities suppress attribution. Other static
submissions can still change the signature.

same and shifted count matching versioned source polygons with a
matrix at the same or changed starting offset across static rebuilds.
This includes source offsets occupied by non-environment submissions.
These are candidate volumes only. Actual emitted slots, materials,
lighting and command ranges need separate validation. prefix and
suffix are retained polygon records, hits/misses are placement lookups.
geomReuse and texReuse describe checks inside prepare only. uploadUs
includes the preparation or position-sync branch, texUs, subdivUs and
copyUs are component timers. xyz and uv track subdivision writes.
Use the original log for joint analysis. Avoid summing nested timers
or overlapping classes.

10E remains gated on measured dominant causes and validation of the
destination slots. No new reuse or draw-order change in this package.

### 10D.1 | Hardware package

Release 57a8dd7. 15 existing host suites plus field history, placement
and subdivision passed. Vita syntax checked with fixed and traced paths.
Fresh default configuration and diagnostic clear trial / GPU pass timing
compatibility checked. The checker caught escaped newlines in the first
trace build. Corrected the records and verified newline termination in
the packaged executable. Node test used the extracted 40-field format,
mixed causes, duplicate identities, two areas, ten negative inputs and
two insufficient runs. CRC checked 54 entries and matched SELF. No
device claim. VPK SHA-256
9daaa23b43a07114141988a355b32d36d15c6c85983387c92eade8c0c25b10c1.
