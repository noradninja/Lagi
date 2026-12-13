# Neptune graphics optimization ledger

**Last updated:** 2026-12-10. Runtime checkpoint: [561e205](https://github.com/noradninja/Lagi/commit/561e205dd24d5f0f3c2a2776942854d0c2147d55), feature/field-geometry-cache. P1.1A–C native-map hardware performance accepted as a partial improvement; P1.2 row specialization awaits Vita acceptance.

This is the persistent index of graphics performance experiments: what we tried, why, what changed visually, what actually happened on hardware, and whether to retain, reject or revisit the technique. Read this before proposing another optimization. Append new evidence to the relevant ID rather than erasing failed attempts or rewriting historical results. Detailed subsystem notes remain the source of truth. This first retrospective covers the documented October–December experiments and selected earlier project observations; it is not an exhaustive audit of every historical commit.

## Operating rules

All graphics changes must follow the [Neptune PowerVR graphics standard](NEPTUNE_POWERVR_GRAPHICS_STANDARD.md): target Series5XT, review precision domains and conversions, MAD opportunities, dependent reads, bandwidth, tile-based visibility and safe GXM resource lifetime. Record compliance and any justified exception in the experiment entry. This is a review requirement, not a blanket shader conversion.

- Azel decides; Lagi services; Neptune renders. Do not alter authored simulation, animation cadence, culling/LOD, effects, visibility, priority or blending to hide a renderer performance problem.
- Acceptance baseline is 960x544 full-resolution output, Saturn Gouraud subdivision, intended world point sampling, accepted UI/video filtering, no MSAA. Native VDP2 resolve at 352x224 is not a change to output resolution. Lower-resolution experiments require explicit approval and a separate acceptance profile.
- At nominal 60 Hz, 30 FPS has a two-vblank (33.33 ms) presentation interval; one missed vblank can yield 50 ms / 20 FPS. Prefer typical rendering around 28 ms or lower for headroom, not just median below 33.33 ms. Do not treat the extra vblank as measured GPU work.
- Host math/pixel tests, Vita compile/link, device visual acceptance and device performance acceptance are separate gates. Preserve exact fallback and resource/texture retirement semantics. Do not label an untested optimization a win.
- Compare equivalent scenes and workload bands, ideally the same save, camera/phase, flags, renderer mode, hardware/clocks and logging. Full runs need not be identical. Keep original Saturn reference and Vita video/log together, and save the baseline log before the next run.
- ScenePerf is a heartbeat, not a complete frame trace. CPU preparation, geometry, composition, uploads and tasks may overlap or nest; do not add them together. GXM finish wait is CPU wait, not isolated GPU execution. Use actual presentation windows/deadline counts as well as renderer median/tails. Keep serialized GPU pass timing off for normal acceptance; use a distinct diagnostic capture if necessary.

### Disposition key

**KEEP** = accepted device result or documented benefit with boundaries stated; **PARTIAL** = useful measured improvement but incomplete target or attribution; **REJECTED** = tested without useful gain or regressed, avoid repeating unchanged; **PENDING** = implemented/host tested, no isolated device conclusion; **DIAGNOSTIC** = observation only. KEEP does not guarantee a universal FPS gain. Historical flags and commits are not necessarily current defaults.

## 1. Presentation, filtering and menus

| ID / experiment | Evidence and graphics result | Disposition / rule for future work |
| --- | --- | --- |
| G01 — Arithmetic screen-space dither versus repeating 2x2 point lookup | Oct 10, 508bf754. Large sprites no longer cause the extra frame loss seen with arithmetic dither; user accepted lookup as effectively free relative to bilinear in tested gameplay. Exact quarter-texel offsets, radar/world point sampling preserved. Full-screen menus still below 30 FPS with either filter. | KEEP lookup; do not return to per-fragment parity arithmetic for the same effect. Do not attribute menu lag to dither without new evidence. [Dither](DITHER_PERFORMANCE.md) |
| G02 — Cross-frame decoded menu tile cache | Oct 16 device report: ordinary menus dropped from 20 to 15 FPS. Cache and tests removed; original renderer restored, independent Dragon preview-root fix retained. Collision thrashing/lookup overhead were hypotheses, not proven cause. Rollback returned menus to 20 FPS. | REJECTED; do not reintroduce the same cache design. Require new evidence and a bounded, materially different design. [Menu](MENU_TILE_DECODE_PERFORMANCE.md) |
| G03 — Cached CPU menu staging, bulk copy to uncached GXM memory | Original menu decode ~30.68 ms backing / 4.70 ms text, render 47.34 ms after cache rollback. Scratch 315,392 bytes, separate transfer counter; no pixel/cadence changes. Build passed at b6ccf07; isolated staging-only gain not established. | PENDING as isolated claim; retain staging for accepted later row raster. Do not assume direct per-pixel uncached writes are faster. [Menu](MENU_TILE_DECODE_PERFORMANCE.md) |
| G04 — MenuRowRaster: expand CRAM once, metadata once per up-to-8-pixel run | Ordinary menus backing ~30.6 to 10.91–11.05 ms, text ~4.2 to 0.709 ms, renderer ~48.8 to 25.17–25.56 ms across historical captures. Native RGB555/window/priority and animation unchanged. Map still 20 FPS at this checkpoint. | KEEP; large observed gain, not matched A/B. Prefer exact run-oriented CPU decoding over repeated tile metadata or a costly cross-frame cache. [Menu](MENU_TILE_DECODE_PERFORMANCE.md) |
| G05 — Map NBG2 mixer: 1 KiB channel LUT and hidden 8-dot run rejection | User confirms Map scrolling now 30 FPS; page transitions still dip. Ordinary menu samples ~26.7–26.9 ms; one non-startup 35.461 ms outlier, not proof of I/O cause. Exact color ratio and windows preserved. | KEEP steady-state; investigate transitions separately. UI-only ScenePerf sampling is diagnostic, not a speed fix. [Menu](MENU_TILE_DECODE_PERFORMANCE.md) |

## 2. Geometry, lighting and combat CPU work

| ID / experiment | Evidence and graphics result | Disposition / rule for future work |
| --- | --- | --- |
| G06 — Remove unused lighting vertex write | Oct combat audit: removed one 16-byte write per synchronized vertex; no content reader found, allocation/readiness retained. No matched device attribution; old logs lack position-sync metrics. | PENDING isolated gain. Keep source audit fence; only remove proven unused streams. [Combat](COMBAT_PERFORMANCE.md) |
| G07 — Isolated render-bridge compiler optimization | -O2 -fwrapv -fno-strict-aliasing -fno-fast-math -ffp-contract=off, no global assert or simulation changes. Historical optimizedBridge=1 Queen 8/9 median ~29.31/29.47 ms, late intervals 109/1920 and 165/2640; urchins 26.95 ms, 1/2520 late. Better pacing than earlier unequal workloads; not proof of isolated benefit. | PARTIAL; no repeat of blanket optimization/fast-math as a supposed proven fix. [Combat](COMBAT_PERFORMANCE.md) |
| G08 — Shared dynamic position-index reuse within one model submission | Reuses XYZ only for earlier same-position vertices under same current matrix/projection/billboard basis; face colors/normals/materials separate. Host parity passed; no cross-actor or frame sharing. | PENDING isolated timing. Retain proven identity and fallback. [Oct 23](COMBAT_PERF_2026_10_23.md) |
| G09 — Single immutable cinematic model adaptation | Registration and first draw previously adapted same model twice. Share snapshot ownership with generation/address retirement. User accepted cinematic hitch correction, not proof all startup work gone. | KEEP scoped visual/transition result; avoid duplicate inventory/draw snapshots. [Oct 23](COMBAT_PERF_2026_10_23.md) |
| G10 — Skip base texture/Gouraud stream sync when subdivision definitely selected; reserve geometry capacity | At 4b1f473 Patergo median 28.248 ms, Gelata 28.188 ms; late intervals 55/960 and 11/1200. Legacy writes zero in sampled combat; position sync 0.562/0.506 ms. First entry reuseGeom=1, allocation counters zero; cold render still 70.148 ms. Reserve existing 2730-quad ceiling (extra 919,336 payload bytes), moving allocation to first preparation rather than eliminating it. | PARTIAL; no visual shortcuts, retain fallback and diagnostic mode catch-up. No claim all combat/cold entry solved. [Oct 23](COMBAT_PERF_2026_10_23.md) |
| G11 — Remove duplicate live CPU lighting vertex vector | Source aliases existing transformed position/color vector; separate lighting state and normals retained. Host production extraction parity; fresh device isolation not recorded in cited note. | PENDING isolated timing; do not duplicate identical arrays without a consumer. [Oct 23](COMBAT_PERF_2026_10_23.md) |
| G12 — Gouraud midpoint/subdivision and light-state optimization | Earlier project observation: exact 3x3 midpoint replacement of repeated bilinear evaluations restored 30 FPS in tested mode 6; static light-refresh and texture orientation regressions were corrected. Not a matched modern full-res boss baseline; historical commit/log attribution still to backfill. | KEEP exact 3x3 grid; do not reduce shading fidelity or repeat the old evaluation loop. Verify contemporary geometry workloads separately. |

Historical October combat context: Queen render medians ~29.9 ms with frequent 3-vblank misses; Patergo remained particularly heavy, while ordinary encounters often held 29.5–29.97 FPS. Those configurations differ from current A5/fullres effects. Do not apply old scene costs to the present Gigralyph encounter.

## 3. VDP2 background and cloud optimization

| ID / experiment | Evidence and graphics result | Disposition / rule for future work |
| --- | --- | --- |
| G13 — Decoded RBG page repeated pattern-name memoization | Cold battle RBG preparation ~56–60 ms before, ~21–25 ms in later historical capture. Exact pattern-name equality includes flip/palette; dependencies gathered before reuse. Cold total still ~60–65 ms; first scene ~120.65 ms with geometry allocation. | PARTIAL; cold-entry improvement, not steady-state boss fix. [Oct 23](COMBAT_PERF_2026_10_23.md) |
| G14 — Independent high-res RGBA presentation shader for clouds | Cloud baseline render ~47–50 ms, completion wait ~36–38 ms vs non-cloud 18–24 / 11–13 ms. Subsequent run cloud 20 FPS, ~45 ms / 32–34 ms. Name-entry layout selector collision corrected (cloud mode 8, frontend 0/1/2). | PARTIAL; keep frontend dispatch correctness; isolate shader vs correctness effects. [Cloud](CLOUD_PERFORMANCE.md) |
| G15 — Packed aligned line longword fetch | Single packed RGBA read instead of two BE16 helpers; particle fade recovered in subsequent run, cloud still 20 FPS, render ~39–41 ms / wait ~28–30 ms. | PARTIAL; fewer reads with measured lower sampled time, not deadline acceptance. [Cloud](CLOUD_PERFORMANCE.md) |
| G16 — Isolate native cloud resolve from frontend shader | User reported no meaningful gain from program isolation. Same native decoder and blending. | REJECTED as a cloud speed solution by itself; do not equate smaller shader with guaranteed improvement. Distinct Gigralyph shader regression warrants its own experiment. [Cloud](CLOUD_PERFORMANCE.md) |
| G17 — CPU predecode cloud line X/Y/zoom into 256x2 RG32F | 4 KiB row texture; exact native line values; device remained 20 FPS but sampled render ~32.55–34.08 ms / wait ~19.9–24.1 ms. | PARTIAL; useful work reduction, deadline headroom insufficient. [Cloud](CLOUD_PERFORMANCE.md) |
| G18 — Conservative rectangular native window clip | Tested cloud bounds were full raster (0,0,351,223), excluded no work, render ~32.81–34.20 ms. | REJECTED for that scene; revisit only if real window excludes enough pixels. Exact pixel test and unsupported fallback retained. [Cloud](CLOUD_PERFORMANCE.md) |
| G19 — Binary remainder in shader, aligned packed-word path | Binary-wrap samples 31.313–32.745 ms; aligned-word samples 29.678–31.204 ms. Exhaustive host word/bit tests; no effect reduction. Later rawTexel binary row addressing documented device-pending. | PARTIAL; measured sample improvements, not proven run-wide 30 FPS. Do not repeat generic signed fmod or halfword reads when exact aligned addressing applies. [Cloud](CLOUD_PERFORMANCE.md) |

## 4. Field LOD and geometry residency

| ID / experiment | Evidence and graphics result | Disposition / rule for future work |
| --- | --- | --- |
| G20 — 1A visible placement/LOD classifier | Nov 26: 7,320 builds, 627 rebuilds, 151 LOD-change frames, 560 entry/exit frames. 724/1,257 logged three-vblank misses on retained-prefix frames. No same-offset resource/surviving-transform/order changes observed. | DIAGNOSTIC. LOD rebuilds are not the whole bottleneck; do not assume Valley and Garil have identical workloads. [Field](FIELD_GEOMETRY_CACHE.md) |
| G21 — 1B prepared placement vertex cache | 21,611 hits / 240 misses (98.90%), 1,915,404 reused expanded vertices, ~402.2 KiB peak, zero evictions in 3,120-build capture; weighted rebuilt time 6.882 vs 8.644 ms in unmatched 1A. User confirmed no visual regression, but field FPS still not solved. | PARTIAL; preserve exact generation/variant/matrix key and 4 MiB/512-entry bounds. High hit rate is not a frame-rate result. [Field](FIELD_GEOMETRY_CACHE.md) |
| G22 — 1C static subdivision slots / UV templates / topology retention | Exact corner bits and physical slot identity; 64 UV templates keyed by decoded dimensions and flip; dynamic overwrite invalidation. User reported no FPS improvement at the subsequent 1C checkpoint (prior conversation); exact matched timings not backfilled. | PARTIAL / no isolated FPS win established. Avoid duplicating expanded grids for each variant without measuring copy vs arithmetic. [Field](FIELD_GEOMETRY_CACHE.md) |
| G23 — Clean field texture invalidation decoupling | 1C log 2,698 of 2,751 texture-upload calls uploaded nothing. Deferred redundant prepare only for clean resident FULL field, real generation changes still refresh. Source and host checks in field doc; later isolated performance attribution not recorded there. | PENDING isolated effect; do not use global CRAM/VDP1 invalidation to force geometry rebuild where no active dependency changes. [Field](FIELD_GEOMETRY_CACHE.md) |
| G24 — 1D resident geometry / split subdivision / transient corner reuse | Source audit establishes identity, mutation, arena and retirement requirements. Current hardware build includes resident geometry, split streams and transient-corner preparation; user reports Valley steady 30 and Garil improved after caching, but exact per-checkpoint gains and fallback counts not fully backfilled here. | PARTIAL; audit actual flags and resource lifetime, not assume GPU buffers imply retained contents. Do not remove finish/ownership protocol without proven asynchronous retirement. [Residency audit](NEPTUNE_1D0_AUDIT.md) |

## 5. Current priority: Gigralyph / RBG0 line color

### Baseline and candidate matrix

All values are median sampled renderer wall times in ms, from the documented boss spans. Earlier mode assignment uses last logged transition marker, not exact same-frame data. Runs differ in phase duration and workload; do not claim controlled A/B.

| Metric | E.3K baseline (3de5898) | P1.1 (9d1c8cb) | P1.1A–C (4f7cafd, map ON) |
| --- | ---: | ---: | --- |
| Boss samples | 188 | 184 | 190 |
| Overall renderer | 33.20 | 35.58 | 30.00 |
| Samples >33.33 ms | 91/188 (48.4%) | 141/184 (76.6%) | 14/190 (7.4%) |
| Row mode renderer | 31.91 | 36.09 | 31.48 |
| Row mode GXM finish | 18.98 | 23.58 | 18.91 |
| Row mode CPU prep | 10.38 | 10.21 | 10.22 |
| Per-dot renderer (lookup -> map) | 37.48 | 34.86 | 26.85 |
| Per-dot GXM finish | 24.38 | 17.89 | 12.19 |
| Per-dot CPU prep | 10.10 | 14.91 | 12.28 |
| Per-dot samples over deadline | 100% | 68.2% | 0% |
| Row samples over deadline | 19.2% | 81.4% | 12.1% |
| Graphics parity | gradient/beams/WEAK correct | 7/9 checklist passed; both failures performance | OFF visual checklist PASS; ON full checklist not repeated |
| Sustained 30 FPS | FAIL | FAIL | FAIL / partial improvement |

Evidence: [first E022 acceptance](E022_HARDWARE_ACCEPTANCE_2026_12_09.md), [P1.1](GIGRALYPH_NATIVE_LINE_COLOR_PERF.md), [P1.1A–C](GIGRALYPH_NATIVE_LINE_COLOR_PERF_P11ABC.md). P1.1 log lagi(20261209-215647).log and Video Project 9(1).mp4; original Saturn reference Recording 2026-12-03 173053 (1).mp4. Raw captures are not committed. E022 in the earlier run: median renderer 18.34 ms / finish 5.23 ms / prep 9.60 ms / geometry 3.61 ms, versus boss 33.20 / 20.42 / 10.29 / 3.61 ms (prior log analysis). E022 holds ~30 FPS despite its independent missing dragon/plant defects.

| ID / experiment | Evidence and graphics result | Disposition / rule for future work |
| --- | --- | --- |
| G25 — Exact coefficient-selected line color: rows / affine lookup | Restores original arena gradient/horizon including rotation. Baseline row path faster than per-dot lookup (31.91 vs 37.48 ms median). Horizontal coefficients cannot be represented by a row color alone. | KEEP correctness. Never force row mode on nonzero horizontal coefficient or omit the gradient to gain FPS. [Composition](VDP2_SPRITE_COMPOSITION.md) |
| G26 — P1.1 full native-map predecode, shared shader | 352x224 ABGR8888 exact RGB555 map, one rather than two dependent reads; 308 KiB staging + GPU storage each. Host parity >90M native pixels and >6M output comparisons; device visual acceptance passed. Per-dot GXM finish -6.50 ms, CPU prep +4.81 ms, render -2.63 ms; rows worsened +4.18 ms, overall worse. | REJECTED as overall performance acceptance; keep opt-in code/concept, not this shared-shader implementation unchanged. Shader pressure and unmatched workload are hypotheses, not proven causes. [P1.1](GIGRALYPH_NATIVE_LINE_COLOR_PERF.md) |
| G27 — P1.1A split legacy and map fragment programs | Original shader restored byte-identically (f4ea2425...). Dedicated map-only shader selected before uniform reservation; NBG0 disabled admission; exact fallback. 6,266,880 host output comparisons, zero mismatches; actual compiler/SGX still pending. | RETAIN; OFF row performance recovered, ON map timing improved; sustained 30 FPS still pending. Prior cloud isolation failed, so do not assume split shader automatically wins. [P1.1A–C](GIGRALYPH_NATIVE_LINE_COLOR_PERF_P11ABC.md) |
| G28 — P1.1B exact map plan reuse / 8-pixel runs / projected-dot preparation | Exact palette+coefficient plan equality, skip expansion/upload on equality; bounded monotone runs, replace repeated software fma with binary64 calculation rounded to binary32 and conservative disagreement rejection. Host 1,152 maps, 90,832,896 pixels + 7,040,000 projection checks, zero mismatches. Cached staging retained because GXM allocation is uncached. | RETAIN; 30/74 ON samples reused the uploaded map; measured CPU overhead acceptable versus GPU wait reduction. Direct-to-GPU per-pixel fill not tested and not an established improvement. [P1.1A–C](GIGRALYPH_NATIVE_LINE_COLOR_PERF_P11ABC.md) |
| G29 — P1.1C synchronized timing counters | lineMode, lineMapPlan, lineMapExpand, lineMapUpload, lineMapReuse in existing ScenePerf heartbeat. No new serialized wait. | DIAGNOSTIC / device accepted. Use same-frame mode attribution now, not last marker. [P1.1A–C](GIGRALYPH_NATIVE_LINE_COLOR_PERF_P11ABC.md) |

### P1.1A–C hardware evidence (2026-12-10)

Same-frame ScenePerf samples, re-counted from the two user-supplied logs. Both at 4f7cafd; OFF control accidentally omitted native-map flag. These samples are not a controlled identical A/B; finish is CPU wait, not isolated GPU pass time.

| Metric | OFF: rows / lookup | ON: rows / map |
| --- | --- | --- |
| Samples | 124 / 71 | 116 / 74 |
| Median render (ms) | 31.612 / 36.905 | 31.475 / 26.848 |
| Median finish (ms) | 19.352 / 24.152 | 18.913 / 12.193 |
| Median CPU prep (ms) | 10.028 / 10.116 | 10.218 / 12.284 |
| Renderer >33.33 ms | 10 / 69 | 14 / 0 |

OFF: lagi(20261210-180652).log, 79/195 misses. ON: lagi(20261210-213237).log, 14/190 misses, 30/74 map reuse flags (40.5%). Row-mode p90 33.577 ms, map p90 28.990 ms. Row mode median tasks 2.595 ms, so renderer-only 31.475 ms is already too close to deadline. G27/G28/G29: retain; performance improved but sustained 30 FPS not achieved. Do not claim full visual/cinematic acceptance from this run; OFF checklist passed visuals, ON user reports combat faster while moving, slower while charging meters in a quadrant. Correlation with row/lookup mode is plausible, not proven without same-frame camera/quadrant metadata. Row/map scene workloads differ (median sprite bounding-box coverage 25038 vs 141896 pixels); do not assign entire finish difference to one shader.

Separate correctness regression: user explicitly pressed Start during E022 to skip; expected fade-in to Camp, actual black screen with continuing music. Log line 7889: owner held: scene failed or cancelled; reset required. Track skip completion/retirement as independent issue, not a renderer change. Natural completion must remain intact.

### P1.2 next capture (supersedes the original pending P1.1 test)

Prioritize exact scanline-only specialization for current mode 2, with legacy shader fallback and native-map path untouched. First capture same-frame native camera movement/quadrant and mode, final presentation interval, geometry and sprite workload. Keep 960x544, no extra pass or waits. See [P1.2 implementation and acceptance](GIGRALYPH_SCANLINE_COMPOSITOR_P12.md). Do not demote precision or change coordinate/ratio rounding until separate proof. 

| G30 — P1.2A sampled battle camera and coefficient correlation | Existing ScenePerf heartbeat paired with BattleCameraPerf: published frame, fixed-dot word, camera pose validity, camera delta and selected row shader. No extra GPU wait. | PARTIAL diagnostic; mode/selection valid, direct-view pose delta unsuitable. |
| G31 — P1.2B dedicated scanline-only compositor | Existing 256x1 ABGR8888 rows, no new texture/pass; 4,177,920 final-resolution host comparisons and fetch counts passed. Removes irrelevant NBG0/raw/affine logic, keeps FP32. | KEEP; device 10/10 PASS, default ON with legacy OFF control retained. |
| G32 — P1.2C precision audit | IEEE half model: 32,768 bounded ratio cases and 256 metadata byte recoveries exact; blanket half demotion changes 30/544 row coordinates, two byte-to-RGB555 decisions, one final UNORM8 level. | REJECT blanket demotion. Only isolated integer-domain FP16 arithmetic is a future candidate; actual PSP2CGC lowering and device results required. |

### P1.2 hardware acceptance — 2026-12-10, 35cfefd

User checklist 10/10 PASS, stationary and moving combat both 30 FPS, no visual or new audio regression, victory/E021 functional. Remaining observed slowdown during first morph screen-repeating VFX. Capture lagi(20261210-220830).log / Lagi - Lagi(20261210-220842).mp4. Recount uses every complete adjacent ScenePerf/BattleCameraPerf pair, lines 4056–6931, including late battle/result samples: 190 (132 rows, 58 map), superseding earlier narrower 183-sample summary. Zero sampled renderer times >33.333 ms; maximum 29.778 ms. This is not continuous presentation measurement or controlled A/B.

| Metric | Previous ON row / map | P1.2 row / map |
| --- | --- | --- |
| Samples | 116 / 74 | 132 / 58 |
| Median render ms | 31.475 / 26.848 | 25.231 / 26.367 |
| P90 render ms | 33.577 / 28.990 | 27.737 / 28.280 |
| Median finish ms | 18.913 / 12.193 | 12.567 / 12.362 |
| Median CPU prep ms | 10.218 / 12.284 | 10.347 / 12.011 |
| Renderer deadline misses | 14 / 0 | 0 / 0 |

Overall median 25.669 ms. All 132 mode-2 pairs have rowShader=1; all 58 mode-4 pairs rowShader=0. Row median render -19.8%, finish -33.6%, CPU prep essentially unchanged. Keep both accepted paths. G31 promoted to default ON for fresh configurations; existing CMake cache can override, retain explicit ON for tests. Native-map flag remains separately enabled by known-good build configuration. No further FP16 compositor experiments before measuring a need.

G30 limitation: all 190 pairs report directView=1 and presentation pose is identity-like (0,0,0 to 0,0,1); do not infer movement from these pose deltas. Use actual published direct view matrix in future diagnostics. E022 natural completion into Camp observed in latest run; previous Start-skip failure remains independent.

Next: [P1.3 screen-feedback trace and measurement](GIGRALYPH_SCREEN_FEEDBACK_P13.md). G33 diagnostic only; no further shader optimization until effect-specific hardware evidence.

### Historical P1.1 capture instructions (completed)

Build 561e205 or its documentation-only successor with LAGI_RBG_LINE_COLOR_NATIVE_MAP=ON, LAGI_RBG_COEFFICIENT_ROWS=ON, LAGI_GPU_PASS_TIMING=OFF, LAGI_FULLRES=ON, LAGI_E021_ACTIVATE=ON, LAGI_E022_BUILD_SERVICES=ON, LAGI_E022_ACTIVATE=ON; retain other known-good cache settings. Use same pre-Gigralyph save, all boss forms, camera rolls, beams, victory. Check correct gradient, horizon, mesh transparency, Gouraud, health/WEAK and targeting. Compare lineMode 2 and 4 separately; record map stage timings and reuse rates, total renderer, GXM finish, deadline/presentation intervals and FPS. Target typical renderer <=28 ms with sustained 30 FPS. An OFF comparison at same commit uses restored legacy shader. If rows still costly, determine actual remaining pass workload before considering row-only specialization. If plan/expand/upload dominate, optimize the measured stage; do not blindly remove the staging copy. P1.2 remains open.

Unrelated correctness backlog remains separate: Camp exit current 0x58 falls through to next 0x00 (intro), missing borrowed dragon during E022, missing blue/gray plant billboards in E022/Camp. None is fixed by a graphics optimization; do not conflate these with a new rendering regression. E021/E022 progression and save/load passed on hardware.

## 6. Do-not-repeat quick reference

- Arithmetic dither in place of accepted 2x2 lookup; rejected cross-frame menu tile cache; cloud shader isolation alone; cloud clip when full raster is covered; forced row color for horizontal coefficient selection; shared P1.1 map branch that slowed rows; assuming static field cache hit rate means deadlines are solved.
- Do not re-propose lower output resolution, fewer Gouraud vertices, altered blend/mesh behavior, omitted effects or simulation changes as equivalent optimizations. These are separate quality choices, not accepted performance wins.
- Do not globally disable cache invalidation, change resource lifetime or remove GPU completion synchronization to save time without a proved replacement contract.
- Do not re-run historical work unchanged merely because an old result is not in the latest chat. A repeat is justified when the workload, architecture or hypothesis materially changes; name the old ID and what is different.

## 7. Append template (one entry per independent experiment)

    ID / date:
    Status: KEEP / PARTIAL / REJECTED / PENDING / DIAGNOSTIC
    Hypothesis and prior IDs reviewed:
    Branch, baseline SHA, candidate SHA, flags and hardware:
    Source files / technical doc / test commands:
    Scene/save/phase/camera; capture filenames and sample boundaries:
    Graphics/gameplay/audio before and after (including pre-existing defects):
    Host parity / compile-link / device visuals / device performance:
    Timing and deadline counts before/after; sample sizes and attribution limits:
    Disposition, rollback or retained fallback, retest condition:
    Next action:

Update the index and benchmark table at each device report, including negative results. If an optimization has no demonstrated gain, record that explicitly even when its host tests pass. Preserve previous results and link superseding entries. Where historical evidence is missing, use unknown/pending rather than invent a timing or commit. Documentation-only commits do not need hardware recompilation.

### P1.3 measured screen-feedback checkpoint

G33 — retained replay diagnostics device-validated at 1ae6072: 198/201 replay intervals >2 vblanks vs 169/9878 ordinary, despite 22.977 ms median replay render. KEEP diagnostics opt-in. Receipt wait serializes next authored update; residual ~10.2 ms on 34 consecutive detailed replay frames. See [P1.3](GIGRALYPH_SCREEN_FEEDBACK_P13.md). G34 — exact handoff stage trace: pending hardware, no early receipt or change to frame pacing.

G35 — P1.3C.2 conditional scratch clear elision: opt-in, first allocation and other paths retain existing clear. Source-level full overwrite rationale, no ownership change, actual SGX parity/performance pending. Do not claim hardware acceptance or actual bandwidth from logical byte count.

G35 hardware result: visually PASS (7/7 checklist), 200/201 clear elisions, no net cadence gain (198/201 late both runs). Keep OFF by default; no claim of measured bandwidth. G36 — P1.3C.3A partition of ~9.856 ms post-task prep; BattleVfxPrep bounded alongside existing producer trace; pending hardware. Battle positioning investigation separate.

B1.1 — opt-in battle motion trace added for progressive positioning jumps (independent of compositor optimizations). Raw actor/engine/center, native movement and camera words, bounded peak deltas, publication IDs. See [B1.1](BATTLE_POSITION_TRACE_B11.md). Hardware pending; no positional correction.

G37 — P1.3C.3B.1 opt-in VDP2 producer staging timers: 7.640 ms staging and 2.123 ms scene bridge from prior capture; isolate copies and 129-block generation scan before optimization. No snapshot or synchronization changes. B1.2A — actual native dragon draw matrix round-trip diagnostics (independent opt-in); see [battle position trace](BATTLE_POSITION_TRACE_B11.md). Both pending hardware.

B1.2B — exact affine inverse opt-in (default OFF). Host ASan/UBSan replay 449 actual matrix triples, corrected maximum 0.726028 raw vs 5474.888596, max basis 0.750793. Native draw math unchanged, directional light transpose preserved by covector identity. Actual Vita visuals/performance pending; see B1.1 doc.

G38 — exact NEON VDP2 comparison opt-in (default OFF), baseline scan 6.272 ms for 129 blocks/median 3 changed. Portable host parity (65,536 mutations, 20,000 random ranges, 240 snapshot iterations) PASS ASan/UBSan, exact source ARMv7-A NEON cross-compile PASS, actual ARM execution and Vita performance pending. No buffer ownership/generation changes. See P1.3 documentation. Native inverse and comparator independent for A/B.

B1.4 — KEEP exact native view inverse. Hardware 6eb039b: positioning visually correct per user, tested field/lighting/reticles PASS, sampled translation error below one raw word (prior max 5474.889; latest reported 0.785). 12/12 executed checks PASS, E021/E022 and Camp not tested. Promote default ON, legacy OFF switch retained; no new math or runtime changes. See [B1.4](BATTLE_POSITION_TRACE_B11.md).

G38 hardware acceptance — KEEP optional NEON comparator: 6eb039b device marker arm-neon, 19 steady retained samples scan 6.272→4.539 ms (27.6% lower), post-task 9.859→7.932 ms, median changed blocks 3/129; visual PASS in tested battle/field; no measured retained cadence gain. Distinct runs with inverse also enabled, not controlled A/B. Default remains OFF; test ON. Next: audit write provenance, do not bypass comparisons yet.

G39 — P1.3C.3B.3B DIAGNOSTIC design audit: [VDP2 write boundaries](VDP2_DIRTY_WRITE_AUDIT.md), concrete bypasses confirmed, generated/indirect coverage incomplete. Next 3C full-scan candidate verification only; no performance claim or comparison bypass. Preserve timing and ownership.

G40 — 3C candidate dirty tracking instrumentation, default OFF; full scan truth remains. No performance claim; exact host fixture PASS ASan/UBSan with audit OFF and ON, native build and hardware validation pending. See [audit](VDP2_DIRTY_WRITE_AUDIT.md).

G40 hardware / 3C.1 — a838065 visual 8/8 PASS, cinematic/Camp N/T; 1424 uncovered of 43175 changes through 15960 stages, all CRAM block 128. First miss during normal BTL_A5 subbattle entry; direct 96-byte palette animation writer instrumented. User reports sporadic combat/cinematic drops; causality not established. Full scan retained; revalidate after hot-path optimization.

G41 — 3C.2 replace per-byte VRAM audit pointer intersections with inline scalar block marking (one/two bits). Preserve bulk range handling and full comparator. Hardware performance unknown; do not claim cadence recovery until measured.
Host scalar differential fixture exact blobs verified; ASan/UBSan PASS audit OFF/ON. Native build and hardware pending.

G41 hardware: 8016ee6, 15120 full-scan stages, 41292 actual changes, zero uncovered. User reports stable normal combat 30 FPS and resolved sporadic drops; morph ~20 FPS. E022/Camp N/T. G42 — opt-in scoped incremental comparison, verification ON default and full snapshot copies retained. Periodic full reference check/latch in performance experiment only; measure actually skipped blocks and retained timing. No measured speedup yet. See VDP2_DIRTY_WRITE_AUDIT.md for scope and risks.
G42 host incremental stage model PASS ASan/UBSan audit OFF and ON, exact source blobs checked. Native integration and timing remain unvalidated.

R1.A/B — defer P1.3C.4 by user request; one-shot opt-in GXM in-place retained RGBA/depth probe on private offscreen surfaces. Full replay remains gameplay reference. Native build and hardware results pending; no performance claim. See [retained color probe](VDP1_RETAINED_COLOR_PROBE.md).
R1.A/B host pixel oracle fixture PASS with ASan/UBSan, exact repository blobs verified. Native build and hardware probe outstanding.

R1.A/B hardware PASS: all four 522240-pixel phases exact RGBA, independent depth proven. R1.C/D — optional scene-independent direct retained-bank transaction, no scratch clear/replay/descriptor exchange; receipt and GPU retirement preserved. Native build and morph benchmark pending. Phase 4 remains deferred.
R1 reusable native retention owner registration: scene-independent service and renderer; only existing authored growth producer activated. Future evolution adapters reuse service, not renderer patches.
R1.C/D host history and publication fixtures PASS ASan/UBSan, all seven source hashes matched, including 65536 raw flag combinations. Native build and R1.E hardware acceptance pending.

P1.3C.4 — snapshot copy debt per physical background buffer and independent pre-DMA text stage/publish debt. Opt-in, verified scope only, exact reference verification with repair before publication. Direct retention and receipts unchanged. Native hardware validation pending. See VDP2_INCREMENTAL_SNAPSHOT_COPY.md.
P1.3C.4 host copy fixture PASS ASan/UBSan for audit/snapshot 0/0, 1/0, 1/1; exact three Git blobs verified. cd3088d measured baseline 24.892 FPS (119/201 on time), median background/text VRAM copies 1.247/1.991 ms. Verification hardware run first; performance run with VERIFY OFF only after correctness acceptance.

## P1.3C.5 — Hardware acceptance (2026-12-12)

KEEP scoped incremental VDP2 comparison/snapshot copying and direct VDP1 retention. Device baseline a63863c, Build A (VERIFY=ON) and Build B (VERIFY=OFF), all other requested options identical. User hardware report: Build B 14/14 executed checks PASS (startup, title/menu, save/load, field/flight, regular battle palette animation, combat cadence, dragon positioning, Gigralyph gradient/transparency, battle UI/text, direct morph fidelity, improved morph cadence, sustained 30 FPS morph, ability display, victory). E021/E022 natural completion and Camp N/T. Separate gameplay runs, not controlled identical input. No global write-coverage claim.

| Retained interval measurement | A | B |
|---|---:|---:|
| Intervals | 201 | 201 |
| Late | 198 | 2 |
| Total interval us | 13296599 | 6740063 |
| Effective FPS | 15.1166 | 29.8217 |
| Total render us | 4449164 | 4260605 |
| Clear skips / replay submits | 201 / 0 | 201 / 0 |

Ordinary (nonretained, nonreplay, nondirect) windows: A 10478 intervals / 393993623 us / 2608 late; B 9158 / 306306003 us / 10 late. Effective FPS 26.59 / 29.90 respectively. Source: Build_A_lagi(1).log lines 9872–9979 and Build_B_lagi(1).log 7178–7292 for retained windows; all BattleVfxWindow records for ordinary intervals. Rate = sum(intervals)*1e6/sum(intervalTotalUs), not mean instantaneous FPS. Prior production references: 12cc634 replay 21.826 FPS; cd3088d direct 24.892 FPS; B 29.822 FPS (~19.8% above cd3088d). A is an intentionally expensive diagnostic control, not a production baseline. Both startup probes PASS all four 522240-pixel phases, zero mismatches, directEligible=1.

A stage 15120: 1950480 compared blocks, 10702 scoped stages/full stages, 40992 actual changed, 0 uncovered, bg mismatch 0. B stage 13680: 591204 compared, 1173516 skipped; 9316 partial of 9395 scoped stages, 79 scoped full, 36773 observed changed, 0 observed uncovered, no latch. B partial scans cannot see all untracked writes. Verification mode remains available; periodic reference scans cannot detect a transient write that reverted between scans. Preserve scope admission and fallback, no expansion beyond reviewed battle producers.

Next: promote validated feature switches while retaining diagnostic/reference options, startup probe gate, scope boundaries and periodic full scans; explicitly retain the test flags for the next hardware run. Integration acceptance requires E021/E022/Camp and retained history lifecycle; future evolution owners require authored integration, not scene-specific renderer patches. See VDP1_RETAINED_COLOR_PROBE.md and VDP2_INCREMENTAL_SNAPSHOT_COPY.md.

## P1.3D — Hardware integration acceptance (2026-12-12)

Device HEAD b1087b3, log lagi(20261212-214819).log and capture Lagi - Lagi(20261212-214829).mp4. User reports 30 PASS, battle UI/text N/T, world-map interaction N/T; Camp exit was attempted and is a known progression FAIL (despite N/T checkbox). E021 and E022 complete naturally, Camp loads, no retained-image contamination; keep P1 performance configuration. This closes the tested performance/cinematic integration gate, not the entire game progression or renderer correctness backlog.

| Measured path | Intervals | Late | Interval total us | Effective FPS |
|---|---:|---:|---:|---:|
| Ordinary battle | 9218 | 11 | 308324687 | 29.897 |
| Direct retained morph | 201 | 2 | 6740058 | 29.822 |

Direct morph: 201 clear skips, zero replay submits; 4364635 us summed renderer time. Four startup probe phases exact, directEligible=1. Battle owner epoch 1 at publication 7758 (5791), epoch 0 at 17197 (9039). E021 retires (10265), E022 admitted (10268), retires (10781), authored flags commit and Camp status 58 (10786). No progression fix implied. At line 18025 Camp status 58 requests status 00; EVT000_1.CPK opens at 18033; repeated status 00 -> 00 and same movie reopen at 18105/18113 and 18163/18171. Trace native Camp exit and saved destination/story routing, not movie skip or renderer.

New audit evidence: 61 uncovered dirty-block changes accumulated during Camp/menu activity on full-scan stages (first 28 at line 10930); final reported stage 29400 scope=0, compared=129, full=1, latched=0, 9360 partial of 9439 reviewed scoped stages, 1178977 skipped comparisons. Reviewed partial stage counts stop increasing after battle. The full reference path detects those changes outside the admitted scopes; text missed=0, no reported mismatch with VERIFY=OFF (not continuous proof). Do not admit Camp/menu into incremental comparison/copy until its writers have been separately audited.

### Newly reported presentation defects — separate from retained-frame growth morph

Capture ~1:07–1:52: interactive dragon type menu diamond moves but its locus is displaced relative to the circular preview selector; morphing between Agility, Attack, Spiritual and Normal reveals visible gaps/displaced components. User also reports floating Hopper head flaps and Gelata Urchin spines; not independently captured in this video. Menu OSD often shows 20 FPS, distinct from the validated battle growth effect. Treat these as general coordinate/transform parity investigations, not proof of a shared cause or a new P1 regression.

Source review: CMakeLists.txt menu_dragonMorph.cpp adapter wraps preview draw in begin_view_relative_submission_scope(true); Neptune uses centered 352x224 VDP1 coordinates and separate nativeCanvas/aspect conversion, and appendSceneModel applies per-submission local-coordinate projection offset. Billboard branch rebuilds a camera-facing basis and keeps matrix translation rather than applying the ordinary full affine basis. These are trace candidates, not established defects. Compare authored selector center/cursor commands and VDP2 backing in a common canvas; separately compare parent/child local pose, native accumulated matrix, bridge view removal, final projected joint/quad coordinates, animated scale, billboard path and dynamic/cached vertex parity. A single global display aspect adjustment cannot explain gaps between coincident points transformed identically. Do not apply per-enemy offsets or a global aspect change without evidence.

Proposed next atomic work: E.4.1 trace and correct Camp exit successor from authored state; separate menu coordinate parity checkpoint; separate model/attachment transform parity checkpoint using Normal as control and other forms plus enemy attachments as regression cases. Preserve hardware-validated combat cadence and retained history. No functional code changed here.

## G.43/G.44 — E.4.1C capture review (2026-12-12)

Hardware capture at tested 700dd80 (521.8 s), log lagi(20261212-222342).log. Camp return and WORLD re-entry accepted separately in WORLD_MAP_HANDOFF.md. Representative frames reviewed: 0:24–0:48 morph menu (Agility/Spiritual and displaced diamond); 1:24–2:12 flight (non-Normal shape with component displacement); 3:00–3:12 enemy encounter; 5:36–6:00 mixed Urchin formation and projecting appendages; 6:24–6:48 diagnostic/textureless and textured geometry; 7:12–8:12 Agility/Spiritual/Attack/Defense preview, including per-quad debug coloring. The detached appearance persists in geometric diagnostic views and outside the menu, so do not treat it as a material/filter/compositor issue or a menu-only model issue. User identifies Gelata/Magnata Urchins; individual model IDs and intended joint positions still require native-data or Saturn reference verification. OSD commonly reports 30 in Urchin battle and about 20–24 in preview, not a timed benchmark.

G.43 source trace (supplied Azel-master.zip, existing Lagi bridge at 700dd80): menu_dragonMorph.cpp sets native VDP1 local origin (120,112), calls setupVdp1LocalCoordinatesAndClipping and restores saved state on teardown. menu_dragon.cpp drawCursorSprite emits normal command with local XA=dirX*0x58/0x800-8, YA=dirY*0x50/0x800-5, size 16x10. Neutral diamond center is local (0,0), expected absolute (120,112). Lagi capture_azel_vdp1_frontend_commands starts after six setup commands and copies raw XY; Neptune drawPublishedVdp1Ui assumes (176,112) center, so neutral diamond center maps to (176,112). Difference is +56 native X pixels, about +115.4 output pixels in a 544-high centered 4:3 canvas. Implement normalization at the correct command/list origin boundary, verify lifetime/order and existing producer coordinates before applying broadly; preserve size, local displacement, radar/edge policies, clipping and model projection. No arbitrary offset by texture identity.

G.44 source trace: dragonMorphing.cpp morphDragonProcessNode writes local vertex array, radius and polygon extra data in place, sets m_vertexBuffersDirty, and morphDragon separately updates bone translations and hotpoints. Both body and shadow hierarchies mutate. Lagi record_submission caches adapted immutable model data by pointer; cache hit does not inspect that mutation boundary. Existing retire_native_model invalidates lookup without modifying in-flight immutable snapshots. This is a concrete producer/cache contract gap and a plausible cause of mismatched joint geometry; host test must prove changed geometry gets a new generation, old publications survive, unchanged models remain cached, both body/shadow update, no stale fallback on adaptation failure. Prefer explicit producer invalidation at the completed mutation boundary rather than trusting a desktop-only dirty flag or invalidating all animated objects every frame. Check other mutators and menu teardown/field reuse. Also audit the upstream single-normal morph expression (semicolon after first weighted term) separately; a normal error does not explain displaced vertices.

Urchin source in supplied archive uses native hierarchy/animation draw callback (urchin.cpp Urchin_draw), not the interactive dragon vertex morph routine. Thus a dragon cache fix alone is not evidence of an Urchin fix. After mutation correctness, compare native local poses, accumulated matrices, captured world transforms and projected vertices for representative appendages; include billboard flag and inherited scale only if the affected submissions actually use that branch. Compare parent and child attachment coordinates in the same native frame. Keep original and adjusted model transforms independently observable. No global aspect correction or per-enemy workaround. No functional changes in this review.

### G.43B / G.44A — Implemented, host validated; device gate (2026-12-12)

- 06c0489: VDP1 frontend command capture normalizes emitted positions against the native shared logical origin, using the same capture_local_coordinates service as model submissions. Delta=(originX-176, originY-112); ordinary centered coordinates are exactly unchanged. Positions only (normal A, scaled A/C for two-corner mode, quad A-D, line A/B); texture size, zoom dimensions and control records are retained. Explicit left-edge origin is translated with its position. No global projection or filtering change. The native list's origin setup precedes the transient tail; this is the current shared-origin producer contract, not a full VDP1 command-chain interpreter. Deliberately retain established logical Y=112 rather than introduce a global one-pixel change from the initial raw setup Y=111. New [VDP1LocalOrigin] log on logical origin changes, expected 120,112 / -56,0 on morph entry and 176,112 / 0,0 on exit. No inline origin/clip or new zoom-mode support claimed.
- c4c7f3d: guarded generated-source adapter calls existing retire_native_model only after native model node mutation. Both body and shadow traversals and initial/field reuse of the canonical dragon go through that producer. Retirement removes the cache lookup, not the native object or the old immutable published snapshot. Next submission adapts current data and gets a new generation; adaptation failure cannot reuse the retired entry. Static/environment registered geometry is not invalidated globally.
- bd8ff6f: source confirms the interactive morph update invokes morphDragon each frame even with stationary cursor. Compare radius, stored vertex coordinates, stored polygon normal/color values at the original write sites; invalidate only if the final stored values actually change. Preserve original blend arithmetic, native dirty bit, pose/palette/hotpoint updates and scheduling. No cursor identity shortcut, second full geometry scan or repeated idle mesh rebuild. Source anchor counts fail at configure time if upstream changes. Existing single-normal expression and native untested count-8 assertion left unchanged; no new color-path correctness claim.

Host evidence: CMake 3.31.6 generated the actual adapted native blend/node/traversal body from the supplied Azel-master.zip, using the checked-in fixture generator. GCC 14.2 C++20 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie: origin test PASS; initial mutation hook PASS; refined native mutation test PASS with -Wno-unused-value for the pre-existing single-normal expression. Verified committed blobs equal locally tested fixture/adapter blobs. Refined test runs actual integer blend code with portable stand-ins for native model storage and radius fixed-point math; tests changed body/child/shadow, unchanged stationary updates, normal-only/vertex-only/radius-only changes, failed adaptation, immutable old generation and unrelated model reuse. Not a full Azel/Vita link, hardware render or count-8 color-path test.

Device gate: keep P1.3D validated flags and E021/E022 activation. Compare diamond center and movement against ring/preview at neutral and all morph directions; ensure normal menu/save/title UI unaffected and no coordinate origin leaks when closing the morph menu. Inspect connected geometry in Normal, Attack, Defense, Agility, Spiritual and mixed states, repeat while stationary, exit menu to Camp/flight/battle and reload a save. Capture Gelata/Magnata Urchin and Hopper attachment examples again; do not assume these unrelated animation producers are fixed by the dragon mutator. Verify sustained 30 FPS in ordinary combat and retained-image growth; separately report interactive menu cadence. Preserve Camp->WORLD routing and tested destination selection. G.44B hierarchy/attachment parity remains pending this evidence; do not force a global scale change. Caravan remains deferred.

### G.43B / G.44A.1 — Device acceptance and G.44B isolation (2026-12-12)

Tested 4a78ad8; user reports 30 PASS, 2 FAIL, 2 N/T. All selector directions and all dragon geometry configurations, including mixed forms, stationary preview, shadow, flight, combat, save/load, are accepted. General UI/field/Camp/WORLD regressions PASS. Gelata and Magnata Urchin spines **and other articulated body parts** remain displaced; Hopper attachment and retained-image growth cadence N/T. Normal combat 30 FPS; stationary morph menu 20 FPS, active morph 15–18 FPS (user OSD). Do not roll back mutable geometry coherency or the native logical origin correction to address remaining enemies.

Evidence: lagi(20261213-011055).log startup probe 17–23 PASS. Eleven entries into native origin 120,112 (-56,0) and eleven restores to 176,112 (0,0), first pair 559/1323, final pair 17812/19938. Camp exit 8157–8167 still resolves 58 -> 4F and WORLD mode 6. Native battle BTL_A3 overlay 0 sub 4 at 11494. Capture Lagi - Lagi(20261213-011059).mp4 (177.94s): sampled every 6s; first enemy close-up 0–36s, second 48–84s, third 96–132s, further close-up 138–174s. Displacement/segmentation apparent across textured, wireframe, per-quad color and flat geometry modes; no matching Saturn capture or numeric per-joint parity yet. User identifies Gelata/Magnata; do not assign identities to individual sampled frames without data binding.

G.44B source audit: supplied Azel Urchin_init uses config hierarchy/static pose/hotpoint offsets and native init3DModelRawData, then updateUrchinAnimationSequence/initAnimation/stepAnimation. Urchin_draw pushes current matrix, translates by actor m8, rotates by m38_rotationCurrent, invokes model m18_drawFunction and restores matrix. It does not call dragonMorphProcessNode. mainMenuDebugTasks.cpp initModelDrawFunction selects different native traversal functions from model flags, hotpoint storage, color animation and animation scale flag 0x20. Mode 4/8 traversals translate/rotate ZYX, scale local matrix columns then recurse; mode 6/10 are unscaled paths. Exact callback for the affected live actor, local pose and submitted matrices not established in this log. Do not assume billboard, scale or cache as sole cause. Next trace actual hierarchy/pose/animation offsets from BTL_A3 sub4 and bundle; identify active draw callback, animation mode/flags, track values and bone index traversal. Compare accumulated 16.16 matrix and local model joint/vertex positions to original native operation, then bridge view removal and Neptune world->view reconstruction, including optimized position sync versus reference. Bounded logging per selected actor/animation sample only; preserve normal combat. If native poses already disagree, correct shared animation/hierarchy operation upstream adapter; if native poses agree and render differs, correct shared bridge/render path. Hopper separately as regression.

G.45 performance baseline: 131 sampled [ScenePerf] lines menuId=1 uiOnly=0 (not a continuous presentation benchmark). Median render 23991us, build 5164us, compose 9112us, tasks 1922us, menuBackingDecode 5912us, menuTextDecode 758us, menuTransfer 2187us. Worst sampled render 48527us at 15056, build 25724us, append 19259us (material 17732us, FieldStream at 15055, modelMiss=64 matMiss=64, refreshed=80, reuseGeom=1), tasks 13399us; menu backing still 5922us. This indicates both recurring menu backing/transfer overhead and expensive active material/geometry publication bursts; no causal assertion that all costs are additive or a regression quantified against previous build. Prioritize correct enemy articulation; then profile stationary vs active with explicit mutation/material/texture generation counters, reuse immutable geometry when unchanged, and audit menu backing dirty dependencies. Never restore stale geometry for speed. P1 retained morph still N/T in this run; previously accepted baseline unchanged by intent. No runtime edits in this acceptance commit.

### G.44B.1–2 — Native Urchin resource and scale callback trace

Read original extracted Disc 1 BTL_A3.PRG (SHA256 8812fb0e3991c718f4025409f909ea0afd5b792d8caf40f9f6d3acb054031680), KURAGE.MCB (8fff8d7723d4da26cd60e4083222421e19d8a4ff94093be8ee66334cb087228c) and 1ST_READ.PRG (2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6). BTL_A3 formation 060A8AE8 uses type2, config 060A8A88, two copies; 060A8AC4 uses type3 config 060A8A04 and type2 config 060A8A88. Both slot 12 (KURAGE.MCB/CGB in battle asset list), 24 nodes in preorder, including chains 16->17->18->19 and 20->21->22->23. Type3 hierarchy table offset 4 resolves 37D0, pose D4 resolves 3A1C; type2 hierarchy 8 resolves 38F0, pose D8 resolves 3D7C. Both idle animation E0 resolves 4100, header flags 003D, 24 bones, 73 frames, track header +0C. Log 11524–11525 confirms both native 24-bone hierarchies initialized. These flags enable translation, rotation, scale and mode5 (quarter-rate delta track). With hotpoints and no matrix/color flag the source selects modelDrawFunction4 after initAnimation. Native scale channels are NOT uniform: bone2 initial Z=0, bone6 Y=3194*16=51104 and Z=0, bone1 X first delta word 5697 -> 5696, quarter step 1424. Zero-scale axes are authored, not an invalid transform to normalize.

MAIN dispatch 06021478 D227 loads literal 06021518=06022FD8; 0602147C 142A installs callback at model+28. Native 06022FD8..060230DE:
- 06022FDC tests frame&3. Non-key frames call 06022D86 with pose+18 and pose+3C. 06022D86 loads model bone count (+12), adds all three scale components, strides both pose pointers by B4 and loops.
- Nonzero key frames also call 06022D86 before preparing next delta.
- Frame zero loop 0602304A..72 reads tracks 6..8 through 06022D44, STORES each result to pose+18/1C/20. Advances pose B4, track header 38, repeats for model bone count.
- If frame < numFrames-1, 0602309A..CE reads tracks 6..8, arithmetic shifts each result twice and stores pose+3C/40/44, same all-bone strides. Final frame does not fetch next delta.
- 06022D44 initial signed 16-bit sample SHLL2 twice; subsequent signed high 12-bit delta (low nibble duration), existing Azel vector stepAnimationTrack implements that representation.

Supplied Azel kernel/animation.cpp modelMode5_scale is root-only: references poseData[0] and trackHeader[0], discards three initial scale returns, and updates only the first bone. Confirmed divergence BEFORE bridge/view removal or Neptune transforms. Restore original shared callback semantics, not a species-specific repair. Preserve native animation clock and draw callback, fixed-point scale including zero axes, no global projection/cache/GPU changes. Other modes untouched. G.44B.3–5 live numerical parity still open; test this proven upstream discrepancy first, then pursue any remaining discrepancies (including Hopper, whose resource mode is not established).

### G.44D.1 — Mode-5 device result and authored spine retraction (2026-12-12)

Tested f1f365a. User reports improved body segmentation, but spines no longer visible except during spine attacks and death breakup. Partial acceptance only; do not claim all articulation checks passed. Log lagi(20261213-024056).log (startup retention probe PASS 17–23, BTL_A3 overlay 0 sub4 at 3178, both 24-bone hierarchies at 3199–3200). Sampled supplied 161.45s capture Lagi - Lagi(20261213-023947).mp4 at 7s intervals: textured bodies without extended spines at 0–35s and 77–126s, flat/wire/quad diagnostics 7–14,42–56,84,133s; "Spines" attack label at 70s; subsequent death/breakup examples. No matching Saturn reference in this capture.

Re-read both original KURAGE.MCB hierarchies (37D0/38F0, preorder) and animation tracks. Bones 2–15 are fourteen sibling six-vertex models parented to bone 0 (type3 raw mesh offsets 0D5C..14AC, type2 27DC..2F2C, stride 90 hex). These are predominantly YZ planar textured meshes. Bone 2 first quad indices 5,4,2,3; vertices X=0, Y=-441..471, Z=0..668, so Z=0 collapses its entire surface to a line. Other meshes have at most 12 raw units of X extent (small residual thickness in some); bones 16–23 are distinct articulated chains, not the fourteen spines.

For both variants, initial formation-state records (BTL_A3 060A898C and 060A8A40 +1C) select animation E0; alternate state records +24 select E4. Decode actual scale track 8 of each of bones 2..15 in E0, mode5 flags 003D, 73 frames: all fourteen tracks are exactly [0,15,3], i.e. initial zero, zero delta with durations 15 and 3. Every one of 1022 evaluated bone/frame Z scales is exactly zero. E4 (52FC, mode5, 41 frames) ranges 320..262656 in 16.16 over the same bones (0.00488..4.00781); E8 (613C, mode3, 65 frames) absolute scale keys range 0..363648; EC (8338, mode3, 17 frames) keys range 0..53600. These are data ranges, not proof of which animation ran at any particular video timestamp. Urchin_draw calls native pose hierarchy. Upstream scaleMatrixRow2 scales the third column, so E0 removes local Z extent before projection. The attack path may switch animation, and createBoneDebrisExplosion is called with separate uniform 0x10000 scale; its draw uses each raw bone mesh and uniform scale rather than the animated local nonuniform scale. This explains why breakup visibility cannot by itself demonstrate a missing idle texture/mesh.

Do not clamp zero scale to one or undo the all-bone correction. Strong evidence of authored spine retraction in initial state; remaining alternatives are incorrect state transition/animation selection, native matrix/raster parity (VDP1 degenerate textured quad versus GPU triangle area coverage), or an expected visual difference due to comparing unlike states. Need same-state original Saturn reference to determine whether idle has visible narrow spines or retracted spines. Next G.44D.2: trace state 0/1 transitions, active bundle animation offset/frame and native scale/accumulated matrix for representative bones 2 and 16, compare bridge and final projected corners; if Saturn emits visible degenerate spans, validate generic VDP1 raster coverage before any change. E4 alternate state/attack and EC reaction must not be conflated with E0 idle. Hopper still N/T. No runtime changes in this acceptance record.

### G.44D.2 — Saturn reference acceptance (2026-12-13)

User reviewed original Saturn footage and confirms that Urchin spines are not visible until they are used. The behavior observed in the f1f365a Vita hardware capture is therefore intended, consistent with the decoded E0 zero-scale tracks. Accept the shared mode-5 scale correction for the reported Urchin defect; no further spine correction needed. The Saturn footage was reviewed by the user, not independently supplied for this comparison. This supersedes the outstanding idle-spine concern in G.44D.1. Close the conditional state/transform/degenerate-quad investigation for this symptom; do not add a zero-scale clamp, model-specific visibility rule or speculative rasterization workaround. General VDP1 raster parity remains a separate topic if future evidence warrants it.

G.43 selector and G.44A mutable dragon geometry remain hardware accepted. Hopper head-flap articulation remains untested, and this acceptance does not assert a complete all-model animation audit or newly measured retained-growth performance. Next planned optimization is G.45 interactive morph menu performance (last reported stationary 20 FPS, active 15–18 FPS, combat 30 FPS); preserve correct geometry and validated combat performance. Recheck Hopper during an appropriate encounter. E.5 Caravan progression remains deferred. Documentation only, no runtime changes.

### G.45A — Menu backing dependency audit (2026-12-13)

User notes the first Hopper encounter is auto-triggered and cannot readily be repeated by returning to the area. Leave encounter progression untouched; Hopper articulation remains N/T until an appropriate save or encounter.

Baseline 4a78ad8: stationary 20 FPS, active 15–18, normal battle 30. See earlier G.45 profile (131 sampled menu frames, median backing decode 5.91 ms, combined transfer 2.19 ms, active worst frame material 17.73 ms). In Neptune drawAzelMenuVdp2Gpu (2478–2594 at b6c8dc4), every backing draw expands CRAM, decodes two map planes, composes all 352x224 logical pixels, and copies the entire image to the dedicated GPU backing allocation. Text uses a separate GPU allocation, fades are composed after menu backing/model/text/UI, and screen aspect is submitted independently. The backing allocation is otherwise only initialized/released; no competing writer found. Existing frame slot/GPU completion ordering stays unchanged.

G.45B initial admission: menuId 1, non-save, no supported NBG2 map plane. Cache identity is all four backing scroll values, exact bytes of map words and 4bpp character rows read by the original decoder (conservative 1 KiB VRAM blocks), and exact CRAM bank 6 (0xC00–0xDFF). Record dependencies on decode miss, including zero pattern map reads; compare exact bytes on hit, rebuild dependencies when any change. No producer dirty-mask assumptions, no hashes, no widening battle snapshot scope. Skip only backing raster and its upload; still submit every frame. Invalidate when a nonadmitted backing overwrites texture, at allocation/release. Text, VDP1 cursors, model, fades, save layout and NBG2 path unchanged. CPU-side reference allocation roughly 0.5 MiB. Use switchable LAGI_MENU_BACKING_CACHE for A/B and bounded [MenuBackingCache] counters; measure actual hit rate and presentation cadence before widening. G.45C/D material/texture identity work intentionally separate.
