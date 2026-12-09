# P1.1 — Native-grid RBG0 line-color predecode

2026-12-09. First optimization candidate from the E.3K hardware report. Based on the observed 188 Gigralyph renderer heartbeats: overall median 33.20 ms, 91/188 over 33.33 ms; most-recent lineRows marker median 31.91 ms (120 samples, 23 over), lineLookup median 37.48 ms (68 samples, 68 over). GXM finish wait medians 18.98 vs 24.38 ms. These are heartbeat correlations, not synchronized GPU pass measurements or proof of causality.

## Design

The existing mode 3 final compositor selects the exact center of a 352x224 resolved RBG texel, maps to the projected Saturn dot and uses two dependent RG32F texture fetches (affine origin/step, then RGB555 lookup). Materialize the same second-image colors on the 352x224 grid on CPU, with one 32-bit ABGR8888 texel per resolved pixel. Reuse the proven coefficient span admission, exact captured fixed-point accumulator, single-color LCTA eligibility and palette decoder. Precompute projected dot offsets and a bounded palette (up to 1024 colors), then use integer add/shift/lookup/store per pixel. Reject potentially ambiguous fused/non-fused projected-dot selection; retain mode 3 on rejection or allocation failure. No unsupported state expansion or approximate gradient. Mode 4 samples at the same native pixel center with one point-filtered sampler3 fetch. RGB555 rounding, additive and ratio calculation, sprite priority, raw RBG as the second source for higher priority sprites, normal NBG1 route, and previous row/raw/lookup paths are unchanged in semantics. No new render pass. No change to Vita output resolution, Gouraud subdivision, geometry, simulation, audio or story.

Memory: 78,848 texels, 315,392 bytes (308 KiB) staging plus the same logical GPU texture size, allocated lazily (GPU allocation granularity may be larger). Existing previous-frame retirement ownership applies to uploads and release. There is CPU fill/upload work every admitted frame; measure the actual tradeoff on device rather than infer a frame-rate gain from texel count. A mode 4 branch exists in the shared shader even when the opt-in is OFF; do not describe an OFF build as byte-identical to the previous binary.

Independent CMake option LAGI_RBG_LINE_COLOR_NATIVE_MAP defaults OFF; enable with -DLAGI_RBG_LINE_COLOR_NATIVE_MAP=ON, keeping LAGI_RBG_COEFFICIENT_ROWS=ON and all previously validated E021/E022/fullres settings. New mode log field lineMap=1 indicates successful native-map preparation; lineLookup=1 is the existing fallback. Keep serialized LAGI_GPU_PASS_TIMING=OFF for acceptance.

## Host tests

Using BTL_A5_2.PRG extracted from original Disc 1. Source/test blob hashes verified; original shared coefficient address/span headers copied exactly (91c8c314423214788bf605b5249b1e83114abeb7 / 0f3b37c083bdbf5cd07374b23e12502dd569e18a). Local fixture used an extraction of the existing line-color state/palette/lookup functions, not a full native repository checkout.

- tests/rbg_line_color_native_map_test.cpp: PASS, 1152 maps and 90,832,896 exact RGB555 pixels, using original palette words in synthetic coefficient states, both CRAM modes, palette banks, signed increments, wrap and multiple projected widths. Unsupported input rejection preserves prior output. All 1152 valid sampled configurations admitted.
- tests/rbg_line_color_native_map_shader_test.cpp: PASS, 6,266,880 final display pixel comparisons across 12 coefficient configurations, varied priority, visibility, additive and ratio values; verifies mode 4 equals mode 3 in RGB555 and alpha and one versus two line-color reads on RBG wins. Actual shader source blob 946b078abacfa7a6cf780391eb4b9c86eb233717 converted to host C++ by removing only semantics; mocked point texture reads, not PSP2CGC or SGX execution.

Both compiled with g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie. To run shader fixture from full checkout, generate rbg_ratio_composite_host.inc from shaders/rbg_ratio_composite_f.cg by replacing :TEX(COORD|UNIT)[0-9]+ with empty string and add its directory to host include path. The test uses the actual shader body.

## Hardware validation

Build the opt-in candidate with the existing Vita release cache, keeping fullres and the E021/E022 activation flags ON. From the same pre-Gigralyph save, play all phases (including camera rotations and beam effects), record FPS and full log, check mode markers and compare renderer/GXM/prep distributions to baseline. Verify the gradient/horizon, beam/mesh transparency, health/WEAK/targeting, and visual parity during camera rolls. Target 30 FPS, typical renderer <=28 ms for headroom; this change is not yet measured on Vita, and alone may not meet that target. If no native-map markers appear, investigate admission/texture allocation first. If performance remains short, use the log to decide P1.2 GPU workload optimization; do not undo accuracy improvements. No Camp exit/dragon/plant changes in this checkpoint.

No VitaSDK/PSP2CGC compile or actual hardware performance measurement was performed in this environment. Main unchanged.
