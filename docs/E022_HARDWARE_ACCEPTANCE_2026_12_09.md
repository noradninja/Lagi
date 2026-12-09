# E.3K first Vita hardware acceptance — 3de5898

2026-12-09, user hardware report. Build and link passed. This is a record of observed hardware behavior, not a claim of full acceptance. No runtime changes in this checkpoint.

## Results

51 passed, 2 failed, 3 not tested (56 original checklist items). Additional shared scenery defect reported outside checklist.

- Gigralyph: 6/6 functional regression tests pass (intro, models, forms, damage/health/WEAK, gradient/beams, victory/rewards). Performance remains consistently below 30 FPS, missing the intended presentation slot by one vblank.
- E021: 7/7 pass, including spear, dragon morph, cave departure and fade.
- E021 to E022: 5/5 pass; automatic entry, no indefinite black/white screen or unexpected world map.
- E022 visuals: 10/12 pass. Dragon absent from cinematic but present after Camp loads. Three additional streamed models not separately verified. Geometry, textures, Gouraud lighting, ground/sky planes, horizon, character/animation, camera, shadow checklist, subtitle and fade checks passed. The dragon-specific animation/shadow appearance cannot be independently confirmed from the missing model.
- E022 audio/performance: 8/8 pass, including startup, PCM sync, cues, no repetitive clicking and approximately 30 FPS.
- E022 to Camp: 8/8 pass, full cinematic, final fade, bars removed, Camp loads, Valiant Wing remains current, Edge controllable and expected interactions.
- Camp: 7/10 pass, including movement, dragon/NPC targeting, menus, audio, save and reload. Leaving Camp loops to intro cinematic rather than returning to world map. World map and subsequent gameplay not tested.
- Saturn reference image shows slender vertical blue/gray plant sprites above dunes. Missing in BOTH E022 and interactive Camp, suggesting shared town grid/billboard path rather than E022-only VDP2 ground plane. Exact descriptor and draw service still to trace. E022 grid preflight previously established eight billboard placements; this validates data, not rendering.

## Priority order

1. Gigralyph performance, per user request. Preserve 960x544 fullres, existing Gouraud subdivision, point sampling of geometry, arena gradient, beams, mesh transparency, simulation and audio behavior. At nominal 60 Hz, 30 FPS is two vblanks (33.3 ms); three vblanks is 50 ms (20 FPS). Missing a presentation slot is not proof of 50 ms GPU work. Use a matched pre-boss save and existing ScenePerf/presentation metrics to separate producer tasks, renderer CPU preparation, GXM wait and presentation phase. Existing docs/COMBAT_PERFORMANCE.md measurements are historical, not this build. Serialized GPU pass timing is diagnostic only; leave off for acceptance. No current log attached to this report; request the existing capture first rather than require a new run. Target sustained 30 FPS with headroom and preserved visual/gameplay parity.
2. Camp exit loop. Trace original Camp subscene 2 exit and MAIN successor, compare current/next status and saved return context against log. Do not replay E022 or invent world-map destination/flags. Verify existing post-E022 save can leave Camp, world-map selection and next gameplay.
3. E022 borrowed dragon visibility. Existing native town/E006 dragon calls use begin/end_view_relative_submission_scope to avoid a double camera transform; the E022 adapter lacks this scope around its submitModelAndShadowModelToRendering call. This is a concrete candidate, not hardware-confirmed cause. Audit camera root and actual model submission/visibility; compare known-good town dragon. No change to persistent dragon state or stream decoder absent evidence.
4. Shared blue/gray plants. Trace original billboard list and native town grid Draw service across E022 and Camp, texture/palette, anchor/scale and depth/mesh behavior. Correct shared path where evidence supports it. Verify all three streamed actors and both scenery contexts.

E022 activation remains opt-in as in tested build. Keep main unchanged. No fixes or fresh profiling performed in this documentation commit. Hardware report does not establish actual teardown log markers or timing counters; obtain log for verification.
