# P1.1A–C — Split shader, exact run decoder and synchronized timing

2026-12-09. Continuation of 9d1c8cb after the first native-map Vita acceptance. User reports seven of nine checks passed, with no visual regressions but no FPS improvement and no sustained 30 FPS. Full resolution is retained.

## Observed baseline

Prior boss log: 188 samples, median renderer 33.20 ms, 91 >33.33 ms. New P1.1 log (lagi(20261209-215647).log): 184 samples, median 35.58 ms, 141 >33.33 ms. Last-marker mode comparison (not exact per-frame GPU attribution): old lookup median render 37.48 ms / GXM finish 24.38 ms / CPU prep 10.10 ms; P1.1 map 34.86 / 17.89 / 14.91 ms. Old rows 31.91 / 18.98 / 10.38 ms; new rows 36.09 / 23.58 / 10.21 ms. This supports testing the map approach further but does not prove that the shader compiler caused the rows regression or that the map saved a specific isolated GPU pass duration.

## Implementation

P1.1A: restore the original rbg_ratio_composite_f.cg byte-for-byte (blob f4ea2425af853698bf7ee8f52920c7b7949f3743). New rbg_line_map_composite_f.cg has no raw coefficient or affine lookup branches and no NBG0 route. CPU admits only the existing exact per-dot native-map state, with NBG0 disabled; dedicated program has separate patcher ID and three uniform handles (geometry/backColor/rbgState), selected before uniform reservation. Registration, texture and map admission failure fall back to legacy lookup/raw modes. Diagnostic and scanline paths remain on their existing programs. Program and texture released via existing compositor lifecycle. No new render pass.

P1.1B: separate map plan from expansion. Plan includes exact projected-dot offsets, relative origin/increment and resolved RGB555 palette; equality compares full inputs, not hashes. Reuse previously uploaded texture only on equality with current successfully admitted inputs and valid storage. Allocation and release clear validity. Expand groups of eight contiguous pixels when the relative endpoint indices are equal (monotone admitted coefficient sequence); otherwise compute each pixel exactly. Replace software fma calls in the admission test with binary64 calculation rounded to binary32, retaining the rejection of disagreement with separate binary32 operations. The 352x224 staging buffer remains in cached memory: probeGpuAlloc allocates USER_RW_UNCACHE, so writing individual pixels directly into the GPU-visible mapping may be counterproductive. Keep bulk upload and measure first. No resolution reduction or approximate gradient.

P1.1C: ScenePerf heartbeat includes lineMode (0 none/diagnostic, 1 raw, 2 rows, 3 lookup, 4 native map), lineMapPlan, lineMapExpand, lineMapUpload (microseconds) and lineMapReuse (1 if the uploaded plan matches). Reset at start of composition, record exact selected mode in the same sample rather than infer from last transition marker. Timings are CPU wall intervals, not GPU timestamps; shader registration/allocation not included in these stage timings. No serialized GPU wait or additional per-frame log. Keep LAGI_GPU_PASS_TIMING=OFF.

## Executed local validation

g++ C++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie, using original BTL_A5_2.PRG from Disc 1:
- tests/rbg_line_color_native_map_plan_test.cpp: PASS 1152 admitted maps, 90,832,896 exact pixels (signed dot/line, wrap, palette modes and banks, inverse widths, both long and short runs), exact repeated-plan equality, palette mutation and rejected input preservation. 7,040,000 additional randomly sampled projection checks versus std::fma.
- tests/rbg_line_color_native_map_shader_test.cpp: PASS 6,266,880 final-resolution shader comparisons, RGB555/alpha parity with legacy lookup and one versus two line-color fetches, for the admitted NBG0-disabled state. Both actual shader bodies compiled as host C++ after stripping only TEXCOORD/TEXUNIT semantics; point fetches mocked. Tested blobs: decoder f6c4954a0822aa204b0f5d54564447b3a1a5382b, plan test d109cd77b606508b7cf960f7a63387ec9f26730a, shader test e3b54fea557543f840e25f20c58563da6c02d7eb, dedicated shader 16fb004d7e02214bdbd594f856ffb08cb986bad2, legacy shader f4ea2425af853698bf7ee8f52920c7b7949f3743. Coefficient address/span headers matched original blobs; line-color palette/lookup dependencies extracted locally from source. Not a complete native checkout.

Host shader fixture needs both rbg_ratio_composite_host.inc and rbg_line_map_composite_host.inc, generated from corresponding shaders by removing :TEX(COORD|UNIT)[0-9]+.

## Next hardware test

Build current feature branch with LAGI_RBG_LINE_COLOR_NATIVE_MAP=ON, LAGI_RBG_COEFFICIENT_ROWS=ON, LAGI_GPU_PASS_TIMING=OFF, LAGI_FULLRES=ON, LAGI_E021_ACTIVATE=ON, LAGI_E022_BUILD_SERVICES=ON and LAGI_E022_ACTIVATE=ON, retaining all other known-good flags. Compare the same boss phases and camera rotations. Record complete log and visual acceptance, mode 2 vs 4 render/CPU/GXM timing distributions, map plan/expand/upload/reuse, and actual FPS. Confirm legacy shader row performance returns toward baseline, compare map overhead, then decide whether a separate row-only shader or further GPU work is warranted. An optional comparison build with native map OFF uses the restored legacy shader.

PSP2CGC compilation, Vita linking, SGX behavior and performance gain are NOT verified here. No Camp exit, dragon or plant changes. Main remains unchanged.
