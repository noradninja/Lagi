# P1.3C.4A — Snapshot ownership audit

## Baseline
R1 direct retained path stays unchanged. 12cc634 replay baseline 21.83 effective morph FPS; cd3088d direct-retention log (lagi(20261212-181108).log) startup probe passes, direct eligibility enabled. Phase 4 targets producer copying, not GPU retention synchronization.

## Boundaries
- Background raw snapshot: two physical 0x81000-byte arrays, pending and published pointers paired with two block-generation arrays. Producer writes only pending; publication swaps both pointers under free-slot semaphore only if background/NBG0 active and dirty. Rejected or disabled publication need not swap. Shadow and staged generations are producer-owned, latest successful stage (not necessarily published). GPU upload compares published generation per block and remains unchanged.
- Text: separate fixed pending and published 512 KiB VRAM + 4 KiB CRAM arrays. Scene bridge captures after tasks but BEFORE interruptVDP2Update; background captures after DMA and lastUpdateFunction. Save/menu and movie text have separate capture points. A shared single consumed dirty mask would lose intervening writes. Keep independent write evidence and preserve both capture boundaries.
- Text publication currently copies all pending bytes under the free slot. Movie overlay also copies full under MovieRenderSlotGuard. Frontend_present_vdp2 directly overwrites published text/CRAM under that slot. Any optimized publication must mark published text stale after such writes. Line-scroll 1 KiB, scroll/register state and validity stay unchanged.
- Background producer cannot mutate the currently published generation array or physical bytes, even to invalidate them. Use producer-only per-physical-bank copy debt (equivalent to generation mismatch, but robust to skipped/rejected swaps and counter rollover); changed shadow block marks both banks stale; copying only pending clears its debt. Full reference stages retain original full copies.
- Text staging must consume its own candidate mask only, use independent full-scan policy and exact full reference comparisons on eligible periodic scans, and retain full copy outside reviewed scope. Publication accumulates debt until successful copy, not until staging. A frontend overwrite forces full next publication. No raw source pointers cross the handoff.
- Existing partial comparison is experimental, restricted to reviewed Garil scopes. Untracked writes may evade periodic checks; no global correctness claim. Copy options default OFF. Verification ON keeps reference scans and checks destination bytes before publication; performance mode is opt-in. No new scene-specific renderer logic.

## 4B–4E implementation and acceptance

LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY=OFF default; requires incremental comparison (and therefore dirty audit). Physical background debt is independent of swapped generation arrays; compare candidate blocks against live source, update authoritative shadow, copy contiguous stale spans from shadow only into pending physical bank. Full reference/unknown/initialization/latched stages retain full memcpy. Text candidates are independently fanned out by existing scalar, destination and all-dirty hooks; pre-DMA scene text capture receives the reviewed battle scope explicitly, save/movie capture defaults to scope zero. Text copies candidate spans into pending and accumulates publication debt; frontend direct writes mark all published text stale, movie full publication clears debt. CRAM included; line-scroll and registers unchanged. Under INCREMENTAL_VERIFY=ON, full reference scans remain authoritative and eligible stages exercise incremental copies, then exact destination/source checks repair before publish and latch full-copy mode on mismatch. Text verification independently detects candidate omissions; partial text performance stages copy conservative candidates. With verification OFF, periodic full stages repair persistent untracked changes but cannot guarantee intermediate correctness; no global activation. Counters [VDP2SnapshotBg], [VDP2SnapshotText], [VDP2SnapshotTextPublish] report actual block copy workload (excluding diagnostic repair bytes), verification mismatches and cumulative totals. No shader, direct retention or receipt changes. First hardware run use VERIFY=ON and confirm zero mismatch and no visual regressions; second use VERIFY=OFF to measure actual performance. No speedup claim until measured. Host fixture added; native build not run here.

## Host validation and hardware gate

Exact repository blobs 07e27164c600f4dd6834899e6d9924ec159fc868 (dirty audit header), 949ab1d7f74dbd1f9c0f7e50f6b5bcfbdbb084e4 (copy helper), 0c015904165938bc5f969cafd2141c114512ae65 (fixture) matched the locally compiled files. C++17 -O2 -Wall -Wextra -Werror with ASan/UBSan, audit/snapshot 0/0, 1/0, 1/1: all PASS. Fixture verifies 600 physical-bank stages including rejected/disabled swaps, 100 text staging iterations with accumulated publication debt and frontend overwrite, repair of an injected byte mismatch and independent dirty-mask consumption across scalar writes. This is a host model/helper test, not a compiled Vita integration or device performance result.

Rechecked hardware baselines directly from captured logs: 12cc634 (161658) 201 retained intervals, 150 late, 9209193 us total, 21.826 FPS. cd3088d (181108) 201 direct retained intervals, 82 late, 8074728 us total, 24.892 FPS; 201 clear skips. Median of 20 producer VDP2 samples: bg VRAM copy 1247 us, text VRAM copy 1991 us, comparison 47 us. Median of 35 retained renderer samples: render 22564 us, finish 13262 us, scratch clear zero. Separate runs, not identical controlled inputs. Use these as performance reference, not predicted gains. Start with INCREMENTAL_VERIFY=ON (correctness only; expected extra CPU overhead), then OFF after zero full-reference uncovered/mismatch counts and visual acceptance. Keep direct VDP1 retention and other options unchanged. Check 201 successful receipts and direct path, scoped copy counts, independent text missed count, and stable field/menu/cinematic behavior. No repo-side claim that current experimental battle scope is safe for arbitrary future scenes.

## P1.3C.5–6 — accepted battle performance and current defaults (2026-12-12)

Supersedes the historical opt-in/default statements above for this branch. See [optimization ledger](GRAPHICS_OPTIMIZATION_LEDGER.md) for hardware evidence at a63863c, acceptance commit f968ef1 and defaults commit 834bd63. Build B achieved 29.822 effective retained FPS (201 intervals, 2 late), 29.90 ordinary battle FPS; all 14 executed user checks PASS. E021/E022/Camp N/T. A full-reference run preceded performance acceptance; no global dirty-write completeness claim.

New default ON: LAGI_VDP2_NEON_BLOCK_COMPARE, LAGI_VDP2_DIRTY_AUDIT, LAGI_VDP2_INCREMENTAL_COMPARE, LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY, LAGI_VDP1_RETAIN_COLOR_PROBE, LAGI_VDP1_DIRECT_RETAIN_COLOR. LAGI_VDP2_INCREMENTAL_VERIFY now defaults OFF; ON remains the full-reference diagnostic. Both staging and battle VFX traces remain opt-in. Dependency checks unchanged. Existing CMake caches do not inherit changed defaults. Keep periodic full comparisons, full fallback, independent text debt and existing reviewed battle admission. An uncovered write that reverts between periodic scans can still evade detection; expanding producer scope requires independent audit and hardware acceptance.

## P1.3D — Integration regression gate

Source review at 834bd63 (no functional runtime edits):
- `include/lagi/native_vdp1_frame_service.h` and `native_vdp1_publication.h`: explicit game-thread owner registration, readiness predicate, new generation even when owner storage is reused. Retire before task disposal. Only authored requests, not observed raw flags, grant retention. Future evolution/cinematic owners need their own authored registration/request adapter.
- `include/lagi/native_vdp1_render_history.h`: resets history on owner epoch or layout changes, skipped publication, or failed transaction. Missing history is rejected, not silently cleared as a retained image.
- `src/platform/vita/neptune_vdp1_history_frame.inc`: direct mode keeps the valid physical bank; no scratch replay, no descriptor exchange. Abort/cancel resets history. Unaccepted frame scope destruction invalidates history.
- `src/platform/vita/neptune_sprite_composite.inc`: direct retention admission requires explicit request, valid epoch/layout/history, native view, full-size matching pitch, no MSAA/serialized GPU sample, and successful startup probe when enabled. Ineligible direct path retains reference replay when valid history exists. Extra history resources retire after GPU finish; bank zero remains available for legacy presentation.
- `src/platform/vita/neptune_renderer.cpp`: movie/inactive-epoch routes retire extra history; receipts default rejected on each publication, are acknowledged only on accepted compositor presentation, and consumed under free-slot synchronization. A rejected pending publication discards staged control. Renderer admission is not keyed to Gigralyph.
- Build B log lines 4160 and 7351: owner epoch 1 at publication 4347, epoch 0 at 13742 after morph. Last reported text stage 15720 (line 7494) scope=0/full=1, totalMissed=0; text publication at 13800 (7516) copied all 129 blocks. This supports scope exit but does not prove cinematic/Camp visual parity.

### Device build and acceptance

Use existing Windows Vita Release build with all prior rendering and native runtime options preserved; explicitly set the following so old cache values cannot mask defaults:

```
-DLAGI_VDP2_NEON_BLOCK_COMPARE=ON
-DLAGI_VDP2_DIRTY_AUDIT=ON
-DLAGI_VDP2_INCREMENTAL_COMPARE=ON
-DLAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY=ON
-DLAGI_VDP2_INCREMENTAL_VERIFY=OFF
-DLAGI_VDP1_RETAIN_COLOR_PROBE=ON
-DLAGI_VDP1_DIRECT_RETAIN_COLOR=ON
-DLAGI_VDP1_REPLAY_SKIP_CLEAR=OFF
-DLAGI_GPU_PASS_TIMING=OFF
-DLAGI_NATIVE_VIEW_EXACT_INVERSE=ON
-DLAGI_BATTLE_VFX_TRACE=ON
-DLAGI_VDP2_STAGING_TRACE=ON
-DLAGI_BATTLE_POSITION_TRACE=OFF
-DLAGI_BATTLE_MATRIX_TRACE=OFF
-DLAGI_E021_ACTIVATE=ON
-DLAGI_E022_BUILD_SERVICES=ON
-DLAGI_E022_ACTIVATE=ON
```

Preserve other established cache options (native battle, world map, fullres, compositor and existing RBG settings). CMake target Lagi.vpk-vpk. E021/E022 explicitly enabled for this integration test; do not infer from performance acceptance. No native build or hardware run performed at this checkpoint.

Acceptance:
1. Boot, probe phases 0–3 zero mismatches and directEligible=1. Title/save/load/field and regular battle palettes unchanged.
2. Gigralyph combat and positioning correct; sustained target cadence; retained morph correct, direct=1 retained=1 replay=0 receipt=1 clearSkipped=1, no rejected request or stale pixels.
3. Award exits naturally; E021 plays to completion, E022 follows naturally, then Camp loads. Verify geometry, Gouraud, effects, palettes, text, sky/ground and fades. No battle-image contamination.
4. Owner epoch retires to zero before unrelated rendering; no unauthorized retained request; unreviewed VDP2 producer scopes full-scan/full-copy, zero uncovered/missed/mismatch evidence; no new latch.
5. Attempt Camp exit and report separately: known world map routing defect is not fixed by this performance checkpoint. Distinguish old progression defect from new renderer regression. Capture log and FPS observations. If a failure occurs, isolate it rather than expand scope or add a scene-specific renderer exception.

After device acceptance, return to narrative progression (E.4) and address Camp exit routing separately. Do not merge main or claim cinematic acceptance until tested. No code changed during this source review.
