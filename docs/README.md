# Documentation guide

Lagi has moved through several major renderer, runtime and battle milestones. This folder contains both **current reference pages** and **dated engineering records**. The older records are still useful, but a build option or incomplete-feature note from October is not necessarily true of the current main branch.

## Current references

| Document | Purpose |
| --- | --- |
| [Project README](../README.md) | Project overview and current scope |
| [Development status](STATUS.md) | Current Disc 1 frontier, tested route, known issues and progression gates |
| [E.6H.22 hardware acceptance](E6H22_HARDWARE_ACCEPTANCE.md) | Garil and Forbidden Zone device evidence; next progression gates |
| [E.6I native progression gate](E6I_NATIVE_PROGRESSION_GATE.md) | Field-owner readiness, downstream admission and remaining native dependencies (feature branch) |
| [E.6I native field validation](E6I_NATIVE_FIELD_VALIDATION.md) | Shared publication guard, opt-in bounded callback observations and limited hardware regression |
| [E.6I callback reuse audit](E6I_CALLBACK_REUSE_AUDIT.md) | Cross-image exact-prefix comparison and native owner availability; no new callback admitted |
| [E.6I native model registration](E6I_NATIVE_MODEL_REGISTRATION.md) | Existing A5 native callback ABI correction using the shared A7 thunk; no new FZ interaction |
| [E.6I ATOLM reference review](E6I_ATOLM_REFERENCE_REVIEW.md) | Public source and symbol-table coverage for the unresolved FZ dependencies |
| [Building Lagi](BUILDING.md) | Current CMake defaults, Windows paths and build commands |
| [Architecture](ARCHITECTURE.md) | Ownership between Azel, Lagi and Neptune |
| [Neptune renderer](NEPTUNE_RENDERER.md) | Shared rendering and presentation systems |
| [Graphics optimization ledger](GRAPHICS_OPTIMIZATION_LEDGER.md) | Read before tuning: past experiments, visual parity, measured gains, rejected attempts and pending device tests |
| [PowerVR graphics standard](NEPTUNE_POWERVR_GRAPHICS_STANDARD.md) | Required SGX543MP4+ precision, MAD, shader, bandwidth and GXM review rules for all graphics work |
| [Berserks: Disc 1](BERSERKS_DISC1.md) | Proficiency tables, item IDs, native effect dependencies |
| [Battle effects recovery](BATTLE_EFFECTS_RECOVERY.md) | Missing effect producers and shared services |
| [Camp visual handoff](CAMP_VISUAL_HANDOFF_2026_11_24.md) | Verified Gash fix, nighttime lighting, embers, circle blending and shadow ordering |
| [Green Oasis handoff](GREEN_OASIS_HANDOFF_2026_11_23.md) | Work-to-home baseline, fixes, Hopper routes and Vita retest |
| [Garil shared parity](GARIL_SHARED_PARITY.md) | Original A5, Scatter, escape and WEAK reticule work |
| [SCSP DSP translator](SCSP_DSP_TRANSLATOR.md) | Native DSP implementation and fallback modes |
| [Disc selection](DISC_SELECTION_FRONTEND.md) | Four-disc selector and mounted game resources |

## Engineering history

The detailed [battle bring-up](BATTLE_MODE_BRINGUP.md), [battle acceptance](BATTLE_ACCEPTANCE_2026_10_20.md), [graphics handoff](BATTLE_GRAPHICS_HANDOFF.md), [combat performance](COMBAT_PERFORMANCE.md), [flight bring-up](FLIGHT_MODE_BRINGUP.md), [world-map handoff](WORLD_MAP_HANDOFF.md), [work-machine notes](WORLD_MAP_WORK_BUILD.md) and [first-section cleanup](FIRST_SECTION_CLEANUP.md) preserve source addresses, tests and earlier decisions.

Other files in this directory document individual audio, cinematics, menus, lighting, rendering and save-system changes. Their dated measurements and branch names are part of that history. The current [status](STATUS.md) and [build guide](BUILDING.md) are the sources for today's working baseline.

Our evidence has three levels: original disc/source behavior, host/build verification, and actual Vita hardware results. They are not interchangeable.

**Azel decides. Lagi services. Neptune renders.**
