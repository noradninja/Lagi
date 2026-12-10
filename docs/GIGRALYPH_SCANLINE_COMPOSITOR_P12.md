# P1.2 — Exact scanline-only compositor and battle-camera correlation

2026-12-10. Branch feature/field-geometry-cache. Runtime candidate fb3edad, camera validity hardening 3d91739. P1.1A–C is retained; P1.2 is a separately opt-in hardware candidate, not a validated speedup.

## Why this checkpoint

P1.1A–C map OFF: 195 mode-2/3 renderer samples, median 32.775 ms, 79/195 over 33.333 ms. Map ON: 190 mode-2/4 samples, median 30.0025 ms, 14/190 over 33.333 ms. All 14 ON misses are mode 2; map mode 4 median 26.8475 ms, row mode 2 median 31.475 ms. Row median tasks 2.595 ms; renderer-only timing does not establish present cadence. Finish is wall-clock completion wait, not an isolated GPU pass timer. OFF and ON runs are not identical workloads. See the [ledger](GRAPHICS_OPTIMIZATION_LEDGER.md).

User observes near-30-FPS movement and slower stationary quadrant charging. Coefficient mode is a plausible explanation: valid fixed dot != 0 selects map/lookup; scanline preparation admits dot == 0. We have not proved the camera-motion relationship or authored quadrant. Sprite coverage and geometry vary, too.

## P1.2A — correlation

Existing ScenePerf heartbeat is followed in native battle by BattleCameraPerf, after renderer timing closes. It logs published frame, lineMode, rowShader, dot, fixedValid/fixedDot, poseValid, directView, deltaValid/frameDelta, camera position/target and squared deltas. The pose is the published presentation camera, not input or authored quadrant; a direct native view can differ. Only interpret delta when poseValid and deltaValid are true. FrameDelta is the change between successive rendered snapshots, not the log sampling interval. Pair with preceding ScenePerf and existing deadline/presentation records. No new forced finish, readback or per-frame log. Compare pose/camera observations against video.

## P1.2B — specialization

New shaders/rbg_line_row_composite_f.cg retains exact legacy mode-2 sample address floor(uv.y*224), clamped to 223, then (y+0.5)/256, with point filtering. Retains VDP1/RBG priority and raw second image, RGB555 ratio/add and output alpha. CPU admission is current prepared mode 2, NBG0 disabled, and successful program patch; otherwise legacy mode 2. Mode 4 and its dedicated shader remain unchanged. Independent program ID and geometry/backColor/rbgState uniform handles selected before uniform reservation; no lineAddress/lineRotation uniform writes on this route. Existing row texture and its ownership are unchanged; released with existing compositor lifecycle. No new render target, pass, texture upload or texture fetch. Existing shader compiler options -Wperf -fastprecision -O3.

Opt-in LAGI_RBG_LINE_ROW_COMPOSITE defaults OFF. The shader is built/linked, but not selected when OFF. lineMode stays 2 (same representation), rowShader=1 identifies the specialized program, rowShader=0 identifies legacy or other mode.

## P1.2C — PowerVR precision review

Keep the first hardware candidate FP32 to isolate shader specialization. The SGX engineering standard requires precision-specific evidence. A narrow RGB555 ratio numerator is integer 0..992 and representable exactly in IEEE binary16. Integer-domain multiply/add (including MAD-shaped expression) is a later candidate, not proof of SGX lowering. Do not demote sampler coordinates, color recovery, byte metadata or final normalization globally. Preserve conditional reads and existing 1 KiB row texture; no claimed logical bandwidth reduction in mode 2, since fetch counts are unchanged. Benefit is expected from smaller shader and less control/coordinate work; only PSP2CGC and device can confirm.

Executed tests/rbg_line_color_precision_audit.py: 256 decision-byte recoveries and all 32^3 = 32,768 single-channel bounded ratio cases exact under individual IEEE binary16 operations. Counterexamples: arbitrary byte 37 recovers RGB555 4 in FP32 versus 5 in FP16; byte 185 recovers 22 versus 23; final normalized RGB555 level 20 yields UNORM8 165 versus 164; 30/544 output row texel selections differ after half UV/product rounding. Therefore no blanket half/fixed conversion. Keep FP32 coordinate, recovery and final output domains; if hardware data warrants, independently test a half integer-color kernel with explicit conversions and actual compiler diagnostics.

## P1.2D — host validation

Built actual shader bodies as host C++ by stripping only TEXCOORD/TEXUNIT semantics, using synthetic point-sampled rows and 8 full 960x544 patterns varying priorities, selector code, visibility, ratio/additive mode and colors. Exact float RGB and alpha compared, plus row and decision fetch counts. PASS 4,177,920 comparisons, zero mismatches. Used g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie. Local file Git hashes checked against repository blobs: legacy f4ea2425af853698bf7ee8f52920c7b7949f3743, candidate 07255c2389ca74645e161e9656bfe0d42d0a9067, fixture d43e6e9a0b4869cd64c558e583688126f8f3bc67. Precision audit script local Git hash 3ac209ddaa1365b0834e90ed47e0e2082bcca124. This is not a complete native checkout; GPU compilation/linking, GXP resource pressure, actual timing and visual parity are not yet verified.

Host fixture: generate rbg_ratio_composite_host.inc and rbg_line_row_composite_host.inc by removing :TEX(COORD|UNIT)[0-9]+ from corresponding shaders; place includes beside tests/rbg_line_color_row_specialization_test.cpp or use include search path. Compile with the flags above and execute. Precision audit uses only Python standard library.

## Next hardware acceptance

Preserve existing cache options and full resolution. Set LAGI_RBG_LINE_ROW_COMPOSITE=ON, LAGI_RBG_LINE_COLOR_NATIVE_MAP=ON, LAGI_RBG_COEFFICIENT_ROWS=ON, LAGI_GPU_PASS_TIMING=OFF, LAGI_E021_ACTIVATE=ON, LAGI_E022_BUILD_SERVICES=ON, LAGI_E022_ACTIVATE=ON. Capture the PSP2CGC warnings. Test standing in each quadrant for meter charge, move between quadrants, all boss forms and camera attacks, gradient/horizon, beams, Gouraud, targeting and UI; keep audio and 30 Hz behavior unchanged. Capture complete log/video. Confirm rowShader=1 for admitted mode 2, rowShader=0 in mode 4; compare row median/p90, task costs and actual display cadence. Aim row typical <=28 ms and sustained 30 FPS, not just renderer-only deadline. If specialization regresses, compare same commit with row flag OFF. Do not combine another precision or texture experiment before this result.

Separate E022 skip issue: Start during E022 left black screen and music continued instead of fade-in to Camp. Log at line 7889: owner held, scene failed or cancelled; reset required. Preserve natural completion and trace authenticated skip retirement/successor separately; P1.2 does not change E022.
