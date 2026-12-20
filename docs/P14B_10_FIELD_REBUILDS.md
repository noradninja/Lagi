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
