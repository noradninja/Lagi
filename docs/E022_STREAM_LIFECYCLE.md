# E.3K.2 — E022 native stream open and closure

2026-12-08. Staged engine-thread native adapters, not a live decoder integration. E022 dispatch remains held; no main or E021 runtime changes.

## Native lifecycle

The new include/lagi/native_e022_stream.h and src/integration/lagi_e022_stream.inc supply the two remaining local callback slots in E022ScriptServices via lagiBindE022Stream. The open callback checks authored filename address 060542A5, authenticated E022 scene, exact overlay identity/extent, absence of an existing cutscene and direct scheduler parentage. It uses shared createEPKPlayer (native Init runs synchronously), captures the actual task/stream, installs a concrete disposer and calls the existing control-stream attachment service. It does not replace the EPK loader or parser.

The natural endpoint hook is deliberately distinct from stop: require the owned stream in playback state 4, no skip, exact file length and header frame total, parser-consumed position 3500208, frame frontier 3888 and frame index 3890. The first two frame values are not interchangeable. These are the candidate native counter requirements derived from the existing E021 receipt and original E022 EPK packet extents; verify the actual generated E022 clock/decoder produces these values before enabling. An ordinary stop without this receipt latches failure. No fabricated endpoint is written.

The stop hook handles only its captured stream. First validate actor slot types and owner linkage and the exact recorded subtitle font node/payload. Detach borrowed slot zero using the existing dragon service before retiring streamed actors, stop PCM, clear active subtitle text, unload/free the owned font, mark linked type-1 actor tasks finished, clear entity records and close the native GFS handle. Clear pending read and set terminal state without modifying observed frame counters. Acknowledge closure to the prior control adapter. The authored close request or explicit cancellation then marks the stream task finished; actual disposal provides a separate sticky fault receipt. Cancellation does not provide successful script acceptance. A foreign actor/font or failed dragon detachment blocks resource mutation rather than guessing ownership.

## Integration prerequisites

The adapter is not yet in a production translation unit. The shared townCutscene.cpp native transformations must route the E022 terminal path through lagiE022StreamNaturalEnd before stop and intercept stop with lagiE022StopOwnedStream. Do not fall through to generic stop after an owned E022 rejection; the owner must hold on unsafe cleanup. Natural stop must retain the linked task until the actual script close request (upstream Draw normally marks state 5 finished immediately). Guard Delete for failed/partial Init and make sure the command ring is released exactly once; a null or lost stream after partial creation is not handled by this adapter alone. Native GFS cancellation/closure and pending reads need verification in the real backend; the host fixture only models that service. The native E022 font allocation path must call lagiE022RecordFont with actual node/payload and index. E022 actor allocator admission, type-3 decode guard, PCM packet markers, natural clock behavior and audio drain, and actual font publication are not implemented by this checkpoint. The endpoint/close receipt alone does not establish all actors/fonts were loaded or retired; the eventual owner must also consume the dragon/display/actor retirement receipts and script acceptance, and latch all callback faults. No Camp state is touched.

## Host verification

Executed locally with the exact staged adapter, shared lookup header and other existing contract headers, representative native scheduler/model/stream fields, and controlled GFS, PCM, dragon and control services:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_stream_test.cpp -o /tmp/e022-stream
/tmp/e022-stream
```

Output: E022 stream open, natural-end and closure lifecycle: PASS. Covers authenticated/duplicate/wrong descriptor entry, foreign endpoint, wrong frame frontier, natural stop preserving clock, owned font/PCM/GFS release, borrowed model detachment, actual stream task unlink receipt, foreign actor/font rejection, failed detachment and skip/cancellation. Original E022.EPK was separately scanned locally: 3500208 bytes, 3888 cumulative frame ticks, 3890 header ticks. This is a host fixture, not actual playback, whole-engine compilation or Vita hardware validation. All three newly committed implementation/test files match the locally tested Git blob hashes.

Next: wire native parser admission and lifecycle hooks and address partial Init cleanup before connecting E022 owner or dispatcher. Preserve the E021 runtime baseline.
