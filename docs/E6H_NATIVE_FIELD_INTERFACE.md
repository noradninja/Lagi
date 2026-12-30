# E.6H.17 — Native field callback interface inventory

Baseline: E.6H.16 / dae50f7, pinned Azel 4cebb24b91ed1499b8754cf992c2fc90dbfb044d.
No new gameplay handler was introduced. No PRG instructions are executed on Vita.

## Native interfaces observed in the pinned source

| Boundary | Native representation | Ownership |
| --- | --- | --- |
| Ordinary interaction target | createLCSTarget takes void(*)(p_workArea, sLCSTarget*) | Caller owns task and embedded target |
| Field model context | initFieldModelRenderContext stores a void* callback and void* parent | Caller owns model context and parent task |
| Publication | Both interfaces publish into the shared interaction target list | Existing field / interaction task |
| Lock and consumption | Shared target and native callback invocation | Existing interaction list service; guard retained |
| Cancellation | Shared removeLCSTarget and owner lifecycle | Existing task and list services |

The native model context and target are distinct C++ types. Actual ARM storage
layouts match at the shared boundary. That is necessary but not sufficient:
matching offsets do not prove legal aliasing, object lifetime, correct handler
type, or semantics of fields with different names. The model registration
currently erases the callback type; different existing native handlers take
different argument lists. A later typed binding must forward exactly to its
source-owned handler rather than assume every function pointer has the same
signature. Do not treat any raw guest address as a callable native pointer.

The existing native transporter handlers are present. The five unavailable
model registrations identified in E6H_CALLBACK_PROVENANCE.md still have no
verified matching native implementation in the pinned source. Do not infer
one by similarity to another field, address identity, or a native service
that happens to expose compatible parameters.

## Build-time enforcement

- Compile the native context-storage contract in the generated translation
  unit against the actual pinned declarations: size, alignment, member
  offsets and sizes, callback storage and true dispatcher signature.
- Require exactly one source anchor per existing safety boundary. Ambiguous,
  missing or empty anchors now fail configuration instead of silently
  applying a patch to the wrong source location.
- These checks have no runtime work, new logging, new targeting policy, or
  changes to the native callbacks.
- The checks do not fix the existing type erasure or prove C++ alias safety.

## Acceptance

Release Vita build with Forbidden Zone on passed against the pinned source.
Existing generated registration, publication, lock and consumption guards
remain in place. The native link boundary audit still passes (374 compile
entries, no host diagnostics, 54 VPK entries). CMake negative fixtures check
missing, duplicate, overlapping and empty source anchors.

No hardware check is required for the compile-time-only E.6H.17 change.
