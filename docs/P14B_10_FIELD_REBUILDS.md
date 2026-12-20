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
