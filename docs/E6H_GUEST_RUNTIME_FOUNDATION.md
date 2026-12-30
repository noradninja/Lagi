# E.6H.6-12: generic guest compatibility foundation

> **Historical record, superseded by E.6H.14.** The diagnostic code is now host-only under tools/guest_runtime. The Vita startup probe and its hardware gate have been retired. No guest execution is permitted in the native runtime. The ARM gate section below records a discarded experiment, not current build or test instructions.

## Scope / ground truth

This is a bounded functional SH-2 subset, not a complete Saturn CPU emulator.
The instruction contract is grounded in Renesas SH-1/SH-2/SH-DSP Software
Manual, REJ09B0171-0500, rev 5 (2004), instruction set and descriptions:

https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual

Sections 6.1.7-13, 6.1.25-26 and the data transfer / arithmetic descriptions
establish relative and indirect branch, link and delay-slot behavior, operand
widths, sign extension and T-bit semantics. For the restricted scalar ABI,
Renesas compiler application note on efficient programming techniques
(section 4, register use) describes R4-R7 parameters and R0-R3 work registers:

https://www.renesas.com/en/document/apn/sh-compiler-application-note-2-compiler-use-guide-efficient-programming-techniques

No claim is made that the guest call ABI for any particular existing interaction
has been established; no exception, MMIO, interrupt or timing behavior is
emulated. PC-relative loads in a branch slot are explicitly unsupported.
Unsupported instructions, access faults and budget overrun are never success.

## Architecture

* Memory: disjoint, owned BE regions, R/RX/RW only, 16 regions and 4 MiB cap,
  naturally aligned fetch/load/store, no crossing region or wrapping span.
  Copies never alias native object memory.
* CPU: portable register/ALU, branches/delay slots and stack save/restore
  subset. Delayed targets latch before the slot. No host calls.
* CallSession: private memory copy, explicit image/generation and unique call
  ID, scalar inputs R4-R7, max 100000 work units and 64 service requests,
  stack/callee-saved register validation, sentinel return. A declared service
  suspends only after a completed call transfer and requires an exact request
  match to return a scalar value. No external host effects, no service
  implemented automatically.
* Record marshalling: explicit offsets, widths, directions, validated guest
  pointer spans and bounds, no native struct memcpy. Stage all inputs before
  writing; collect only after a valid return, validate all fields before
  publishing output values. Caller is still responsible for semantic
  validation and transactional commitment to native objects.

## Offline probe on the supplied data

The local-only probe maps immutable executable bytes and private stack
(64 KiB at 10000000). No arguments, actual object layout, shared global state,
service mappings, writes to disc or application state. This is a diagnostic
run, NOT a valid invocation of the five game callbacks.

FLD_A7.PRG at 06054000, 217660 bytes; 1ST_READ.PRG at 06006000,
253650 bytes (base corroborated by BATTLE_GRAPHICS_HANDOFF.md).
Budget 10000. No game program data added to source or VPK.

| Entry | Overlay only retired / first fault | With main image retired / first fault |
|---|---|---|
| 06055B74 | 4 / unmapped 00000058 | 4 / unmapped 00000058 |
| 0605975A | 5 / unmapped 00000054 | 5 / unmapped 00000054 |
| 0605A3A4 | 15 / unmapped 060117F0 | 17 / unmapped 0604AB8C |
| 0605E70A | 8 / unmapped 060117F0 | 10 / unmapped 0604AB8C |
| 0605DBB8 | 6 / unmapped 00000038 | 6 / unmapped 00000038 |

The shared-image mapping allows two probes to advance into the main image.
The other low-address faults are consistent with absent object context. They
do not establish field meanings or authorize null-object execution.
No callback returns successfully; no unsupported opcode reached before these
faults in this limited capture. For any live handoff, the authoritative
runtime must provide real guest state, a verified ABI and service contracts.
Do not construct arbitrary object records, force progression or alter effects.

## ARM gate

LAGI_GUEST_COMPAT_PROBE=ON runs a one-shot ORIGINAL synthetic fixture after
platform init, before the disc selector. Default OFF. This exercises BE
memory, scalar service suspension and exact identity/reply checks, completed
output marshalling, fault isolation and a 16384 instruction budget loop.
The same fixture passes host Release with NDEBUG.

Expected log:
[GuestCompatProbe] passed=1F expected=1F serviceInstructions=8 loopInstructions=16384 elapsedUs=<device value> result=pass

Time includes fixture setup and memory copies. It is not a game performance
benchmark, nor a claim of timing parity. This gate tests ARM portability,
not game behavior. Live field registration/locking/consumption remain
guarded; sky lasers are still unavailable and underwater/detection behavior
is unchanged. Do not require a new full-area playthrough to pass this gate.
Start existing save and verify ordinary field/battle baseline only.

Run repeatable host tests with tests/guest_runtime_test.ps1 under the MSVC
developer environment. The opt-in VPK is built using the production profile,
Release, LAGI_FORBIDDEN_ZONE=ON and LAGI_GUEST_COMPAT_PROBE=ON.
