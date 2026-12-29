# E.6H.20B — shared radar and target service observations

## Existing validated service contracts

Valley and Garil work uses the shared battle engine and target overlay.
In the pinned native engine, the radar publication services set/clear
three distinct four-bit groups of m1E0_quadrantBitStatus (safety, danger,
attack). Quadrant q corresponds to 1 << q in each group. The target
overlay instead checks 0x80000000 >> q in m50_flags and then writes
the selectable index m5A. Thus the two encodings are deliberately
different. Neither representation establishes an enemy-relative facing
or an enemy-specific decision. A global quadrant reversal would be
unjustified.

The earlier WEAK native eligibility checks are documented in
GARIL_SHARED_PARITY.md (a0c2a30, ordinary marker gates). The ordinary
marker and the selected-target cursor use distinct existing gates;
the selected-target gate additionally uses the selection flag.
Preserve those contracts and their current shared implementations.

## Read-only diagnostic candidate

Opt in with -DLAGI_NATIVE_QUADRANT_TRACE=ON; default OFF. The generated
shared battle engine logs changed radar publications and orbit quadrant
changes, including actual before/after status, request, engine identity,
overlay/subbattle, numeric q, and the two differently encoded bits.
Angle is the shared engine direction angle, not an enemy heading.

The shared target overlay logs its actual registry after the existing
eligibility/selection pass, including target/owner pointers, raw flags,
positive selectable index, registry state, existing eligibility and
selected-marker gate. The observation is not a rendered-pixel assertion.
A fixed diagnostic cache suppresses repeated unchanged eligibility
inputs, and resets on the existing target registry initialization.
Cached pointers are identities only; no dereference after retention.
The audit observes the shared services for any enabled overlay, not
just Forbidden Zone. The 768 and 2048 event budgets are process-local;
restart between long runs or when a capture exhausts the budget.

The engine's actual source assignments, native selection, flags, and
WEAK draw checks are unchanged. No source-owned actor logic has been
invented. Prior data/provenance notes and the unresolved owner gates in
E6H_NATIVE_HANDOFF.md and E6H_NATIVE_FORMATION_SERVICE_AUDIT.md remain
applicable. Do not infer an authored sector rule from these observations.

## Verification

- MSVC: all 65,536 raw status values across 4 indices (262,144
  observations); all 16 target masks, existing selected-marker gate,
  invalid quadrant cases: PASS.
- Existing battle_weak_marker_quadrant_test: PASS.
- Generated-source test: same three native radar publications and four
  eligibility masks, trace placement after index publication: PASS.
- OFF configuration contains neither trace include nor trace call.
- ON configuration and Vita Release build: PASS.

Hardware capture next: short four-quadrant orbit in one previously
validated Valley or Garil battle and one Forbidden Zone battle, each
showing radar and marker state. Log engine values rather than assuming
which numeric index means front or rear. Investigate native source
connections only where evidence identifies a discrepancy.
