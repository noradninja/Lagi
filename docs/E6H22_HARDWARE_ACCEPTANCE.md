# E.6H.22 — hardware acceptance and Disc 1 progression frontier

Date: 2026-12-30. Tested revision: `9b1834575dd95690e7c88cc6f322c0af493dacdc`
(E.6H.21D, Forbidden Zone enabled, diagnostic Release). The tester explicitly
confirms returning-key travel audio and Garil battle controls are corrected.
No new video was available. Preserve the distinction between device
observations, trace arithmetic, native build checks and visual parity.

## Capture inventory

| Log | Lines | Bytes | Scope |
| --- | ---: | ---: | --- |
| 6h21dfzlagi.log | 2,833 | 367,076 | FZ field and first key return |
| 6h21dfz_battlelagi.log | 11,714 | 1,769,511 | FZ field, ordinary battles and final key-return path |
| 6h21garillagi.log | 6,393 | 1,205,371 | Two Garil encounters, overlay 1 sub 15 |

The raw device logs are retained by the tester, not committed or packaged.

## Accepted runtime fixes

- Sound counter: eight outgoing empty releases remain zero. The returning
  gate sees zero; start is requested and acquisition goes 0 -> 1. The
  completion releases 1 -> 0, stops travel audio and requests arrival
  audio. Field log lines 2284–2800. The longer FZ log includes eight
  return requests and overlapping owners (1 -> 2 -> 1 -> 0, lines
  9609–9723). The tester confirms audible return travel.
- Garil target readiness: same sub 15 encounter as the previous softlock.
  Three empty -> positive count pairs, lines 3143/3155, 4759/4765,
  6249/6254 (0 -> 3, 0 -> 1, 0 -> 1). Two battles reach the result
  service (4824, 6302) and restore the field palette (4905, 6367).
  The tester confirms controls restored. Separate direct special-weapon
  substate route is outside this acceptance.

## Ordinary battles and rendering evidence

- FZ: four sub 2 and two sub 3 encounters; 32 distinct meter credits
  across six battles. Six result awards and six palette restoration paths.
  Total base XP 622, rated XP 718, Dyne 616; XP 1382 -> 2100, levels
  7 -> 9. Garil: 12 credits across two battles, base XP 720,
  rated XP 791, Dyne 600; XP 1382 -> 2173, levels 7 -> 10. Credited
  amounts reconcile with the result log; this is not authored balance proof.
- Target service: 458 FZ and 1242 Garil observations; all 1700 agree
  with existing arithmetic. Every observed high quadrant-mask nibble
  is f; no directional WEAK acceptance. 53 FZ and 1011 Garil radar
  events; both Garil captures remain under the per-encounter radar budget
  (645 and 366). Suppression summaries account for 13,236 repeats.
- Sub 3: each capture has only actor 1 entering the adapter's submerged
  state, 43 formation updates before emergence, and a mesh request.
  The target-state evidence does not prove correct protection throughout
  the submerged interval or other actors' behavior. Do not tune the
  provisional adapter to match guesses.
- 232 mesh-bearing submissions match the appended model/generation/count
  multiset. 28 splash animations naturally finish (16 frames, 32 cycle
  ticks, 33 updates including initial tick). These are observed runtime
  lifecycles, not authored formation/effect durations or visual acceptance.

## Current progression gate

The longer FZ capture records all eight return movements at the sound
boundary and both camera paths ending naturally (450 ticks at line 2796;
600 ticks at 11541). The last path reads the existing audio resource
(11412). No center encounter or post-transporter handoff is captured.
The completion of the eight return movements and final camera path is
the current validated progression frontier, not proof of central activation.

The FZ logs still contain the unavailable native field-model callback
registration implicated in the earlier crash (field line 963; battle
line 981). Retain the fail-closed registration/publication/lock/dispatch
guards. The existing typed native transporter bindings are distinct from
the five unavailable registrations; see E6H_NATIVE_MODEL_CALLBACK.md and
E6H_NATIVE_FIELD_INTERFACE.md. Keep unverified center progression guarded.

## Deferred performance

Six FZ entry intervals peak around 1.69–1.70 s and two Garil entries
around 1.87–1.89 s, recovering afterward. Loading and audio starvation
remain plausible but not conclusively attributed. Preserve the previous
steady-state renderer baseline and profile entry separately.

## Merge and E.6I

The merge incorporates main's licensing/compliance commit without
overwriting the validated runtime changes. Combined Release build passed;
native-runtime boundary audit: 375 compile entries, 65 VPK entries,
matching SELF, no host diagnostics. All 11 package license/notice files
match the main commit's bytes; embedded legacy notice symbol present.
The combined tree is build-validated, not newly device-validated.

E.6I is the next integration readiness pass: retain existing guard
semantics, audit verified native bindings and the central activation
and downstream dependencies separately, and only request hardware
validation when a meaningful supported native change is ready.
