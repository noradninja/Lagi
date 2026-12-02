# Garil Phase 2D — current work handoff

Updated 2026-12-02, repository `noradninja/Lagi`, branch `feature/field-geometry-cache`.
This document accompanies the intro checkpoint following `931880b`; use `git rev-parse HEAD` for the exact resulting commit. Phase 2D is **not complete**. Do not enable the Gigralyph factory yet.

## Working agreement

Finish 2D.2, audit 2D.3, and implement 2D.4 before requesting intermediate hardware acceptance. Make atomic verified commits and push documentation with them. User will build/test at the completed 2D.4 boundary. Azel decides, Lagi implements; reuse native services and original authored data. No generic attacks, fabricated victories, manually awarded story flags or skipped cinematics. Do not edit `extern/Azel`. Preserve unrelated local assets/build directories.

Read `GARIL_PHASE2_IMPLEMENTATION_STATUS.md`, `GARIL_GIGRALYPH_GIGRA_TRACE.md`, `GARIL_BOSS_VICTORY_AUDIT.md` and `GARIL_PHASE2_ENCOUNTER_TRACE.md`. Later dated follow-ups supersede historical entries.

## Current implementation

- **2D.1 Pgoraias:** source dispatch connected. Actual Release Vita compilation/link/package has passed during this work; gameplay/hardware acceptance remains open.
- **2D.2 Gigralyph/Gigra:** internal construction/resource ownership, small actor scheduled Update/Draw, large actor scheduled Update and all-form Draw, live damage, hit effects, animation/morph, form target changes, camera hooks and all authored command callbacks are implemented. Shared projectile, targetable volley, falling-object and particle tasks use original data and native services. Public encounter dispatch remains disabled.
- Controller methods now cover initial-form decisions, active forms1–4, command completion, final-signal wait and the authored intro. **They are NOT yet called by the controller's scheduled Update**, which remains formation count/failure containment. Scheduling, lifetime audit and public factory bridge are the next implementation boundary.
- **2D.3 Lathum:** existing native runtime remains; full original-behavior audit is outstanding.
- **2D.4 victory/progression:** boss-specific result callback and original return/story routing still outstanding. No new progression flags or success shortcuts were added.

## Latest preserved commits

- `e5143ef`: current model form versus morph destination correction.
- `417051d`: live large actor Update, all-form Draw, hidden-model hotpoints.
- `54b8804`: controller completion, initial command gate and final-signal retirement.
- `56d2429`: first-form controller and consumption selection.
- `f2d079c`: second-form controller and authored movement table.
- `7de93a1`: third-form controller and reversion decisions.
- `931880b`: final-form controller, attacks and death selection.
- This checkpoint: native intro camera/dialogue methods plus fixture; still no public activation.

Earlier commits preserve actual hit-effect0606558E, damage0605C4E4, commands1–8/11–15, transitions, native shared model projectiles06056308, falling objects06057ED4, targetable volleys0605701C/0605731E/06057618 and their dependencies. Commands0/9/10 preserve original no-op semantics.

## Exact next implementation steps

1. Finish controller scheduling in `lagi_gigralyph_initial_tasks.inc`. Original06054122 increments formation activity once, then mode0 calls06055774; mode1 dispatches F9=0..4 to0605435C/06054434/0605470A/06054A84/06054ED2; mode3 calls06055326; mode4 waits until engine intro flag20 clears, then mode1; mode5 clears native turn counters and retires only on F3=FF. Existing typed methods implement those subroutines. Do not replace the intro or death with a timer shortcut.
2. Audit task/resource/target/meter/camera/dialogue lifetimes before activation. In particular, controller intro holds a native formation dialogue child; verify finished-task observation and deletion ordering. Small actor must not be dereferenced after `smallRetired`. NPC8 resource owns actors, and monitor/projectile children also reference its bundle. Retired target pointers must remain valid through engine traversal. Native controller Delete06054356 decreases NPC8 reference; reconcile with existing resource-child deletion rather than double-freeing it.
3. Only after that, connect original factory06054078 through the generated `BTL_A5_2_data.cpp` bridge. Preserve arena dispatch060629FC. Verify actual scheduler execution and run applicable regressions; internal fixtures alone do not establish full encounter parity.
4. Audit Lathum against `BTL_A5_3.PRG`, especially phase2 activity count, death mode11's 240-update camera hold, 15-update body hide, target retirement and reward ownership. Current files `lagi_lathum_update.inc` and `lagi_lathum_death.inc` already contain those paths; change only evidenced discrepancies.
5. Trace `BTL_A3.PRG`06061318 and callees; implement missing boss-specific result branch in `battleResultScreen_updateSub17`. Preserve native rewards, rating, growth, berserk, dismissal and BattleEnd routing. Overlay11/12 hex bookkeeping byte12 masks40/80 are not permission to invent story progression. Trace actual FLD_A5 return/cinematic paths.
6. Broad regression pass, final documentation/build instructions, then stop at completed2D.4 hardware-validation boundary. 2E tornado BGM/debris and later GPU work remain out of scope.

## Important native identities

- Large actor **+3BE is current model form** (`modelForm`, initially1); **+3BF is morph destination** (`modelVariant`, initially2). Do not confuse these when indexing damage/attack/weight/flash tables. Earlier historical prose sometimes used variant ambiguously.
- Controller F0 intro phase; F1 command; F2 route; F3 signal; F4 hold; F5 command sequence; F7 initial quadrant; F8 dwell; F9 current controller form; FA next form; FB..FF decision state. `shared.quadrant` currently mirrors the initial quadrant; typed f7 exists separately and scheduling audit must reconcile its use.
- Final signalFF originates only from command15's authored death sequence after desiredZ reaches280000 hex. HP thresholds trigger transitions, not victory.
- Original movement table060AEF34:4,1,1,3,5,2,2,3,6 (6 restarts). Forms2/4 use different native durations. Third/final form random thresholds and RNG ordering are preserved in their typed methods.
- New intro06055774 replaces initial camera task safely, uses engine-owned418/424 camera storage, original dialogue table060AEFC8 via `sFormationIntroEffectTask`, entry-index gate, small actor anchor, native camera restore and formation-name display. Its method is compiled but not yet scheduled.
- Large Update0605B0A2 order: frame/target weights, mode1 command then ambient, common body/rotation, live damage, animation, morph. Hidden models still update hotpoints without submissions. No renderer/field behavior changes intended.

## Validation completed and limitations

Each functional checkpoint in the above list passed actual Windows VitaSDK Release compile, link, VELF, SELF and VPK packaging using `build/phase2d-20261201`. Latest intro fixture passed MSVC C++17 `/W4 /WX` against original BTL_A5_2.PRG with controlled native-service stubs. Other new fixtures cover commands, particles/projectiles, form selection, large Update order, hidden hierarchy hotpoints, all four controller decisions and completion gates. Original-data fixtures and controlled-service tests are isolated checks; they are not scheduled encounter execution or hardware acceptance. No sanitizer claim. A full latest regression sweep remains outstanding.

The prior work stopped on an automatic approval-service usage-limit failure, not a source/data blocker. The rejected inspection did not execute. On this checkpoint user requested documenting/pushing existing verified work, not further encounter activation.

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
