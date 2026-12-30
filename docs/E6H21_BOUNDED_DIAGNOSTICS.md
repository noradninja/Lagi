# E.6H.21D - bounded per-encounter shared service diagnostics

E.6H.20C Garil capture: 768 radar events (384 Safety and 384 Danger)
exhausted the process budget at line 5689, well before the final
state-machine transition. FZ capture: only 10 radar events, all four
logical quadrants, 148 shared target observations. Garil: 333 shared
target observations. All 481 observations agree with the existing
shared eligibility arithmetic; restrictive target masks and enemy
relative facing were not established in these runs.

Optional LAGI_NATIVE_QUADRANT_TRACE:
- Radar: retain first distinct publication signatures per observed
  mode/submode/quadrant context (32 slots; bounded); record the number
  suppressed by the previous context on the next emitted event.
  Identical alternating publications cannot exhaust the budget in one
  steady context. Reset the 768-event budget at native engine init.
  This is a sampled diagnostic, not a complete sequence recorder.
- Target audit: reset the 2048-event budget at native registry init.
- NativeGunReadiness: log actual published count, selected index and
  active check on entry to selection and on changes, up to 128 per
  battle. This complements the older limited mode trace and is a
  read-only observation. No changes to gameplay, radar assignments,
  weak-point eligibility, camera or task ownership.

Host checks: native_radar_audit_filter_test (768 alternating events ->
4 emitted, context change, reset, capacity), native_quadrant_observation,
battle_weak_marker_quadrant tests PASS. Generated-source check ON/OFF
PASS; gun selection extraction still passes in both configurations.
ON Vita Release final VPK build PASS. OFF generated source checked;
no full OFF Vita rebuild performed. Device confirmation pending.

Validation: capture field transport departure/return, the Garil
encounter which previously lost control, and separate FZ encounters
including four-quadrant observations and effects if naturally present.
Do not infer missing authored behavior from logs alone. Transition
stall profiling remains a separate follow-up.
