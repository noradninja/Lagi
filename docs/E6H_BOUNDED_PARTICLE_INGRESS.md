# E.6H.19C — Shared bounded PRG animated-quad ingress

The production native initVdp1Quad reader formerly scanned until a terminal
record with no explicit image, full-record, address-arithmetic, or animation
index-width validation. Existing readSaturn helpers rely on assertions which
are not sufficient to bound malformed input in a Release build. The native
animated quad state has an eight-bit frame index, so a valid sequence cannot
contain more than 256 frames for that consumer.

Preflight the immutable loaded image before reusing the existing decoder.
Reject missing images, addresses outside the loaded image, incomplete records,
unterminated tables within 256 frames, and addresses that cannot safely be
stepped through the native signed sSaturnPtr offset. Preserve every decoded
field and terminal comparison; no altered timing, dimensions, colors or
material flags. Reserve the validated vector size. Reject an empty/null
animation list in the shared field particle pool and battle particle creator
before allocation/publication. Otherwise a never-advancing invalid sequence
could hold a slot/task indefinitely. Rejection is not successful gameplay.

The shared native decoder and already-connected immutable PRG records remain
the source of particle frame data. No new original game logic, program
execution, record bytes, visual assets or effect requests are introduced.

## Verification

MSVC differential of production reader against existing reader: 256 synthetic
valid sequences (1–256 frames), all fields identical; missing image, invalid
address, truncated or unterminated sequence, index overflow and signed-address
overflow fail closed. The existing generated pool fixture passes 30,000
retire/reuse cycles, owner/pool teardown, allocation failure, and new null/empty
descriptor rejection before allocation.

Local user-supplied Disc 1 data: 14 existing direct record references passed
both extent and native field-for-field differential checks (five FLD_A7,
two BTL_A7, seven BTL_A3). Counts reflect the existing update service's
per-frame delay + 1; they are cycle lengths, not the duration of actor states
or proof of effect scheduling.

| Existing source | Number checked | Frames | Cycle ticks |
| --- | ---: | --- | --- |
| FLD_A7 | 5 | 16,16,42,16,16 | 32,32,84,32,32 |
| BTL_A7 | 2 | 16,14 | 32,28 |
| BTL_A3 | 7 | 16,10,10,10,24,12,11 | 32,20,20,20,48,24,22 |

The existing battle splash table validates as 16 frames / 32 cycle ticks,
consistent with the E.6G 33 updates including the initial update. This is
not evidence for an authored dive or intruder VFX activation frequency.
The stream is sampled and the remaining owner dependencies have not changed.

Host test: run tests/battle_quad_reader_test.ps1 from MSVC developer prompt.
Its resulting test.exe optionally takes a locally supplied program image,
base address, and one or more record addresses. The test prints metadata only.
Run tests/field_particle_lifetime_test.py from the same environment.

Generated factory guards, native callback guards/cache forwarding and E.6F/G
offline log parsers pass. Release Vita build and native link/VPK audit pass
(374 compile entries, 54 checked VPK entries, no host diagnostic dependency).
Short device regression of cache lifetime, field particles, battle splash,
and the E.6H.18 transporter callback forwarding is appropriate. Existing
five unavailable field callbacks must remain guarded. Do not claim restored
dive/protection, persistent intruder effect or next-area progression.
