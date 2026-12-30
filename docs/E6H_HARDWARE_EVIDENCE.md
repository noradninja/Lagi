# E.6H.1: E.6G hardware evidence and remaining integration gates

> **E.6H.14–16 architecture clarification:** This is historical evidence. Any reference below to an execution backend or source-program execution is not a proposal to run SH-2 instructions on Vita. The production runtime is native ARM only; see [E6H_NATIVE_HANDOFF.md](E6H_NATIVE_HANDOFF.md) for the current dependency gate.

Validated device build: 5bc04f3 (feature/forbidden-zone).
Capture: e6glagi.log, 9,941 lines, 1,472,000 bytes (2026-12-26).
Josh reports all tested visual/behavioral checks pass except that sky lasers
are no longer targetable. This is not a full-zone acceptance.

## E.6G accepted baseline

* Eight battle lighting initializations, all map 2 / record 060A8EC4, with
  RGB 1F1F1C and no missing-grid rejection (lines 2084, 3598, 4542, 5483,
  6372, 7273, 8098, 8958). Field clip 0.1875/64 restored after each battle
  from battle clip 0.0375/32. Other arena maps not captured.
* Transporter camera: seven requests, selected path decoded on request 7;
  shared camera task created, traversed keys 0..6 and ended at 600 updates
  (9508..9659). Visual tracking confirmed.
* Eight award ledgers: 43 enemy credits, 824 raw XP, 1153 rated XP, 824 Dyne.
  Each result matches its enemy ledger and credited XP. Cumulative XP
  1382 -> 2535, level 7 -> 11, crossings 1420/1780/2140/2500.
* Callback boundary: line 314, model registration 06055B74 unavailable,
  same address implicated in E.6F crash. No rejection at dispatch.
  The guard has done its job; target availability remains blocked.
* User reports palette and other regression tests acceptable. No explicit
  crash/fatal/exception text in the capture; absence alone is not proof.

## VFX separation

The capture has 105 A7VisualAudit state events (43 initial, 62 changes) and
43 defeat markers. Only one transition into underwater state and one emergence
were recorded (IDs 47/48, actor 0, ages 589/632, 43 formation updates apart).
Thirty wake starts and thirty stops, with observed active segment lengths
91 or 126 formation updates. Those are adapter decisions, not known authored
durations. Neither underwater target protection nor detection persistence is
established by these markers.

All 204 mesh-bearing NativeEffectSubmit records match NativeEffectAppend
records as a multiset of event, model, generation, polygon count and mesh
count. This establishes sampled mesh forwarding, not raster visibility,
depth, or the desired effect lifetime. The event ID is attached at transitions
only. 38 ParticleAudit creates and natural ends: 16 frames / 32 cycle ticks,
33 actual updates including initial tick. Do not tune those values just to
change the visual impression.

The current integration has provisional formation/depth/wake decisions
rather than authoritative callback execution. Do not alter scheduling or
material modes to manufacture expected effects. Maintain the existing visual
and lighting baseline while establishing the source-program execution path.

## Blockers

Sky-laser interaction and the observed missing underwater/detection behavior
require authoritative game program execution or an already-supported,
ABI-correct source handler; raw pointer invocation is not valid integration.
Until the shared runtime supports the necessary calls and state, no fabricated
success, story unlock, callback stub or guessed VFX duration is acceptable.
The next area must not be force-enabled around the transporter gate.
