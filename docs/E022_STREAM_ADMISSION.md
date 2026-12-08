# E.3K.2 — E022 stream preflight and borrowed dragon contract

2026-12-08. This is a host-tested preparatory checkpoint. No changes to the live module dispatcher, town owner, audio worker, renderer or Camp transition.

## EPK preflight

include/lagi/e022_epk_preflight.h validates the traced English Disc 1 E022.EPK revision using a 64 KiB packet buffer and the existing E021 model hierarchy validator. It checks 3,500,208 bytes, 2,257 packets, 1,944 frame packets (3,888 ticks versus header total 3,890), 9,752 nested commands, 7,776 pose updates, 16 subtitle set and 16 clear commands, and the three model allocations. The largest actual packet is 34,564 bytes. The font packet is 740 bytes with 22 glyphs. The audio stream contains 309 PCM packets, 856,872 samples and four packets with argument FFFFFFFF. Preserve that evidence; this is not proof of the timing semantics of each audio marker. The preflight is not a hash verification of every media byte and is not an interpreter.

## Borrowed model

include/lagi/e022_borrowed_dragon.h records the scene, stream, resource child and persistent model identities. The type-3 decoder consumes 12 bytes per bone (including root translation and rotations), with a nonzero bone count and sufficient pose storage required. The 384-byte payload bounds the reads to 32 bones; this bound does not establish that the currently mounted dragon actually has the authored model topology. Native callers must verify the actual model identity, pose capacity, resource parentage, empty NPC and slot records, and current stream identities. They must stop decoding, clear the slot while the stream is live, mark the child finished, and verify unlink and NPC release before recording retirement. The persistent model must not be freed. Failure blocks a successful receipt; native failure cleanup is still to be implemented. The contract itself performs no pointer dereferences or scheduler mutations.

## Host tests

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_epk_preflight_test.cpp -o /tmp/e022-preflight
/tmp/e022-preflight /path/to/E022.EPK
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_borrowed_dragon_test.cpp -o /tmp/e022-dragon
/tmp/e022-dragon
```

Both tests passed locally, including the E022.EPK extracted from the supplied Disc 1 archive. The new header and fixture blob hashes match the locally executed files. The preflight host harness used a verbatim extraction of E021Bytes and e021EpkModel from the fetched shared headers, not a full checkout build. Run these commands in the actual checkout before integrating the adapters. Tests cover original packet acceptance, corrupt headers/font/model pointers/frame commands, truncated streams, forbidden slot-zero allocation, identity mismatch, zero/oversized bone counts, insufficient pose capacity, duplicate binding, detach/finish/unlink ordering and terminal failure.

## Next

Resolve the remaining E022 display/startup and dragon update/draw callbacks; build the native resource child and stream adapters using real scheduler evidence. Extend tests to cover actual cleanup and generation ownership, including cancellation. Only then connect the native E022 owner to the existing admission gate. E021 remains the validated runtime endpoint; E022 loader stays held. No Vita build or hardware validation at this checkpoint.
