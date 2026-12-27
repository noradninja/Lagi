# E.6H.18 — Explicit native model callback forwarding

## Scope

The field interaction dispatcher invokes `void(*)(p_workArea, sLCSTarget*)`.
Two already-implemented Forbidden Zone transporter model registrations erased
different native handler signatures into void* and relied on a mismatched
function-pointer call. This is an ABI/interface issue, not missing gameplay.

Use an exact dispatcher-signature native forwarding thunk at these two
registration sites. Pass the actual task base pointer, not an assumed
zero-offset derived pointer. Forward directly to the existing native handler,
with its declared argument list (one or two arguments) and original model
pointer, without altering its body or selecting a different handler.

The thunk performs no address lookup, guest instruction execution, state
updates of its own, allocation, timing simulation, renderer work, or
progression changes. No new per-frame work is introduced. It is instantiated
only when a source-owned handler is present. The original task/context must
remain alive and be the actual object registered; this is not a lifecycle
manager or cure for all pre-existing type aliasing in the shared target list.

The five unresolved raw guest model registrations remain unchanged and
guarded. No replacement handler was invented.

## Acceptance

- MSVC host fixture: exact one/two-argument native forwarding, actual derived
  base-subobject pointer adjustment, context pointer round-trip, and negative
  compile tests (incompatible/null handler): PASS.
- Generated source checks: exactly two typed forwarders and all five
  unresolved registrations unchanged: PASS.
- Existing callback boundary unit and generated guard tests: PASS.
- Release Forbidden Zone Vita compile/link: PASS. Both exact-signature
  forwarding symbols are present in unstripped linked ELF.
- Native execution boundary: 374 compile entries, no host-only interpreter
  code, valid 54-entry VPK with matching SELF: PASS.

Host test: from an MSVC developer environment run
`powershell -ExecutionPolicy Bypass -File tests/native_model_callback_test.ps1`.
Follow with `python tests/native_model_callback_generated_test.py BUILD/azel_upstream extern/Azel/AzelLib`
after configuring the Vita build.

The two existing transporter interactions need device regression before
claiming hardware acceptance of this change. This is not a restoration of
sky-laser targeting or a new area enablement. Preserve the accepted baseline;
do not force a full area test for a typed forwarding change alone.
