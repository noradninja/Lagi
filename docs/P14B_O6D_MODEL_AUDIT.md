# P1.4B.4O.6B–D — model coverage and primary lighting

## Device evidence from O.6A

[Startup controls and SDK trace](P14B_O6A_RASTER_VALIDATION.md).
Dec 19 log lagi(20261219-174329).log passed readback at no MSAA.
Unculled 2304/2304, CW 0/2304, CCW 2304/0. All four error counters
were zero. Four retained phases passed. All 13 base states used CCW,
reverse winding, LESS_EQUAL, 960x544 and subdivision. Both reference
publications matched both signs. Publication 1200 under +1 estimated
266 hidden of 1267 survivors, 258 dynamic, 1064 requests and 216/926
complete runs. At 1440 the dual audit still spent 9370 us on a cache hit.
This establishes +1 for the tested base state only.

## Implementation and boundaries

* ab1e000 adds the default-off LAGI_NATIVE_COARSE_AUDIT gate. From the
  O.6A cache enable it and set LAGI_NATIVE_OCCLUSION_WINDING=1. Keep
  frame corner cache, retained probe, model work, fast and ordinary
  occlusion audits ON. Keep the previous Build A arithmetic. To return
  to O.6A set the coarse option OFF and winding 0.
* 4c4830f adds conservative world bounds and fixed-capacity selection.
  buildNativeSceneFrame emits one physical SceneSubmissionRange per
  appended model and verifies its covered prefix before sorting in Azel
  order. Remapped static orders are refreshed on reuse. RenderSubmission
  in lagi_render_bridge.h has no stable parent actor ID. Neither a light
  slot, model pointer nor neighboring order establishes actor membership.
  A single submitted model is the largest proven unit used here.
* 31cd1cf samples after CPU mesh assembly but before Gouraud visibility.
  It cannot save model assembly or transforms at this boundary. Scan all
  eligible static candidates and rank by projected area limited by the
  clipped bounding rectangle. Rasterize at most twelve using the existing
  nine-point projection and grid. Twelve is a test parameter. Reuse only
  with identical eligible source indices, coordinate bits, scene and WVP
  at fixed native dimensions. Dynamic bounds are recomputed every sample.
  Mixed, biased, mesh, animated color, billboard, shadow, invalid and
  clipped model targets stay visible. The test compares the nearest
  box depth against the final opaque grid. Source order can still make
  removal unsafe. A matching base state, successful startup sign and
  exact range replay are required for attribution. Inspect any
  NativeCoarseSkip or coarseOnly greater than zero before proceeding.
* 90be689 reconstructs the recorded primary corner requests in physical
  order. Two scratch traversals call NativeFrameCornerCache::evaluate
  on the same inputs, alternating which goes first. Check valid=1 and
  compare reducedFirst groups, cache hits and rebuilds separately.
  primaryNetUs = fullUs - cutUs - buildUs - queryUs. This is a signed
  microbenchmark. It excludes trace construction, full reference audit,
  logging, other lighting, payload, actual draw submission and GPU time.
  It cannot establish a live frame-rate gain. Zero-removal pairs show
  timing noise. Never infer total speedup from run counts.

## Next device test

Use the [offline log checker](Lagi_O6D_validation.html). Cold boot, load,
hold the two crowded Caravan angles for 25 seconds each, pan slowly
through them three times, then hold flames against sky for 20 seconds.
Return the fresh full log. Look for a positive startup sign, single
winding, applied=0, complete sample pairs, no extra coarse decisions,
matching reference, both camera conditions and paired primary costs.
Investigate missing pairs. Check 1.5 ms moving and 0.5 ms stationary
goals against buildUs + queryUs. Expect diagnostic hitches. Do not
authorize production rejection from this test alone. Clipping, textured
coverage, command ordering and the live frame budget remain open.

Host checks passed under MSVC C++17 /O2 /fp:strict with assertions enabled
for native_raster_probe_test, native_occlusion_audit_test,
native_coarse_occlusion_test and native_coarse_sampler_test. The last
uses simulated platform and light inputs to exercise the sampler.
Vita Release linked and packaged. Verified archive CRC and SELF equality.
VPK SHA-256 20f527c2b689900c1cfb8b65584433fa50d796f124b85601479b47f5d97d7253.
