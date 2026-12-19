# P1.4B.4O.6A — device raster validation

## O.5 hardware receipt

See [the prior audit](E5_CAMP_CARAVAN_MORPH_AUDIO_AUDIT.md) for the original
A/B and scalar results. The Dec 19 log lagi(20261219-160754).log and
10-58-19 recording used both windings and Build A arithmetic. No rejection
was active. The log did not report the source SHA or clocks.

71 publications, 142 winding evaluations, 9 same-publication reference pairs.
All 18 comparisons matched coverage and decisions. No budget exhaustion.
Target projection failed open for 7, 5 and 2 targets at 8160, 8280 and 8400.
18 retained hits. The two dense holds averaged 8.86 and 8.67 ms for the
dual diagnostic on hits. 13 Caravan rebuilds with at least 900 visible
quads averaged 12.70 ms. Cost excludes reference and other instrumentation.
Do not sum the two winding costs or treat the diagnostic as per-frame work.

Five ordered peaks at 6763, 6943, 7123, 7303 and 7483 contained 1160–1177
survivors and 853–870 runs. Adjacent ScenePerf samples averaged 7.83 ms light,
18.06 ms CPU preparation and 8.24 ms GXM wait versus 2.17, 10.53 and 8.61
in the ten adjacent lighter views. Counters overlap and samples are staggered.
The observed 19–20 FPS with flames outside the view and 30 FPS with flames
against sky support investigating earlier geometry rejection. The final
tent-only view was already fast despite substantial estimated hidden work.
Never choose a winding by its estimated savings.

## Source trace

* VitaSDK [GXM declarations](https://docs.vitasdk.org/gxm_8h_source.html)
  identify cull mode 2 as CCW. The local GXM 03.570.011 context.h entries for
  sceGxmSetCullMode, sceGxmSetViewport and sceGxmSetDefaultRegionClipAndViewport
  describe screen-space winding and the default viewport. At 960 by 544
  the XY mapping is (480 + 480 x/w, 272 - 272 y/w). Normal Z buffering maps
  to 0.5 + 0.5 z/w. The CPU grid uses z/w and accepts only [0,1]. Its
  0.0001 depth margin corresponds to 0.00005 after this viewport transform.
* Both lagi_color_v.cg and gouraud_subdiv_v.cg use the same position
  multiplication. The test uses identity WVP, W=1, the unblended color
  program and the production 9-vertex / 24-index topology. Positive sign
  means positive edge determinant after Y inversion. The two signs are
  made by mirroring the vertex grid. Counts are ordered positive, negative.
* neptune_renderer.cpp requests CCW culling for reverse winding, CW otherwise
  in filled mode. Ordered shadows can use no culling, ALWAYS and disabled
  writes. Blended runs disable depth writes. Transparent holes, biased
  ground effects, mesh, local origin and intermediate command dependencies
  require independent checks. Final opaque coverage cannot certify an
  earlier draw was unnecessary.
* RenderSubmission (include/lagi/lagi_render_bridge.h) has model generation,
  transform and source indices. It does not supply a general actor identity.
  Do not group limbs by pointer or consecutive order. Existing range queries
  already combine eligible projected targets after preparation. O.6B needs
  conservative bounds before per-quad work plus proof of group membership.
  Keep mixed or uncertain groups visible. O.6C should bound occluder cost.
  O.6D needs paired savings and cost measurements before activation.

## Device gate

Use the existing O.5 build cache. Enable VDP1 retained color probe, model
work audit, occlusion audit and fast audit with winding 0. Both the retained
probe and fast audit are required. The added scene runs after the four
retained-color phases, on their private target before release. It does not
change the retained result. Build and install the VPK, cold start, load an
existing save, enter Caravan and hold a populated angle for ten seconds.
Pan once. Return the complete fresh log. Use [the offline checker](Lagi_O6A_validation.html).

Require one NativeRasterProbe PASS at readback, none=2304,2304 and opposite
complete CW and CCW pairs. Check both depth directions including near-far-plane
spacing, equal LESS versus LESS_EQUAL, write-disabled control, guard pixels
and quarter/three-quarter pixel edges. All error counts must be zero.
Check VDP1RetainProbe PASS and the matching NativeOcclusionRasterState.
Failure, missing output or conflicting signs leave both hypotheses open.
A passing sign only identifies the survivor for the tested base state.
Perspective, clipping, arbitrary slopes, textured coverage, ordering and
production performance remain open. Keep certified=0 and applied=0.

Host validation uses tests/native_raster_probe_test.cpp and
tests/native_occlusion_audit_test.cpp with C++17, assertions enabled and
strict FP. The fixture tests both sign mappings and corrupts each region
in turn. It cannot emulate SGX.
