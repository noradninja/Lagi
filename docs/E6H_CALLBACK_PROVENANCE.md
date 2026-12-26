# E.6H callback provenance and platform handoff

> **E.6H.14–16 architecture clarification:** This is historical evidence. Any reference below to an execution backend or source-program execution is not a proposal to run SH-2 instructions on Vita. The production runtime is native ARM only; see [E6H_NATIVE_HANDOFF.md](E6H_NATIVE_HANDOFF.md) for the current dependency gate.

## Source inventory

The pinned upstream field sources register five raw guest addresses. The
source contains no corresponding implemented native symbols for these exact
registrations. In another overlay, the same numerical address 0605A3A4
appears in a comment for unrelated code. Address-only global dispatch is
therefore not an acceptable design.

The two existing transporter callbacks are native function addresses, not
raw guest addresses. They must retain their behavior.

The generic audit tool tools/audit_guest_callback_image.py was exercised on
the user-supplied FLD_A7.PRG (217660 bytes at base 06054000). For every address
below, the entry is aligned and in image, with one aligned pointer literal and
one candidate SH-2 PC-relative long load of that literal.

| Registration source | Guest address |
|---|---|
| a7_beamEmitter.cpp:182 | 06055B74 |
| a7_repairBit.cpp:101 | 0605975A |
| o_fld_a7_common.cpp:450 | 0605A3A4 |
| o_fld_a7_common.cpp:969 | 0605E70A |
| o_fld_a7_common.cpp:1055 | 0605DBB8 |

These candidate references establish provenance, not executed control flow,
function type, valid ABI translation, or availability of a native callback.
The PRG is not distributed in the repository or VPK by this work.

## Shared runtime boundary

The field_callback header exposes prepare_registration, which retains existing
null/native candidates and preserves the raw identity for rejected guests.
An explicit typed NativeBinding can be supplied at a registration site by a
source owner. It must match both the live program image identity and the exact
address; null/guest-valued handlers and absent/mismatched identities fail closed.
The site must supply a trustworthy function pointer and matching lifetime.
This is not a verifier of arbitrary native addresses. It is not an SH-2
executor and there is no global cached mapping or fallback.

Both generated registration paths use the default preparation path. No positive
binding is supplied for the unresolved guest registrations in this phase.
The lock boundary is now guarded as well as publication and consumption, so a
stale target cannot reserve resources or start the action using a guest callback.
The cancellation branch preserves list traversal and the original callback is
retained for diagnostics. Null callbacks retain upstream semantics.

The native runtime contains overlay-specific dispatch of already-supported
routines and data readers for sSaturnPtr, but no general SH-2 execution engine
was identified by the source inventory. Safe execution of supplied guest
programs would require an execution backend and a defined guest memory,
host-call ABI, lifecycle and task ownership contract. Do not treat direct
reinterpretation of Saturn work RAM addresses as that backend.

## Validation

The pure host binding test covers matching and mismatched image/address,
null and guest handler rejection, independent handlers for distinct images,
a native invocation and unchanged native/null registrations. The generated
source test checks registration, publication, lock and pre-reward ordering,
including cancellation traversal. The image scanner test uses only a
synthetic data fixture. Build the Vita Release production candidate before
claiming device readiness.

Underwater protection, mesh appearance/lifetime and the next-area transition
are open. E6H_HARDWARE_EVIDENCE.md records the latest state and effect forwarding
evidence. No gameplay timing, attack selection, story flags, visuals or
renderer changes in this phase, and no guessed callbacks.
