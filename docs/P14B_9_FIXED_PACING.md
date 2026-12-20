# P1.4B.9 | Fixed pacing hardware gate

## 9A | 8E results, 20261220-205458

Release 7f841a3. 1951 eligible samples, no excluded fallbacks.
Both arms overlapped clear and CPU lighting. Only the second text
snapshot copy varied. See [the trial](P14B_8_PUBLICATION.md).

Heavy mode 2 composite missed 224/242 deadlines copying vs 1/243
exchanging. Of 211 matched pairs, 206 recovered and none lost.
Median publication savings were 1916 and 1932 us by order. Elapsed
savings through presentation entry were 2320.5 and 2364 us. Median
text cost went from 1960 to 2 us, final wait from 7914 to 7904 us.
This supports continuous exchange. Do not add separate trial medians
as a measured combined gain.

Garil 3/0, 3/2, 3/4 late counts fell from 10/92, 12/49, 41/120 to
2/86, 2/53, 15/122. 3/1 and 3/3 stayed on time. In 3/4 the 33
matched pairs recovered three deadlines and lost four despite about
2250 us median elapsed savings. Motion and cache state remain relevant.
The operator saw alternation in Caravan and Garil. Valley and visual
correctness remain open. Test both optimizations continuously before
any global default change. No geometry changes in this build.

## 9B and 9C | Release configuration

On an existing Vita Release build use
`cmake -S . -B <build> -C cmake/P14B9FixedPacing.cmake` then build
`Lagi.vpk-vpk`. The initial cache overrides previous A/B flags.
Default builds stay selectable. The profile enables fixed clear overlap
and text exchange, keeps the incremental copy prerequisites, and turns
off staging, battle VFX and field cache traces. Neither alternating
schedule runs. Keep ordinary startup, snapshot and field deadline logs.
The FixedPacing marker confirms the configuration. It cannot establish
that any given frame met the eligibility conditions.

Exchange requires modes 1-3, no retention request, no menu or save
layout, scope zero, all 129 blocks owed and a fresh pending bank.
Other paths retain 8B ownership and fallback rules. The trial still
uses the same eligibility test with an additional schedule condition.
Lighting remains on CPU and the transfer still retires before binding.

## 9D | Garil 3/4 trace

Joined ClearPace.pub, BankDetail.pub and FlightPresentOutlier.frame in
the 8E run. All 15 late exchange samples in A5 had baseline=1,
vblanks=3 and rebuild=1. Six on-time exchange samples also reported
rebuild=1. The outlier logger only runs over 30 ms render or two
vblanks, so missing records cannot be treated as cache hits.
14/15 late samples spent over 2 ms in upload. Example 9757 had
8398 us build, 1479 cache and 3506 upload, with 2 us text.
Across all logged A5 late intervals with a baseline, 59/62 in the
scheduled exchange blocks reported rebuild, versus 138/222 in copy
blocks. Outside the sampled rows the schedule alone cannot confirm
an exchange. These outlier counts have no on-time denominator.

Source trace in src/platform/vita/neptune_renderer.cpp follows
[the field cache investigation](FIELD_GEOMETRY_CACHE.md).

1. buildNativeSceneFrame captures previousMappedPrefixValid and clears
   it until successful preparation. After dynamic classification the
   ordered static signature includes model and bundle identity,
   placement, polygon count and available matrix. A change sets
   g_liveTownStaticRebuilt, the exact bit logged by recordFlightPresentation.
   Static placement and prefix reuse can still hit during a rebuild.
2. The later signature also folds in total polygons and ordered material
   indices. Invalid prefix, unavailable resident model, dirty textures,
   texture count changes, signature changes or missing required base
   payload trigger prepare_vdp1_model. Otherwise the position sync path
   can skip legacy writes in subdivision-only mode.
3. The upload timer covers that whole choice. prepare_vdp1_model tests
   resident texture state and geometry capacity separately. It can keep
   mapped allocations and still rewrite subdivision payloads. Geometry
   capacity is already reserved for native scenes. No evidence here
   establishes a fresh allocation or texture transfer on each miss.
4. If A5 still drops, use existing FIELD_CACHE_TRACE classification,
   placement, preparation and subdivision windows in a separate build.
   Correlate changed placements, order, LOD, texture dirtiness and
   subdivision writes with outliers before changing cache keys.
   Preserve the exact static ordering and boundary rules in this test.
