# E.6I.3B - shared native model registration

Base: E.6I.3A (`3c192ee`). The earlier owner/provenance audit found no new
native implementation for the five unresolved A7 registrations. This pass
addresses a separate, concrete native ABI issue in already-supported A5
field owners, not a translation of missing game behavior.

## Registration contract

The common native dispatcher calls `void(*)(p_workArea, sLCSTarget*)`.
Existing A5 model initializers erased the concrete callback to `void*`,
and erased the concrete owner directly to `void*`. A function-pointer cast
does not change the function signature. That left native dispatch calling
through an incompatible type, including three one-argument handlers.
A7's two already-native transporter sites have used `NativeModelThunk`
since E.6H.18. Reuse it in A5 instead of adding a second callback mechanism.

| Existing A5 owner | Existing native handler | Real arguments |
| --- | --- | --- |
| sA5ExitTriggerEntity | a5ExitTrigger_contextCallback | Owner |
| sA5SandfallEntity | a5SandfallEntity_discoveryCallback | Owner, model context |
| sA5SandWorm | a5_sandWorm_renderContextHook | Owner |
| sA5SceneryEntity | a5SceneryEntity_contextCallback | Owner |

The registration now supplies the actual native base-subobject pointer and
the correctly typed entry thunk. The thunk calls the same native function
with its exact declared arguments and adjusts the owner back to its real
type. Only the generated registration prefix changes. The context storage,
handler bodies, trailing initializer arguments, task scheduling, and
upstream source pin remain unchanged. No lifecycle or aliasing guarantees
beyond the existing model context contract are implied. No trace, global
registry, per-frame lookup, allocation, or new gameplay logic is added.
A3's existing direct LCS registrations already use the dispatcher signature.

The generation pass uses one exact source anchor per A5 owner; an absent
or repeated anchor fails configuration. The generated-source test verifies
that all four point to their own existing handlers and preserve the rest of
the initializer call, and that the two A7 typed forwarders and five raw A7
registrations remain as before. Neither a null callback nor any unresolved
guest callback is promoted to a different native handler.

## Verification

- Host native callback fixture: calling one/two arguments, adjusted base
  subobject, observer budget, wrong-signature and null-handler rejection.
- Exact source anchor positive/negative fixtures.
- Generated A5 and A7 forwarding checks in diagnostic and production.
- Generated field publication/dispatch boundary checks.
- Vita Release compile/link/SELF/VPK and runtime boundary checks in both
  configurations (375 compile entries, 65 package entries, native-only
  link, and matching packaged SELF).

## Remaining gate

The A5 changes are a portability/correctness improvement for an existing
native path; no device regression has been performed yet. Include these
four existing A5 interactions in the next meaningful regression pass.
No new Forbidden Zone interaction or battle has been enabled, and no
separate test package is requested. E.6I.3C still requires a genuine native
implementation at each unavailable registration site. Do not infer or
substitute missing callback behavior, or admit the unavailable center
battle factory to clear the progression gate.
