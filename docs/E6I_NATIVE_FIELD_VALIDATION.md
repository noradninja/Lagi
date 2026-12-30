# E.6I.2 - native field publication and callback observation

Base: E.6I.1 (`4bd0fac`). This is a native platform boundary checkpoint,
not restoration of missing game routines or admission of new encounters.

## E.6I.2A - publication ownership

Both ordinary field interaction targets and field-model render contexts
publish into the shared native LCS target list. The pinned model publisher
read the field/subfield/LCS chain twice and incremented the list count before
its null check. The ordinary publisher also dereferenced that chain before
the assertion. Field deletion explicitly clears the global field pointer.
The shared publication accessor now resolves the chain once; absent field,
subfield, list or target returns before writes. With valid context, the
existing visibility, count, capacity, callback and target registration
operations remain unchanged. This is a null-availability check, not proof
of arbitrary pointer validity or a stale-task lifetime manager.

The host fixture checks every absent chain component, successful resolution,
and subsequent detachment. Generated-source checks establish this gate before
any mutation and verify a single resolution. Existing raw-guest registration,
publication, lock and dispatch guards remain. E.6I.2A commit `4f725b9`.

## E.6I.2B - optional typed callback observation

`LAGI_NATIVE_FIELD_CALLBACK_TRACE` defaults OFF. In an opt-in build, the
already-native typed callback forwarders for the transporter owner and
segment owner record paired entry/return lines at the actual forwarding
boundary. Records include site, process-local serial and the borrowed
owner/context addresses on entry. Each site records at most 64 calls per
process, no per-frame polling, no heap allocation in the trace mechanism,
and no dereference of the observed addresses. The original typed handler
still receives precisely the arguments it previously did even after trace
budget exhaustion. A returning void callback means only that its native
call returned; it does not prove script completion, effect/asset parity or
entry into a downstream encounter.

Production with the option OFF has the unobserved forwarding path and
contains no `[NativeModelCallback]` marker in its linked ELF. No raw callback
is converted into a native candidate by tracing. The five unresolved sites
and separate center overlay remain guarded. E.6I.1 found the latter still
lacks complete native entity factory availability; do not bypass it to force
progression.

## Tests

- Native field callback and missing-owner fixture: PASS.
- Generated field registration, publication, lock, consumption and storage
  boundary checks; exact anchor positive and three negative shapes plus
  empty anchor: PASS.
- Native forwarding fixture: PASS for exact one/two-argument handlers,
  adjusted base pointers and host compile-time rejection of null/wrong type.
  Trace budget fixture confirms two entry/return pairs and three forwarded
  invocations (including one beyond budget).
- Generated forwarding checks with trace OFF and ON: PASS. All five raw
  registrations unchanged in both profiles.
- Release Vita compile/link/SELF/VPK with trace OFF and ON: PASS.
- Native runtime boundary (375 compile entries, 65 package entries,
  exact SELF identity), actual trace marker present only in diagnostic ELF:
  PASS.

## Next device validation (limited regression and diagnostics)

Use a cold application start and an existing backed-up save, with Forbidden
Zone enabled and callback trace ON; keep the latest accepted build available.
Check ordinary field target selection and successful supported interactions
in a previously validated area, then the existing FZ return sequence and
legitimately available native transporter interactions. Retain the original
log. `site=skyTransporter` and `site=skyTransporterSegment` distinguish
actual entry and synchronous return (paired by site and serial). Existing
camera/script sound evidence and `[BattleStartup]` reports remain separate.
Do not force a guarded target or attempt to bypass a white screen. If normal
interaction reaches a blocked transition, record the last visible event,
return to the known-good save/build, and supply the log. A blocked downstream
entry is not a successful progression test. This build does not unlock the
center encounter, restore unavailable field targets or establish authored
formation/VFX behavior. Full progression validation still needs verified
native owner implementations and dependencies.
