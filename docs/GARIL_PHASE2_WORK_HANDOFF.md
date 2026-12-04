# Garil Phase 2D — current work handoff

Updated 2026-12-03, repository `noradninja/Lagi`, branch `feature/field-geometry-cache`.
This document accompanies source checkpoint `3cccc8f` (growth engine callbacks and authored pulse consumer); use `git rev-parse HEAD` for exact resulting commit. Phase 2D is **not complete**. Native growth dispatcher remains inactive.

## Working agreement

Finish 2D.2, audit 2D.3, and implement 2D.4 before requesting intermediate hardware acceptance. Make atomic verified commits and push documentation with them. User will build/test at the completed 2D.4 boundary. Azel decides, Lagi implements; reuse native services and original authored data. No generic attacks, fabricated victories, manually awarded story flags or skipped cinematics. Do not edit `extern/Azel`. Preserve unrelated local assets/build directories.

Read `GARIL_PHASE2_IMPLEMENTATION_STATUS.md`, `GARIL_GIGRALYPH_GIGRA_TRACE.md`, `GARIL_BOSS_VICTORY_AUDIT.md` and `GARIL_PHASE2_ENCOUNTER_TRACE.md`. Later dated follow-ups supersede historical entries.

## Current implementation

- **2D.1 Pgoraias:** source dispatch connected. Actual Release Vita compilation/link/package has passed during this work; gameplay/hardware acceptance remains open.
- **2D.2 Gigralyph/Gigra:** internal construction/resource ownership, small actor scheduled Update/Draw, large actor scheduled Update and all-form Draw, live damage, hit effects, animation/morph, form target changes, camera hooks and all authored command callbacks are implemented. Shared projectile, targetable volley, falling-object and particle tasks use original data and native services. Public encounter dispatch06054078 connected in native builds at 077532d; arena dispatch060629FC unchanged.
- Controller scheduled Update now calls authored intro, form0–4 decisions, command completion and final-signal wait, including native mode4 readiness. F7 initial quadrant is seeded. Dialogue and volley ownership corrected; actor and volley target backing now retained in overlay heap; linked meter/dialogue cancellation and laser snapshot guard added. Gun/laser selection guards and fault camera restoration now connected. Actual teardown/peak-memory and remaining Berserk consumer audit, full build/regression and gameplay acceptance remain.
- **2D.3 Lathum:** original death sequencing and group/core target layout traced, meter detachment corrected and fixture passed. Existing phase2 activity-until-hide guard intentionally retained, not exact original activity parity. Other lifecycle and actual gameplay checks outstanding.
- **2D.4 victory/progression:** original growth route, staged level, award IDs, timeline06060D7C and camera data decoded/tested; native resource staging, body/shadow and pose/hotpoint adapters, private bundle/texture ownership and reversible model binding implemented. Native scheduled camera child and growth parent implemented; mandatory engine/palette/effect/replacement/followup/restore services and dispatcher/return integration outstanding. No new live awards or progression flags added.

## Latest preserved commits

- `e5143ef`: current model form versus morph destination correction.
- `417051d`: live large actor Update, all-form Draw, hidden-model hotpoints.
- `54b8804`: controller completion, initial command gate and final-signal retirement.
- `56d2429`: first-form controller and consumption selection.
- `f2d079c`: second-form controller and authored movement table.
- `7de93a1`: third-form controller and reversion decisions.
- `931880b`: final-form controller, attacks and death selection.
- `d48694e`: native intro camera/dialogue methods plus fixture.
- `4a3c49c`: scheduled controller modes and original F7 seed.
- `1f17e50`: intro dialogue lifetime guard and controlled fixture.
- `04093f2`: move volley monitor and sibling effects into NPC8 resource subtree; isolated factory regression.
- `bfe61e5`: overlay-owned actor target records/positions.
- `81c7049`: overlay-owned volley target records/positions; revised volley fixture (not rerun).
- `b4f4703`: linked-task lookup for safe borrowed meter and intro cancellation.
- `9f6639e`: native laser snapshot null/retired slot guard.
- `7086f2c`: user LiveArea artwork/launch-gate changes preserved.
- `176109b`: native gun/engine target snapshot and Tri-Burst guards.
- `ab2176f`: once-only fault containment and conditional camera restoration.
- `077532d`: original formation argument/row preflight and native factory activation.
- `09e88a3`: Lathum death meter detach and original death-sequence fixture.
- `0323f8d`: original result route and award table fixture, not live.
- `404bf73`: authored growth timeline and resource readiness hooks (unbound).
- `49886ff`: MDLCHG.MCB signed camera track decoder, 349 samples verified.
- `18d0aba`: independently owned current/transition/replacement byte staging and native disc adapter.
- `320b02e`: growth-specific body/shadow mesh pair plan, native cache invalidation adapter.
- `c5b6b64`: live translation/hotpoint snapshot and private-table application.
- `3a614b1`: original live palette range copy (32 bytes/entry), native 0x4000 temporary VDP1 lease.
- `7978e1e`: private decoded tree/pose ownership and reversible native draw bundle/hotpoint binding.
- `b6f8a36`: authored live-anchor camera composition and 349-frame playback fixture.
- `4b07bc1`: typed native scheduled MDLCHG camera child, engine mailbox and start/stop APIs.
- `0d11027`: immediate timeline fault guards, 14-case regression.
- `cb5f3f6`: scheduled growth parent, owned resources/model/camera and sibling BattleEnd boundary.

Earlier commits preserve actual hit-effect0606558E, damage0605C4E4, commands1–8/11–15, transitions, native shared model projectiles06056308, falling objects06057ED4, targetable volleys0605701C/0605731E/06057618 and their dependencies. Commands0/9/10 preserve original no-op semantics.

## Exact next implementation steps

1. Controller scheduling and native factory are now connected. Original 060AEEC4->060AEDC8 row has factory06054078, arg0=0, mask1, rowIndex=0; do not pass mask as index. Preflight checks original row and subbattle0/turn task. NPC8 teardown owns its subtree, no double decrement. Separate environment060629FC unchanged.
2. User reported successful Vita build after pulling 94d73f9; exact local HEAD/log not supplied, remote 7086f2c contains only artwork changes. Latest three functional commits passed isolated ASan/UBSan fixtures and generated CMake source checks on supplied Azel, but need full compile/link/package. Activation is not gameplay acceptance.
3. Before final 2D.4 test gate rerun actual scheduler/lifetime checks, updated volley fixture, remaining cached target consumer audit (including raw snapshot accesses in berserk_laserStorm.cpp and berserk_berserkerRage.cpp), retained-record memory and meter rewards. Preserve fail-closed behavior and camera/selection ordering; recoverable manager abort remains open. Do not request an intermediate hardware run.
4. Lathum death audit completed at source level; see latest GARIL_BOSS_VICTORY_AUDIT.md follow-up. Retain phase2 activity guard pending actual scheduler/engine parity, verify missing-meter failure and native reward ownership, audit remaining init/borrowed task lifetime and regression cases. No intermediate hardware request.
5. Continue primary 2D.4: implement actual BTL_A3 growth task06060D7C (90hex workarea), trace phase0/1 file and dragon data loaders, phase2 camera/animation setup, phase3 eleven subphases and actual level commit, phase4 ordinary BattleEnd06060266 and buffer free. Route helper0323f8d tests remapped overlay11/0 growth vs12/0 ordinary, staged level cap7 and exact item unlock table. Do not connect result dispatcher until growth task is integrated; use actual inventory setItemCount(item,1), not increment or guessed story flags. Trace FLD_A5 return and existing BattleEnd bookkeeping.
6. Broad regression pass, final documentation/build instructions, then stop at completed2D.4 hardware-validation boundary. 2E tornado BGM/debris and later GPU work remain out of scope.

## Important native identities

- Large actor **+3BE is current model form** (`modelForm`, initially1); **+3BF is morph destination** (`modelVariant`, initially2). Do not confuse these when indexing damage/attack/weight/flash tables. Earlier historical prose sometimes used variant ambiguously.
- Controller F0 intro phase; F1 command; F2 route; F3 signal; F4 hold; F5 command sequence; F7 initial quadrant; F8 dwell; F9 current controller form; FA next form; FB..FF decision state. `shared.quadrant` currently mirrors the initial quadrant; typed f7 is now seeded alongside it at construction.
- Final signalFF originates only from command15's authored death sequence after desiredZ reaches280000 hex. HP thresholds trigger transitions, not victory.
- Original movement table060AEF34:4,1,1,3,5,2,2,3,6 (6 restarts). Forms2/4 use different native durations. Third/final form random thresholds and RNG ordering are preserved in their typed methods.
- New intro06055774 replaces initial camera task safely, uses engine-owned418/424 camera storage, original dialogue table060AEFC8 via `sFormationIntroEffectTask`, entry-index gate, small actor anchor, native camera restore and formation-name display. Its method is now scheduled; exact intro fixture with live child-list checks passed, user subsequently reported successful build of the post-lifetime checkpoint.
- Large Update0605B0A2 order: frame/target weights, mode1 command then ambient, common body/rotation, live damage, animation, morph. Hidden models still update hotpoints without submissions. No renderer/field behavior changes intended.

## Validation completed and limitations

Each functional checkpoint in the above list passed actual Windows VitaSDK Release compile, link, VELF, SELF and VPK packaging using `build/phase2d-20261201`. Latest intro fixture passed MSVC C++17 `/W4 /WX` against original BTL_A5_2.PRG with controlled native-service stubs. Other new fixtures cover commands, particles/projectiles, form selection, large Update order, hidden hierarchy hotpoints, all four controller decisions and completion gates. Original-data fixtures and controlled-service tests are isolated checks; they are not scheduled encounter execution or hardware acceptance. No sanitizer claim. A full latest regression sweep remains outstanding.

The prior Work session stopped on an automatic approval-service usage-limit failure, not a source/data blocker. The rejected inspection did not execute. Subsequent ChatGPT integration commits 4a3c49c/1f17e50/04093f2 have isolated C++17 ASan/UBSan checks as recorded in status, but no new full Vita compile/package or full regression rerun. Public activation was subsequently connected in 077532d; see latest validation below.

## Reproducible build

Use the checked-in profile to avoid stale/wrong cache flags. Do not use serialized GPU-pass timing as normal performance data. User performs hardware build/testing when ready.

```powershell
Set-Location E:\dev\Lagi
git switch feature/field-geometry-cache
git pull --ff-only origin feature/field-geometry-cache
git submodule update --init --recursive
$env:VITASDK = 'E:\dev\VitaSDK'
$env:PSP2CGC = 'E:\PSVITA\sdk\host_tools\bin\psp2cgc.exe'
cmake -S . -B build/phase2d-20261201 -G Ninja -C cmake/world_garil_profile.cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/phase2d-20261201 --parallel 8
```

The profile forces Release, FULLRES, native battle/A3 execution, world map, VDP2 sprite composite, decoded RBG pages and coefficient rows ON; GPU_PASS_TIMING and FIELD_MOTION_TRACE OFF. Preserve other established defaults. Output: `build/phase2d-20261201/Lagi.vpk`; matching `lagi.velf` must be saved with any hardware crash capture before rebuilding.

## Original data and tracing

Local checkout `E:/dev/Lagi`. Disc image `D:/Users/Noradninja/Downloads/042 Panzer Dragoon Saga Disc 1 of 4 (U).bin`; extracted assets `C:/Users/Noradninja/Documents/Codex/lagi-phase2d-20261201`. Disassembler `C:/Users/Noradninja/Documents/Codex/lagi-hardware-review-20261104/world_dasm.exe` takes disc, start/end addresses, decimal LBA. Existing full controller disassembly is in ignored `build/gigralyph_controller_dasm.txt`.

Disc sectors2352, payload2048 at+16. BTL_A5_2 base06054000/LBA258728; BTL_A5_3 LBA258933; BTL_A3 LBA258144; 1ST_READ base06006000/LBA58; COMMON base00200000/LBA182. RAHAB.MCB LBA264979; CGB265149. FLD_A5 LBA244678.

- BTL_A5_2.PRG SHA256 `4b08807b7fdd8ebf1ab06c593b6c19e6756d8b333e15a5ffa1e1e9114ef48578`.
- COMMON.DAT SHA256 `c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3`.
- RAHAB.MCB SHA256 `57215fbff63f891ebaa8929c412c9ae7e40c694e83f1236be1cc804be4aff2fd`.

User Library also contains full original Disc1 and upstream source archives. Preserve original-data evidence and delay-slot/literal-pool semantics when tracing.

Latest validation (9f6639e): three new standalone ASan/UBSan fixtures passed and CMake laser transformation applied to supplied Azel source with inspected diff. No full Vita compile/package, actual scheduler execution or full volley rerun for post-d48694e changes. See status follow-up. Source checkpoint is not hardware acceptance.

Latest validation (077532d): user reports successful Vita build after 94d73f9; new gun/engine guards, fault containment and factory row fixtures passed ASan/UBSan, and both generated-source CMake transformations applied cleanly to supplied Azel. New commits not yet full-build tested; no real scheduler/encounter test. Prior validation paragraphs describe historical checkpoints, not current dispatch state. Next primary work 2D.3 Lathum audit and 2D.4 boss result/progression integration.

Latest validation (0323f8d): original-data death and result-route fixtures passed C++17 ASan/UBSan; exact tested blobs verified. No post-activation full build or real scheduler run. Latest primary checkpoint is 2D.4 actual growth task integration; preserve remaining 2D.3 validation and final 2D.4 hardware gate.

Latest validation (49886ff): timeline and camera fixtures passed C++17 ASan/UBSan on actual BTL_A3.PRG/MDLCHG.MCB; exact committed blobs matched. Next primary checkpoint: bind 0600B5A8/0600B698/0600B748 temporary-resource and morph operations, camera0605F046/0605F6EC adapter, growth effect060609E8, replacement0600B956/0600B990 and commit0600BA00, overlay11 followup06070E9C, then actual result/return dispatch. Latest audit describes readiness latch and current-vs-next resource ownership; do not use fake scale morph or immediate level increment. No full build or runtime execution of latest source. No intermediate hardware validation.

Latest validation (c5b6b64): three new original-data C++17 ASan/UBSan fixtures passed using supplied COMMON, 1ST_READ and all applicable dragon resources. Exact helper/native adapter/test blobs verified. Native adapters now included in src/integration/lagi_battle_models_vita.cpp, not yet full-built or invoked by scheduled growth task. Next actual temporary decoded bundle/VRAM owner, palette/texture copy and model/animation/private hotpoint rebind, then camera/effects/replacement/stat commit/normal BattleEnd and field return. See latest GARIL_BOSS_VICTORY_AUDIT.md for actual source identities, level0 extra vertices and destination topology preservation, and no-transition levels. Keep canonical source immutable, retain all bundles and private table through last borrower; audit fileBundle cache destruction and renderer snapshots before release. No intermediate hardware test.

Latest validation (7978e1e): two new standalone C++17 ASan/UBSan fixtures passed; exact helper and fixture blobs verified. Texture fixture uses original PRG/COMMON/CGB for levels0..4, bundle fixture controlled pointer-map decoder. Native adapters included but not compiled/executed by fixtures. Bind native_boss_growth_model.h begin/step/end into scheduled growth task, ensure original camera and palette/animation/effects ordering, next-level commit and ordinary BattleEnd. Scoped lease is not a generation-safe allocator token; verify actual overlay and borrower teardown before activation. Read latest GARIL_BOSS_VICTORY_AUDIT.md; older notes about palette length/temporary ownership are superseded. No full build or gameplay validation of latest commits.

Latest validation (4b07bc1): camera playback fixture passed C++17 ASan/UBSan against original BTL_A3.PRG and MDLCHG.MCB; exact helper/test blobs verified. Native camera adapter has not been full-built or run. Start/stop API native_boss_growth_camera.h, original eye+3E8 and target+3F4, roll write then zero via0607ABE8, independent camera frame counter. Parent growth task must manage camera fault and stop/restore at346; no live result activation yet. Bind parent model and resource owner, implement palette/effect and replacement/stats/followup/BattleEnd. No intermediate hardware test.

Latest validation (cb5f3f6): original-data timeline regression and new fault/controlled parent fixtures passed C++17 ASan/UBSan. Exact new source/test blobs verified. Parent factory native_boss_growth_parent.h requires complete LagiBossGrowthServices table; no production service table/caller yet. Implement remaining actual callbacks (prepare prior camera, phase2 engine/rider, palette refresh, dragon flag/visual effect060609E8, clear change flag, replacement0600BA00, overlay11 followup06070E9C, frame346 restore, fault containment). Model context lazily bound at frame3, resource latches, parent is result sibling and BattleEnd is growth sibling. Audit child borrowers before model release, post-commit dragon identity, actual allocator and scheduler/teardown and duplicate dispatcher input+timeout. No intermediate hardware test. Full native build and real runtime acceptance pending.

Latest validation (3cccc8f): 36836f9 engine callbacks and 3cccc8f pulse producer/consumer pushed. Actual engine inc fixture and original-data pulse fixture passed ASan/UBSan, CMake generated-source transformation tested on supplied Azel, extracted patched draw routine passed four-pulse schedule fixture. Exact tested blobs verified. Five mandatory callback slots have implementations, no production complete table. Next trace flag40 animation path (upstream asserts), actual meaning/consumer of0604BCA9 (previous palette label unproven), effect060609E8 and particle06085B84, then replacement/stat commit and followup/result/field return. See latest audit. Latest full Vita build still pre-activation; full native compile and hardware validation pending.

Latest validation (ede4260): flag40 animation consumer and clear callback integrated; original-data animation fixture and controlled linked-dragon clear test passed ASan/UBSan; new CMake fragment tested on supplied Azel source. Six mandatory callbacks implemented. Flag set belongs at result-route entry060613A2..B4, still inactive. B.2 trace identifies0604BCA9 as graphicEngineStatus.m5_isTildeDown, a VDP1 one-presentation frame-control request, not palette refresh. New two-PRG original-data trace fixture passed. Native renderer service remains unimplemented: preserve VDP1 history/coverage only, respect original erase/skip/swap sequence, audit GXM and actual battle composition before binding; do not assign flag without consumer. Read latest audit. Continue B.2 native frame-control bridge, then visual child060609E8/particle06085B84, actual replacement/stats and result/return. No latest full native build, scheduler run or hardware test; keep dispatcher inactive.

Latest validation (42e4023): 2D.4B.2A frame-control decoder and independent two-bank history transaction helper tested against original 1ST_READ.PRG (all 65,536 flag combinations plus failure/reset/gap/duplicate cases) with C++17 ASan/UBSan; exact Git blobs verified. No production instantiation, flag consumption, GXM surface change or callback binding. Next B.2B exact erase/draw-bank mapping and isolated GPU history, actual A5_2 register eligibility and scene identity (mode3 includes field and battle), frame publication and accepted store/present boundaries. Do not retain direct composited scanout, depth or VDP2/OSD, and do not drop genuine VDP1 commands. Keep m4 independent and preserve other producers. Latest audit has renderer evidence. No full Vita build in this environment or intermediate hardware test. Continue B.3/B.4, replacement/stats, followup and dispatcher afterward.

Latest 2D.2R correction checkpoint d098957: hardware post-Metabolize disappearance/indefinite flight. Log frame12720 tasks117/materialModels223 -> frame12840 tasks62/materialModels78; inventory generation8/models24 unchanged, so probable not proven subtree fault. PDS_Log compiled out. 86eb0e0 removes host-only old meter-null gate and safely retires superseded live meters before new HP factory; 223e71f event-only persistent diagnostics (form2.* / frame.*); d098957 original PRG/COMMON controlled host combined command6->7/controller test passed ASan/UBSan, plus separate all256 flags meter test. Actual Vita failure not confirmed; no latest full native compile/scheduler/hardware. Next arena gradient 2D.2R.3/4: trace actual line-color coefficient upper bits, KTCTL/LCTA/LNCLEN and VDP2 color calculation; live boss CCCTL0152 SPCTL1423 BGON001A RPMD2; investigate NBG3 mask fallback separately. No arbitrary fog. Preserve evolution work and inactive dispatcher; request Vita validation only at agreed correction gate.

Latest 2D.2R.4A checkpoint 72cea97 (44255d6 producer, 72cea97 snapshot/CPU decoder). Exact original opcode trace and tests passed: ground writes forward from table+200 after first nonnegative, sky writes backward from +200 including first negative index and excluding zero; RBG0 config2B sets LNCLEN bit4, rotation config1C sets KTCTL bit4/12. LCTA15200 -> VRAM2A400 word0400, CRAM RGB555 original palette060B0DD8 -> byte0800. Native adapter verified exact pinned Azel source; no extern edits. Manual RPMD2 line color from A regardless of B geometry. Sprite CC enable does not establish sprite LNCLEN. New frame-captured regs and CPU decoder only; RG32F and GXM shader paths not changed. Next actual raw and optimized coefficient color metadata, top-image line insertion/additive composition, NBG1/3 mask/priority checks, full Vita build and hardware capture. Do not use approximate fog or pre-tint raw second image. See GARIL_GIGRALYPH_GIGRA_TRACE.md for exact blobs/tests and limitations. No hardware test requested yet. Growth work unchanged.

Current 2D.2R.4B/C source checkpoint 6dd6dc6: fecfb5a integrates coefficient-selected line color into live ratio compositor (mixed-endian CRAM fix; raw lookup from matched snapshot, no changes to RG32F rows/projection, no extra pass/texture; 3 reads only in line-enabled RBG top branch). 8d876ae scoped battle matte exception, 6dd6dc6 actual-shader host fixture original BTL_A5_2: 737280 line-color + 524288 unchanged composition cases pass ASan/UBSan, corrected palette decoder passes. Exact blobs verified. Shader compile/reflect, Vita build and real hardware unverified. Now 2D.2R.5 user build/test: [VDP2LineColor] LNCLEN0010/KTCTL, [RBG0LineColor] active=1, compare floor/sky and mesh lighting with Saturn, verify Metabolize->form2 visible targetable and attack completion, [GarilGigralyph] events, HUD/matte and timing. RBG0-only line insertion does not justify global mesh tint; NBG1/general priority and other line states outside scope. If actual disappearance persists use precise first fault labels. Keep growth B.2B and result dispatcher deferred until correction acceptance.

2D.2R.6A d02ca49: hardware log lines5127..28 confirms form2 initialization; lines5249..50 show frame.damage, signal2 HP2381 meters0/0. Saturn flags existing meter in place; host detaches/clears. Explicit per-slot retirement ownership distinguishes intentional null vs missing; repeat hits/account/display/threshold signal retained, no repeated heap/reward. Factory25/26 reset both flags, 27 resets main, no replacement on form2/3 side switches. Original threshold words 0,0,0,600 unchanged. Actual production damage fixture passed C++17 ASan/UBSan on BTL_A5_2.PRG/COMMON.DAT, constructed 100+19 regression gives 2381; transition fixtures adjusted, not run. Source fix consistent with log, exact hardware failure site unconfirmed. Next 6B camera/position trace, 6C damage indicators, 6D LNCLEN0012, 6E ceiling beams, 7 combined hardware test. Mesh color accepted. No upstream changes.

2D.2R.6B b769443: original +29C is relative pitch (06059FDC), not movement velocity +8C (06059DEC). Fixed commands3/5 and command7 both branches. Original -0x1c71c71 is -40-degree offset; weight declines to zero in 101 updates. Existing camera restore/altitude/speed and quadrant roll are retained. Actual command7 host fixture with positional+angular springs, PRG and independent multiply oracle passes, old write negative control fails first frame; commands3/5 fixtures pass; exact 13 tested blobs verified. Combined Metabolize fixture updated but not rerun, Vita compile/hardware pending. Next 6C indicators, 6D LNCLEN0012, 6E ceiling beams, 7 combined test (no quadrant correction needed on form2). 6A damage ownership remains included. No renderer changes in 6B.

2D.2R.6C c50d476: A5_2 06065AAC..E4 and A3 0605BE14..4C use independent X/Y scales from MAIN06030CF6. Pinned upstream duplicate width for Y corrected by strict CMake adaptation; actual generated callback 2250 host tests pass ASan/UBSan, old code negative control fails. A5 digit/color tables byte-identical to shared A3; meter RGB555 and three border descriptors match; original form0 indicator suppression and later 30-tick refresh retained. b2ad487 event-only [GarilMeter] create/refresh/first live draw, exact adapter verified and cmake source comparison passed. Meter absence unresolved, likely investigate with 6D (LNCLEN0012/matte fallback) and hardware logs rather than force meters. Full Vita build pending. Next 6D, 6E, 7.

2D.2R.6D 1fde227 + ca2bc6a: original capture LNCLEN0012 LCTA15200 KTCTL1111 RPMD2 RAMCTL13B4 CCCTL0152 SFCCMD0008 BGON001A. Previous0010 gate rejects gradient and matte exception. Accept combined exact single-color state, use normal NBG1 LCTA color (0400 -> authored palette83E0) only for selected dots, retain RBG0 coefficient index. Lazy same shader no-blend program with negative param x, integer RGB555 yzw. No extra surface/pass/sampler, existing masks and diagnostic bypass retained. Host fixtures exact tested blobs, 36864 combined +110592 legacy dot+4096 gate+737280 line+524288 inactive pass, old selected-dot negative control fails. CMake deps verified, Vita compile/GXM not run. [RBG0LineColor] and new [NBG1LineColor] transition logs for test7. 6C partial until hardware. Next 6E original ceiling beam descriptors/tasks; then combined hardware gate.

2D.2R.6E 11ce4c4 + a55d9f8: ceiling effect is actual VDP1 distorted mesh sprite, original BTL_A5_2 06062B00 calls MAIN0602F3E4, SCRBTLA5.CGB allocation+54, CTRL1002 PMOD0580 COLR2220 SIZE0250 (16x80). Restored original two-endpoint projection, clip both planes, independent guard clamp, packet bucket, matrix round trips, 9 initial sprites (rows7..0 plus row7 forward), update threshold80000, signed low-byte row cycle, grid40 pause slot6, retirement/refcount. Host actual generated callback fixture with original PRG/COMMON/CGB passes, negative mesh-off fails, exact blobs verified. No Vita compile or GPU test. Ready for user hardware gate 7: all source corrections 6A/B/D/E plus partial 6C; logs/video full encounter, test boss framing, continued damage/control, life bars after emergence, gradient and ceiling beams, mesh colors unchanged. Full acceptance criteria in trace. Existing growth dispatcher remains deferred; no more speculative fixes until hardware.

8A a49459a: hardware log lagi(20261204-013215).log at51254f3 reaches reward screen; beam sprites accepted, gradient too bright/slow, HUD transient, WEAK visible wrong quadrants, premature defeat. SH2 opcode85md displacement is word-scaled, archived disassembler prints unscaled nibble. Native addresses0020185C/1864/186C/1874 thresholds1000/2500/2500/3500, half1750; previous +2 zero/zero/zero/600 incorrect. Six HP seed reads corrected incl Gigra800, preserve shared forms2/3 HP/cumulative, original signals and retirement. Two exact host fixtures pass ASan/UBSan, 9508 threshold cases, six hits HP2194 no signal, old-header negative fails. Controller/Metabolize fixture expectations updated not rerun; no Vita build. Next 8B early meter24/other indicator lifetime and order, 8C global WEAK vs selectable and damage weight, 8D native gradient color, 8E decoded-row optimization (GPU wait regression ~9 to40ms), 9 hardware, 10 finish growth. Preserve beam/mesh.

8B c8ebde3: user requests reuse existing meter/digit systems. Native timer30 and callbacks match; no forced lifetime/priority. Latest log lines4003/4018/4032/4455 show shared128 slot cap exhausted by world sprites, max252 skips,22 samples affected after boss meter create. Correct all3 renderer vertex allocations/reservation paths to combined native2x1024 packet capacity; no extra pass, immutable slices, unchanged order, all overflow counted. Actual reservation helper host fixture 380-command stress plus2048 slots/overflow passes ASan/UBSan; cap128 negative control fails, exact hashes verified. Full Vita compile/GXM/indicator lifetime pending; meter24 refresh not proven solved. Higher real sprite workload possible, keep 8E frame target explicit. Next8C global WEAK classification,8D gradient color,8E optimization,9 combined hardware,10 growth.
