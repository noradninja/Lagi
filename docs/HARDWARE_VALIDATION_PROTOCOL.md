# Hardware validation protocol

This is the standard testing handoff for Lagi, including Neptune, Azel integration, audio, and gameplay checkpoints. Preserve the project's atomic implementation commits and stop at a meaningful hardware gate when on-device evidence is needed.

## 1. Prepare a build-specific interactive audit

Every hardware-validation handoff must include a downloadable, self-contained interactive HTML checklist that runs locally in a normal browser without network dependencies. A plain Markdown checkbox list alone is not the standard handoff.

The checklist must identify the checkpoint, implementation HEAD, branch, actual tested HEAD (editable), target hardware, test date, build/configure/install outcome, and relevant CMake flags. Provide the Windows pull/configure/build commands in the handoff (distinguish the work/home toolchain paths when full configuration is necessary).

Include explicit, individually selectable checks for:
- Baseline regressions, changed behavior, and affected shared implementations.
- Visual accuracy against the original Saturn behavior where applicable.
- Task lifecycle, input, transitions, and save/state integrity where relevant.
- Performance and the applicable scene/frame-cadence target.

Use PASS, FAIL, N/T (not tested), and PENDING as distinct states. Start with all results pending; never pre-mark an expected outcome as PASS. Include per-check notes, general observations, evidence filenames, live counts and progress, a plain-text report preview, copy-to-clipboard and downloadable report. Save progress in browser-local storage where available, with an export fallback. Allow a confirmed reset. Scope saved results to the particular audit/build so one checkpoint does not silently overwrite another.

## 2. Run and return evidence

Record the actual built commit, hardware (PS Vita or Vita TV), save/scenario, flags and deviations. Test normal FULL presentation for acceptance; diagnostic views are separate evidence, not substitutes for production rendering.

For performance A/B, keep save, camera, resolution, clock settings and other flags unchanged; change one experimental option at a time. Confirm log markers prove the tested path was active. Use serialized GPU timing only to identify pass costs, then disable timing instrumentation for final cadence acceptance. Record scene-specific FPS, relevant timings and any uncontrolled differences. Do not claim a speedup from absent or unmatched data.

Return the copied plain-text audit or exported .txt together with the complete runtime log and relevant screenshots/video. Multi-angle screenshots are acceptable when capture hardware is unavailable. For a crash include the original core dump, matching VELF, reproduction sequence and last observed action. Preserve full logs rather than only selected diagnostic lines.

## 3. Review and gate

Compare the audit against the exact build and prior hardware evidence. Track each FAIL, required N/T and PENDING separately; a completed form is not automatically an accepted checkpoint. Record validated outcomes, remaining defects, hypotheses, attempted optimizations, measurable results and the next decision in the relevant repository audit document. Distinguish host tests, successful builds, and hardware passes. Keep candidate options opt-in until their intended visuals and performance have been validated. Make any follow-up changes in atomic commits, then issue a fresh interactive HTML audit for the next meaningful hardware gate.

The target remains correct native presentation and stable intended cadence (30 FPS for the relevant gameplay scenes), using shared mechanisms rather than scene-specific workarounds.

## First standardized handoff: E.5B.6

Implementation baseline: 526ee1787276a9ffdb16686adf8dde33b7581273, feature/field-geometry-cache. The delivered standalone HTML audit has 24 checks across baseline (3), ground effects (9), shop/dialogue (8), and performance (4), with separate build metadata, compositor A/B measurements, evidence and crash fields. Its editable HEAD field must reflect the actual built revision even if a later documentation-only commit is pulled.

For this gate, compare LAGI_RBG_SIMPLE_ADD_COMPOSITE OFF/ON with LAGI_GPU_PASS_TIMING=ON in both, keeping LAGI_GROUND_EFFECT_DEPTH_BIAS=ON. Require [RBG0SimpleAdd] active=1 before attributing a timing improvement to the specialized program; disable GPU timing for actual FPS acceptance. Preserve [NativeGroundEffectBias], [GroundProjection], [GroundReference], [NativeNBG1UI], [TownNpcAnimation], [RBG0SimpleAdd], [GpuPassTiming] and [ScenePerf] in the complete logs. The existing baseline glow correction is still available when the depth-bias option is OFF. No new hardware acceptance is implied by creation of this audit.
