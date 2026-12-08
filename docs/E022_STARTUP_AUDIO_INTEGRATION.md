# E.3K — E022 startup audio and main-logic initialization

2026-12-08. Continuation from e73f390. E022 dispatcher remains held. Main unchanged.

## Original data evidence

TWN_E022.PRG entry 06054012..2A calls resident 0602B400 with (-1,0) then (0x45,0), and 0602C166 with the scene parent and sound 100. MAIN 0602C166 creates the 8-byte sound work area using 0602FC72 and callback 0602C128, stores the sound ID and default volume 127. 0602C128 waits for loader readiness and sends the sound through 0602B188 with bank argument 1, volume from work area, final argument 0. It is an asynchronous sound task, not an immediate PCM file start.

COMMON.DAT table 0x2152D8 + 0x45*16 = 0x215728 points to bank map 0x215158 and sound configs 0x213C7C, area 0, sound count 3, map count 13. Sound IDs 100/101/102 use original route records 02 00 01 00 / 03 00 00 04 / 03 01 00 04. The 13 map records include two zero entries and eleven named files. The admission helper validates the exact record metadata, original filename pointers, mounted file extents and sound routes without changing the normal sound loader's interpretation of the bank table.

## Worker and startup task

The E022 event producer, worker and independent generation fence reuse the existing SCSP FIFO and 32-bit E021AudioFence primitive, with separate state. E022Prepare loads -1 then 0x45. E022Start submits sound 100 through the worker only after bank 0x45 is ready. The worker acknowledges after the native command queue, pending-sound queue and mailbox are drained. E022Retire is a FIFO/drain fence and waits for cutscene PCM inactive, not an invented fade or bank stop. No successful retirement can be requested until the started acknowledgement; failure/cancellation uses a separate outcome. Existing E021 event handlers unchanged. The shared audio TU now dispatches the new event types and services their acknowledgement in its existing loop.

The staged startup child verifies current scene ownership and mounted bank resources, then enqueues prepare. It retries a full start queue, waits for Started, and disposes through the scheduler. The owner must consume the actual child unlink and worker retirement receipts; no E022 task currently invokes this hook in a live scene. If preparation rejects before acquiring an audio session, the owner must not wait for a nonexistent receipt. If the worker becomes unavailable during retirement, hold/fail rather than advancing. Timed sound 101/102 and dragon cue 11 still use the shared Azel sound path; full in-scene audio and worker interaction need hardware validation after activation.

## Main logic

Original creator 06054C78 loads task definition 0605E608 and calls 0602FB9E. Definition: Init 06054C82, Update 06054CFA, Draw 060563F4, no Delete. The initializer uses shared collision preset routine 0600794C with preset 0 and bounds routine 06007964. Bounds addresses 0605E618 and 0605E624, values (-2867,-2457,-2867) and (2867,2457,2867) in native fixed-point units. Local projection helper 06056BBC calls 06030C18 with 01C71C71 and 0. The opt-in generated main-logic Init adaptation selects the E022 collision records while retaining the E021 and Ruins branches. It deliberately does not alter Update or Draw. The E022 local Update has analogous grid, input, camera and autowalk operations; local Draw calls the shared camera routine and a local LCS/debug path. Their remaining scene-specific behavior must be verified before supplying the native creator hook. No generic fallback is claimed to be full callback parity.

## Actual verification

- python tests/e022_startup_audio_trace_test.py /path/to/PDS_Disc_1_contents.zip: PASS, with original COMMON.DAT, 1ST_READ.PRG, TWN_E022.PRG and all eleven files.
- tests/e022_audio_admission_test.cpp: compiled and run against extracted original files, PASS. Checks all eleven missing-file cases, mutations of each of 16 config bytes, 156 map bytes, 12 sound-route bytes, and truncated COMMON.DAT.
- tests/e022_audio_worker_test.cpp: compiled and run, PASS. Exact staged producer/worker source and representative native worker services; tests FIFO order, bank readiness, queue retry, start, drain/retire, failed bank and cancellation. Not a real SCSP run.
- tests/e022_startup_audio_test.cpp: compiled and run against actual disc resources, PASS. Actual staged task source and representative scheduler/worker APIs; checks owner, missing data, retries, cancellation and failed prepare.
- cmake -DAZEL_TOWN_MAIN_LOGIC=/path/to/AzelLib/town/townMainLogic.cpp -P tests/e022_main_logic_init_test.cmake: PASS against the actual townMainLogic.cpp extracted from supplied Azel-master.zip, applying the E021 transform followed by the E022 transform. Tests source generation, not whole-TU compilation.

All three C++ fixtures used g++ C++17 with -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie. New test and service blobs matched the locally compiled sources. Shared E021 fence and dispatch gate were copied verbatim and matched Git blobs. The audio integration TU itself has not been compiled with VitaSDK; SDK and full checkout remain unavailable in this session.

## Remaining before hardware validation

Resolve the local main-logic Update/Draw and dragon transform writers; connect the real scene owner to startup, display, controls, overlay and stream services; finish failure containment and ordered teardown; activate authenticated E022 dispatch and the original Camp transition. Compile the actual generated native TUs and verify link before requesting a hardware run. Keep LAGI_E022_BUILD_SERVICES off for normal builds until this is ready.
