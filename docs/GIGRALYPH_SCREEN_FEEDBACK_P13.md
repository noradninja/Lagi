# P1.3 — Screen-feedback VFX trace and measurement gate

2026-12-10. P1.2 accepted on 35cfefd, default enabled in 06c9334. User reports normal combat 30 FPS stationary and moving; remaining noticeable slowdown during first morph with repeated screen imagery. Do not trade away the accepted image, native effect timing or 960x544 output.

## P1.3A source trace and distinction

There are two morph mechanisms in this encounter. Do not assume the user-visible effect is one particular mechanism until correlated with video/presented frame.

1. Enemy form command 7: src/integration/lagi_gigralyph_form_transition1.inc and lagi_gigralyph_morph.inc. Authored weight decrement, four two-model hierarchy blends, model snapshot retire/rebuild, animation, camera and pose. No explicit retained-frame request in these functions. Latest log lines 4724–4749: command 7 phase1 actor frame2615, phase2 2716, modelForm2 phase3 2728, command0 2729. Adjacent sampled render times 23.194 and 24.194 ms, which do not exclude shorter stalls or slow presentation.
2. Post-victory dragon growth: include/lagi/garil_boss_growth_timeline.h calls morph + requestFrameRetention on phase3 authored ticks 3–43, 49–88, 94–133, 141–220. src/integration/lagi_boss_growth_parent.inc requests a scoped retention serial and consumes the matching accepted receipt on its next update. No advance on failed receipt. First replay scratch allocation in latest log is line6845, between published frame15670 and15730, far later than the first enemy form change. Log line4002 observes epoch1 with inhibitSwap1; raw bytes alone do not authorize replay.

Renderer transaction:
- prepareSpriteComposite: explicit request only, supported FULL route and epoch, calls NeptuneVdp1FrameScope::begin with layout; history chooses draw bank and scratch if preserve. Existing clearNativeSceneColorBuffer clears chosen target using transfer fill + transfer finish, CPU memset fallback.
- neptune_vdp1_history_frame.inc: source retired bank is distinct from open scratch target, replay uses existing scene before native geometry. neptune_vdp1_replay.inc draws one full-screen point-sampled unblended quad; color includes exact VDP1 coverage/priority alpha byte, no depth write. Not a CPU framebuffer memcpy or a VDP2/scanout screenshot.
- Existing compositor consumes the completed VDP1 image. Final GPU finish and successful display wait precede acceptance/descriptor exchange. No extra replay render-target switch; existing world/final pass boundary remains. Never alias read source with open destination or acknowledge a request early.
- g_nativeSceneViewMatrix holds actual published native direct view. P1.2 presentation pose was constant in this battle; compare matrix words instead.

At 960x544 a replay reads and writes up to 2,088,960 logical visible bytes each (4,177,920 total); pitched clear at 1024x544 is 2,228,224 logical bytes. These are logical payloads, NOT measured physical DRAM traffic. A preserved scratch target is still cleared before a full-screen overwrite. Potential P1.3C candidate: omit redundant clear only if complete pixel/metadata overwrite, ordering, transfer safety, padding and failure/retirement contracts are proven and measurement shows a useful gain. No clear removal implemented. Also investigate producer's exact-frame wait and dynamic model preparation; a missed vblank can occur despite renderer staying below 33.333 ms. Do not add a serial GPU finish to production.

## P1.3B diagnostic implementation

Opt-in LAGI_BATTLE_VFX_TRACE=ON, defaults OFF. Keep LAGI_GPU_PASS_TIMING=OFF. Existing scene order, shader, texture, transfer, history acceptance and waits unchanged. Source checkpoint b89e467 plus bounded replay-specific detail budget.

BattleVfxPerf is emitted after existing successful presentation wait: published frame/epoch/request, replay and receipt, actual vblank delta and target, wall interval and publication gap, transition/boundary, render/tasks/publish/CPU prep/GXM finish/present, history-begin/actual VDP1 target-clear/replay-submit CPU wall intervals, compositor mode, row shader, sprite bbox/geometry workload, exact direct-view matrix change. No isolated replay GPU timer; finish is overlapping completion wait. Clear includes existing transfer finish. Direct-render clears not included in the VDP1 target-clear metric. Failed presentations do not produce a successful record; next valid interval can include skipped publication(s). Boundary intervals include work across replay state changes; do not equate to isolated replay execution.

BattleVfxWindow aggregates every 60 successful battle presents into separate replay/nonreplay buckets, with frame counts, valid interval counts, late (>native requested vblanks), maxima and summed wall stages. Interval attributed to current presented frame; mixed boundary intervals remain in counts. Partial final window may not be emitted at scene exit. One periodic detail per 60 plus bounded outliers/transitions (48 ordinary, 32 replay-related per epoch); no new per-frame logs, GPU waits or readbacks. Logging is after measured interval but can affect subsequent timing. This is a diagnostic candidate only; compile/link and device behavior not yet verified.

## P1.3 hardware capture

Use existing pre-Gigralyph save and accepted full-resolution flags (row and native map ON). Enable LAGI_BATTLE_VFX_TRACE only, GPU_PASS_TIMING OFF. Capture entire encounter and post-victory growth; note exactly when the repeating-image effect and first slowdown appear relative to enemy Metabolize versus dragon growth. Let E022 complete naturally to avoid unrelated known skip hang. Verify all ten P1.2 acceptance checks remain true. Compare BattleVfxPerf and BattleVfxWindow with preceding ScenePerf and authored phase events; count >2-vblank intervals, identify request/replay and whether the largest stage is clear, history begin, task/publish, finish or present. Do not infer timing from sprite bbox alone (overlapping boxes are not measured fragments). If diagnostic overhead changes performance, repeat with trace OFF as control.

P1.3C/D pending targeted evidence. Do not change the replay effect, simulation or fullres simply to meet the FPS target. Separate E022 skip failure remains open; latest natural completion confirmed at log lines8439/8444.

Review: [PowerVR standard](NEPTUNE_POWERVR_GRAPHICS_STANDARD.md), [optimization ledger](GRAPHICS_OPTIMIZATION_LEDGER.md), [P1.2](GIGRALYPH_SCANLINE_COMPOSITOR_P12.md).
