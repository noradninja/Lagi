# E.3K.2 — E022 admission contract

2026-12-08. Development branch only. E.3J hardware acceptance remains the last runtime milestone. The README-only main update does not alter that baseline.

## Implemented

Extend the existing engine-thread E021DispatchGate rather than introduce a competing module manager. Existing E021 phases and numeric values are retained. A Following receipt from the retired E021 owner is consumed exactly once by releaseE022, with the same manager, current status 0C, queued status 0D, idle manager and retired overlay. enterE022 checks current status 0D, town 0A, sub-index 00 and TWN_E022.PRG. bindE022Owner records the actual owner identity only after caller verifies direct scheduler parentage and absence of existing children. Foreign manager calls cannot consume or poison the receipt. Invalid route or owner on the authenticated manager enters terminal E022Failed; no retry, success, or fallback Camp transition is manufactured. E021 fail() cannot overwrite E022 phases.

This is a contract, not a live scheduler adapter: the boolean scheduler facts must be established by native callers, not hard-coded. No new loader call, native town owner, teardown success receipt, story-bit mutation or Camp dispatch is wired in. The existing E021 module dispatch continues to hold status 0D. Do not activate E022 yet.

## Host verification

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_dispatch_gate_test.cpp -o /tmp/e022_dispatch_gate_test
/tmp/e022_dispatch_gate_test
```

Passed locally, with exact Git blob identities matching the committed header and fixture. Tests cover original queue/release/enter/retire/following sequence, missing E021 receipt, mismatched manager/status, incomplete teardown evidence, duplicate release/entry/binding, invalid town/sub/file, null or foreign ownership, and terminal failure. This is not a whole-engine regression, Vita build/link, or device test.

## Next implementation

Trace and map E022 scene-specific startup callbacks and slot-zero model ownership from the original overlay; establish the actual E022 owner with resource acquisition, script/audio/display lifetimes, and two-pass scheduler retirement. Only then wire release/enter/bind to the real module and town dispatch, requiring authentic scheduler evidence. Add boundary tests for cancellation and cleanup, and preserve the E021 loader hold until all activation prerequisites are met. The original status 0D exit and Camp 58 route remain traced, not enabled. See E022_SEQUENCE_TRACE.md.

No hardware test requested at this checkpoint.
