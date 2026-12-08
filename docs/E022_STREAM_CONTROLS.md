# E.3K.2 — E022 stream controls and main-logic callbacks

2026-12-08. Staged native control adapters; no generated TU or dispatcher changes. Six of the eight previously unresolved local callback bindings are now supplied by lagiBindE022Controls. The remaining open and close callbacks are deliberately left unset.

## Original behavior

- 06058420 is color-offset selection, not stream metadata configuration. Signed fade-priority comparison at 0605842A controls the two word stores at 06058432 and 06058436. Their offsets 0232 and 0112 identify CLOFSL in the two register banks. The only authored argument is zero.
- 0605746C calls the shared start routine 0600E6B2. 0605748E and 060574CC use the resident state and remaining-position services. The latter divides the remaining position by two, not elapsed time. Reuse Azel townStartCutscenePlayback, townIsCutsceneDone and townGetCutsceneHalfPosition after checking identity, state and metadata. The pre-start sentinel is preserved. The original stream header total is 3890, distinct from 3888 packet ticks.
- 060569AC clears both main-logic callbacks at offsets E8/EC; 060569BA writes the local pair 06054CFA and 060563F4. Capture the actual callback pair installed by the eventual E022 main-logic creator. That creator and the equivalence of its native callbacks still require work. Do not assume sMainLogic::Update/Draw are the original E022 pair.

## Adapter

The owner begins controls after creating the actual main-logic task. The stream factory attaches the real stream in state 2, exact EPK length and direct scheduler parentage. Start requires prior color-offset selection and the validated borrowed-dragon slot. Done and remaining queries reject lost streams, failed state, skip and bad metadata rather than claiming natural completion. The future close service records closure while the original stream task/storage still exist, after state 5, GFS handle closure, no pending read and all actor slots cleared. Only then can the script restore its original native callback pair. This is a control/closure acknowledgment, NOT a natural-end or successful scene receipt. The owner must independently establish stream completion, audio/font and actor retirement and consume the fault latch. No production reset/retry or synthetic Camp transition is installed.

The eventual stream open/close, E022-specific decoder and font/audio lifecycle, main-logic creator, callback failure containment and owner teardown remain outstanding. In particular, returning -1 to the town script is not sufficient failure containment: the remaining-time comparison could treat a negative result as finished. The actual script dispatcher must stop on the sticky fault and intercept terminateTown before activation. The adapter is not yet included in a production TU.

## Verification

Compiled and executed locally with the original TWN_E022.PRG, confirmed byte-for-byte against PDS_Disc_1_contents.zip (SHA-256 b1ae56464f6ac8d7cfea7d2b29efc820c2cbb8e647d2dd96c93e7dce48a8a76d):

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_control_test.cpp -o /tmp/e022-control
/tmp/e022-control /path/to/TWN_E022.PRG
```

Output: E022 stream controls and main-logic callbacks: PASS. The fixture includes the actual staged adapter, uses representative native scheduler/stream interfaces and controlled shared playback callbacks, and checks original fade and callback literals, signed comparison, start ordering/dragon readiness, timing sentinel and 30-tick threshold, stream state query, pending-read/actor rejection on close, callback restoration, foreign callback protection, missing metadata, skip and unexpected stream loss. The three new files and four included existing headers were checked against their committed Git blob hashes. This is not a full native build or a live playback test.

Next: implement actual E022 stream open/close and main-logic creator, then connect native decoder/audio/font and fault/teardown services. Main and E021 unchanged.
