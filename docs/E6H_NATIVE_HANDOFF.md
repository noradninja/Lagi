# E.6H.14–16: native ARM boundary and next dependency gate

## Architectural decision (Josh, 26 December 2026)

Lagi remains a native ARM runtime, not a hybrid SH-2 execution environment.
E.6H.6–13 was an exploratory diagnostic, not a native implementation.
Its source is preserved byte-for-byte at the move boundary under
`tools/guest_runtime/` and is guarded against Vita compilation. The startup
probe and its CMake flag and checklist are retired. Do not distribute the old
probe VPK as a candidate for this branch. Previous offline PRG findings remain
historical evidence only; do not infer callable ABI or missing gameplay logic.

No gameplay, rendering, audio, data readers, field interaction safety guards,
or effect parameters were modified by the boundary correction. The main
translation unit, Vita CMake target and production profile now match their
E.6H.5 contents. The synthetic host tests and diagnostic sources remain
separate from device code.

## Verification

* Release Ninja build with the production profile and
  `LAGI_FORBIDDEN_ZONE=ON`, after clearing the retired probe option: PASS.
* Vita toolchain explicitly rejects a host diagnostic include: PASS.
* `tests/native_runtime_boundary_test.py`: 374 compile database entries,
  Ninja compile/link graph, unstripped ELF symbols, absence of the startup
  probe string, 54 VPK archive entries and exact SELF/eboot equality: PASS.
  No stale on-disk object was treated as an actual link dependency.
* Host synthetic memory/CPU/call/record/selftest/CLI suite: PASS.
* Native field callback unit and generated registration/guard tests: PASS.
* Offline image provenance, native-effect forwarding and E.6F/E.6G log
  parser tests: PASS.
* No device performance measurement is claimed. There is no reason to run
  the obsolete synthetic ARM probe, which did not exercise gameplay.

## E.6H.16: ownership review

Previous evidence is in E6H_CALLBACK_PROVENANCE.md, E6H_HARDWARE_EVIDENCE.md,
E6F_SOURCE_OWNERSHIP_AUDIT.md and E6G_FIELD_CALLBACK_LIGHTING.md. Do not repeat
the zero-context diagnostic calls or treat address identity as proof of a
native handler. The previous limited immutable-image observations established
image provenance and missing object context, not an executable native contract.

| Boundary | Current evidence | Requirement for a later native change |
| --- | --- | --- |
| Native field callback registration | Shared registration, publication, lock and consumption guards remain; generated source and unit tests pass. Existing native/null callbacks unchanged. | Verified native handler from an authorized source, typed registration tied to owning image and real object lifetime. No raw guest function pointer, fallback or guessed success. |
| Field and transporter state | Existing native transporter camera was device-confirmed, while unresolved field callbacks are guarded. | Preserve native camera and real task ownership; no bypass or forced progression. |
| Formation ownership | Pinned upstream formation file still has unimplemented entity-position and enemy-creation paths. The current integration adapter is provisional, as documented in E.6F. | Native source-owned formation/actor interfaces and authoritative handler availability. Do not tune the adapter or infer scheduling/protection state. |
| Mesh forwarding | Previous E.6G capture reconciled 204 mesh-bearing submissions with append samples. The native forwarding audit's negative fixtures still pass. | Accept actual source-owned draw requests; investigate transmission or visibility only if independently demonstrated. Not evidence of continuous effect lifetime. |
| Particles and timing | Prior observed updates were adapter events and existing shared particle task counts, not authored timing for missing behavior. | Preserve existing native particle lifecycle and only change timing when the source-owned task establishes it. |
| Static Saturn data | Native data readers and platform services are still compiled; these are not instruction execution. | Continue bounded data access, typed native APIs and service reuse. |

There is no verified positive native binding for the unresolved registrations,
and no complete native source-owned formation implementation currently
available in the pinned source. The next gameplay checkpoint is blocked on
those interfaces/implementations, not CPU/GPU performance or a missing guest
interpreter. No additional device test is requested solely for these changes.

Do not use this document to claim sky-targeting, underwater protection,
persistent detection effects or next-area entry are restored. Continue from
the existing E.6G validated baseline and integrate only supported native
services, without replicating unavailable game-specific logic or replacing it
with placeholders.
