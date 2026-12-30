# Lagi development status

**Updated 30 December 2026 — E.6H.22**

**Latest hardware acceptance:** `9b1834575dd95690e7c88cc6f322c0af493dacdc` (E.6H.21D diagnostic Release, Forbidden Zone enabled).

## Current Disc 1 frontier

The tested route reaches Forbidden Zone after the validated Garil Desert boss, post-boss cinematics and return to Camp. Caravan entry, shop and WORLD exit are tested. The latest logs record six completed Forbidden Zone ordinary battles (32 enemies), two Garil battles (12 enemies), both transporter camera paths and all eight return movements in the longer Forbidden Zone capture. The player confirms returned-key audio and the previous Garil loss of control are corrected.

The last validated progression boundary is **the final key-return camera completion in Forbidden Zone**. Central activation, the separate center encounter, onward entry, and the Disc 1 end/disc-change handoff are not validated. Disc 1 completion cannot be expressed as a defensible percentage without a full route inventory. See the [README's route table](../README.md#disc-1-progression-status) and [E.6H.22 hardware acceptance](E6H22_HARDWARE_ACCEPTANCE.md).

## Current open issues and priorities

- Field callback admission: unavailable handlers remain fail-closed (including the former sky-laser crash); do not disable the guard to advance the story.
- Formation/visual parity: Skimmer submergence and protection, detection mesh lifetime and directional WEAK masks are not fully verified. Samples show native mesh forwarding, not final displayed pixels or authored behavior.
- Progression: audit existing typed native transporter callback, its downstream dependencies and center encounter readiness before activation. Do not infer completion from decoded camera data or force story flags.
- Performance: defer the cross-area entry/loading/audio starvation investigation and the minor Green Oasis exit slowdown; no new renderer change is indicated by the current logs.
- Separate special-weapon substate route remains outside the validated ordinary gun-selection fix.
- Later-disc data mounting is distinct from story implementation/acceptance. Optional battles and Berserk/visual effects still require coverage.

The runtime remains native ARM. Lagi provides resource, platform, task-interface, graphics and audio services; Neptune renders. Preserve existing source ownership and native interfaces. The host SH-2 diagnostics are not compiled into the Vita runtime.

Merge note: main's licensing and packaging changes were integrated without altering the tested source-side gameplay service fixes. The merged tree passed the Vita Release build and native/link/package boundary checks; the exact device-tested revision remains E.6H.21D.

## Implemented systems

| System | Current coverage |
| --- | --- |
| Startup and disc access | Original movies, title, name entry, accepted four-disc selector, CUE/BIN mounting and disc-backed assets |
| Field and towns | Native tasks, scripts, flight, collision, interactions, cinematics, radar, menus and field rendering |
| Battle | Native A3/A5 and ordinary A7 bring-up, targeting, weapons, enemy lifecycles, results/rewards and shared progression; incomplete formation/center encounter coverage |
| Graphics | VDP1 geometry, sprites, effects and Gouraud; VDP2 normal/rotation layers, priority, color operations, windows and fades |
| Audio/video | Native audio and SCSP DSP runtime ARM backend; Sega FILM/Cinepak playback |
| Persistence | Vita save/load integration and preserved progression fields; see the save-format notes |

These features have different validation histories. A linked task or successful damage calculation does not establish that its complete visual effect or story transition is working.

## Historical Garil/Valley work (November 2026)

The following entries retain the November evidence and pending-at-the-time checks. They are historical, not an assertion that every listed issue remains open after later device validations.

**New source checkpoints, awaiting device acceptance:** single/horned enemy turns and homing attacks, plus Nanyd rush/coordinated attacks, now use shared battle services. Host/native-contract regressions and full Vita packaging pass. Dual-enemy formation, actor signals, spacing, camera and completion paths are source-connected; combined host boundary checks pass, while whole-encounter device acceptance remains open. Variant combat and intro paths are source-connected with shared model, damage, speech and cleanup services; integrated actor/formation host checks pass, while device acceptance remains open. See [GARIL_ENEMY_ATTACK_TRACE.md](GARIL_ENEMY_ATTACK_TRACE.md).

**Lathum and Green Oasis:** The Vita run cleared Lathum and reached Green Oasis. The monolith crash fix, whirlpools and worm tasks, arena callbacks, and Hopper routes are ready for a hardware retest. See the [Green Oasis handoff](GREEN_OASIS_HANDOFF_2026_11_23.md) for the source checkpoint and test steps.

The restored combat baseline is commit `977809e`. It brings back the exact tracked tree of `60d7b61` after experimental WEAK marker depth and tracing changes regressed Valley combat. Those reverted experiments remain in Git history, but are not part of the active tree.

At `5e252ba`, the user confirms on Vita that the red-worm cinematic plays, its passage opens, entry into the Secret Worm Passage and return to the field work, and combat entry/exit, player attacks, enemy death, experience and dyne awards work. Earlier Scatter and death-lifecycle acceptance remain in force. These confirmations establish those gameplay paths, not complete cinematic or combat parity.

The user now confirms corrected passage-entry camera behavior and better overall performance, with some slowdown remaining. Restored enemy attacks still need device acceptance. The main exit retains its authored post-Lathum gate. Renderer performance remains below target, and worm sand effects, the full Gash horn-warning timing and remaining visual parity still need specific acceptance.

The wind-table correction and shared passage services are part of this tested tree. The user has not explicitly confirmed that every earlier rendering glitch is gone. A separate subdivision shade-cache optimization now retains exact corner-bit keys when mapped storage survives. Production byte-comparison tests and the Vita build pass. The subsequent hardware run confirms an overall improvement, but not stable 30 Hz or an isolated speedup attributable only to this optimization. See the latest hardware log summary in GARIL_SHARED_PARITY.md.

The passage-entry camera now has its missing shared no-script tracking arm restored from the original instructions: it holds the authored camera position and tracks the approaching dragon. The production fixture/native contracts pass, and the user confirms the corrected passage-entry camera on Vita.

The implementation uses shared field targets, story-bit accessors, camera services, particle pools, combat targeting/damage, rewards and destination handoffs. Unique Garil actor/formation logic must bind to those services rather than duplicate them.

A source implementation, a host fixture and a hardware-verified scene are different things. We record that difference because these paths have repeatedly compiled and still shown issues on Vita.

[Garil shared parity](GARIL_SHARED_PARITY.md) keeps the original addresses, tests and historical commits. [Battle effects recovery](BATTLE_EFFECTS_RECOVERY.md) describes missing native effect producers.

## Berserks

The original Berserk dispatcher and several attack tasks are present, but a number of producers still omit models, trail update/draw routines, homing projectiles, particle emitters, damage loops or completion handling. We're restoring their shared mechanisms instead of building one-off Vita effects. The verified Disc 1 proficiency table, item IDs and skill names are in [Berserks: Disc 1](BERSERKS_DISC1.md).

## Configuration and performance

The current `CMakeLists.txt` defaults ON for `LAGI_FULLRES`, stochastic filtering, dither lookup, native A3 battle execution, WORLD bring-up, VDP2 sprite composition, RBG page/row optimizations, and Neptune/render-bridge optimization. GPU-pass timing, battle link audit and field-motion tracing default OFF.

Older CMake build directories may cache very different settings. Always compare matching configurations, scenes and effects. **30 Hz is the target, not a guarantee** for every encounter or menu.

For current commands use [Building Lagi](BUILDING.md). For underlying architecture see [Architecture](ARCHITECTURE.md) and [Neptune](NEPTUNE_RENDERER.md).

## Validation and releases

A source trace establishes the original instruction or data behavior; a host test checks a specific implementation; a Vita run validates the actual experience and performance. We distinguish those claims in the technical notes.

Current development is well ahead of the public `v0.3.0-alpha` historical milestone, but this is not a claim of full Disc 1 completion or a new release.
