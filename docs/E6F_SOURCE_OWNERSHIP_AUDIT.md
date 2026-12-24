# E.6F: source ownership and instrumented hardware gate

## Scope and accepted baseline

E.6E device feedback: destruction, sound effects, attack cadence, and transporter audio were reported good. Transporter camera does not track. Detection mesh is present at first but stops early. The skimmers mostly remain visually above water; one apparent dive was reported after leader defeat. The player reported roughly three level gains. Do not interpret those gains as excessive without actual starting XP, rank, and threshold evidence.

The E.6E log reviewed before this work includes 12 finished ordinary battles (five sub 2, seven sub 3), 67 defeated enemies, 1196 raw XP and 1256 raw Dyne from the observed COMMON entries. Six dive-threshold events were recorded, five after leader destruction. A7Mesh records the adapter decision, not an actual submitted or displayed polygon. No A7 transporter camera dispatch marker was recorded. Twelve palette-return restores were recorded, and 88 samples had the retained hash A335B7B3. Neither a repair log nor a hash proves the displayed color.

## Ownership boundary (blocking)

Azel decides; Lagi implements platform services. The existing A7 adapter is not a complete authoritative implementation of the game program:

| Boundary | Current ownership | This pass |
|---|---|---|
| Formation factory | cmake/native_a7_battle.cmake redirects callbacks to the existing integration adapter | Inventory only; no new dispatch or scheduling rules |
| Formation / actor state | src/integration/lagi_a7_battle.cpp, include/lagi/a7_encounters.h contain provisional advancement, selection, dive, wake and attack conditions | Observe only; no new actor decisions or timing constants |
| Pinned upstream Azel | extern/Azel/AzelLib/battle/BTL_A7/BTL_A7_formation.cpp contains incomplete position and enemy creation paths marked Unimplemented | The authoritative STK callbacks are not available through the current native path |
| Progression | existing shared result and meter boundaries in upstream/generated code, native growth and rank services | Log read and write boundaries, not substitute formulas |
| Particle lifecycle | existing shared particle task and animated quad update | Capture sampled create, actual cycle ticks and natural finish |
| Geometry | bridge snapshot and Neptune dynamic assembly | Correlate event IDs and PMOD counts without modifying material or draw selection |
| Orbit camera | shared field camera task, transporter callback provides path | Trace request, dispatch, key, completion; guard invalid pointer/index/allocation input |

The missing authoritative callback execution is a hard dependency for restoring the remaining behaviors. Do not add an inferred permanent detection flag or a synthetic multi-diver scheduler. Do not change XP rates to compensate for the report. Preserve the current accepted baseline while collecting evidence; provisional behavior is not accepted as faithful. Separate the eventual upstream/runtime integration from this diagnostic candidate.

## Instrumentation contract

- BattleXPEnemy: before/after actual meter credit, meter identity and engine identity. Batch ends at BattleXPResult. BattleXPResult gives rank, dragon level, raw XP, rated XP, cumulative XP and Dyne. BattleXPLevel gives displayed old/new player level, BattleXPThreshold logs the existing COMMON table boundaries, BattleXPProficiency separates the four axes. The previous capture lacks these markers, so it cannot establish if three levels were legitimate.
- A7VisualAudit: adapter draw-state bit 0 = existing underwater condition, bit 1 = existing wake draw condition; age is formation updates, not display frames or seconds. PreviousTicks at a first state (previous=-1) is not an effect lifetime. Event ID is copied into transient render submissions only. NativeEffectSubmit reports immutable-adapted polygon counts; NativeEffectAppend reports flattened polygon counts in the dynamic assembly path. A PMOD bit 0x100 is mesh at both boundaries. A missing append is unconfirmed, not proof of mesh disappearance. Even a nonzero append cannot establish visibility after depth, clipping or display composition. First 256 adapter state transitions and up to 4096 append observations per run.
- A7SplashAudit samples first surface splash per actor and crossings (up to 128). ParticleAudit reports descriptor frames, cycle ticks from the existing animation delay fields, and actual update count at natural finish. For animation completion with zero requested lifetime, one initial state tick precedes the animation cycle. Cancellation by parent or an incomplete capture may not have a natural-end marker. These logs audit existing behavior: they do not establish the authored splash scheduling.
- A7TransportCamera distinguishes current counter-based selection and decode success. FieldCamera logs shared path request, reuse, creation, key time and natural end. The previous valid control flow is unchanged; invalid target, storage, index and allocation are guarded. Empty path and missing target retain the preexisting owner metadata assignments.
- Retain original log. The offline checklist summarizes ledger consistency and phase evidence, while leaving visual observations manual.

## Gate

Production profile, LAGI_FORBIDDEN_ZONE=ON, Release. No tuning or new game-specific behavior is part of E.6F. Hardware validation remains mandatory before assessing the camera, VFX timing, XP or palette. Stop before the separate center boss overlay. A large volume of trace output may affect timing; use short representative sessions rather than treating this build as a performance benchmark.
