# E.3K — E022 owner, native termination, teardown and Camp dispatch

2026-12-08. Continuation from 021ed81. All scene services are wired into the opt-in build path; both E022 build-services and activation default OFF. Main remains unchanged. This is a compile-validation candidate, NOT a hardware-validated cinematic.

## Interpreter and owner

The native town interpreter guard checks the authenticated overlay/owner and original script instruction boundaries before each opcode; negative native callback results and scene child faults latch a failure before subsequent comparisons can interpret them as success. Intercept the zero-argument kernel call at original aligned script function address 060542A0, target 0603011E. The ordinary terminateTown marks the owner finished and closes files, so a direct E022 kernel call is rejected. The authored call instead requires natural stream completion and authored closure, restored main-logic callbacks and acknowledged startup audio. Acceptance stops further script execution without synthesizing another script or unlocking input.

The concrete scene owner calls lagiAssembleE022NativeEntry, installs Update/Draw/Delete and a work-area disposer, and polls child faults while running. Failed entry, skip, unsafe cleanup or external status request cannot authorize successful retirement. A successful teardown marks the actual owner finished, Delete clears module ownership, then the disposer verifies actual unlink and idle manager before E022Retired. The module hold survives the Delete-to-unlink interval and unexpected owner disposal.

## Teardown ordering

Freeze script/main-logic callbacks without pausing their subtrees and stop the startup audio child; quiesce the owned stream; wait for its actual disposal, the type-1 actor registry and the borrowed dragon retirement. Stop display/main-logic tasks, finish the remaining scene child tree, wait for actual unlink, then consume display, main-logic, control and script receipts. Drain the worker audio generation after all producers stop. Release DRAM and VDP1 roots only after the child tree is empty, decoded-bundle and actor registries empty, exact allocator-stack identities and no remaining file references. Restore projection and scene-local state/previous overlay. Partial entry uses actual service acquisition identity, not a guessed completion flag. Blocked cleanup retains ownership and may retry; failure never queues Camp. Unexpected partial native stream Init without a valid stream and other unsafe cleanup cases still require native integration validation.

## Original module transition

E022 is admitted only after the authenticated E021 retirement, authored current 0C -> next 0D, idle manager and exact town 0A/sub 0/TWN_E022.PRG. Native town dispatch remains the actual Azel loader. E022 status 0D completion at MAIN 06027CBE..06027D04 changes story bits in order: set 40, clear 107, set 110, set 109, set 7, clear 8. Then queue status 58. Original COMMON.DAT maps 58 to mode 2/selector 2 -> town 0/sub 2/TWN_CAMP.PRG, using loadTown2's original packed-bit update. The Camp receipt is single-use and requires actual E022 owner unlink and idle manager. Direct/debug E022 admission and external status requests during E022 are rejected. No fabricated status or guessed bit updates.

CMake now has LAGI_E022_ACTIVATE (OFF by default), requiring LAGI_E022_BUILD_SERVICES=ON and LAGI_E021_ACTIVATE=ON. It applies the E022 town/module transforms after E021's original dispatch transforms. When activation is OFF the E021 successor remains held as before. Normal build options remain unchanged.

## Executed tests

Locally compiled and run with g++ C++17, -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie:
- tests/e022_script_lifecycle_test.cpp: PASS (owner/overlay identity, negative result, wrong exit PC, missing receipts, duplicate exit, cancellation).
- tests/e022_owner_test.cpp: PASS (actual staged owner source, representative scheduler and controlled entry/teardown services; failed admission, blocked retirement, paused teardown, Delete/unlink separation, external transition rejection).
- tests/e022_camp_gate_test.cpp: PASS (one-shot successor and owner identity/unlink checks).
- tests/e022_teardown_test.cpp: PASS (actual staged adapter with representative scheduler/controlled service receipts and host-only cache fixture at tests/fixtures/e022_teardown; delayed stream/dragon/child/audio retirement, normal/fault/cancel/partial entry, allocator refcount blocking). Local fixture used minimal declarations matching native service APIs, exact entry journal and actor registry; not a whole-engine build.

CMake tests/e022_script_containment_test.cmake: PASS against actual Azel townScript.cpp. tests/e022_dispatch_hooks_test.cmake: PASS against actual Azel town.cpp and moduleManager.cpp, exact E021 dispatch transform (blob matched), reproduced prior owner/Garil anchors, shared hook extracted verbatim. These are text transformations, not compile/link tests. Rechecked original MAIN handler bytes and COMMON.DAT Camp mapping against Disc 1 archive: PASS. All four C++ and two CMake fixtures rerun after final gate changes: PASS. Newly committed test/adapter blobs were checked against local versions.

## Next action: compile validation

The full native VitaSDK toolchain and repository checkout are unavailable here. Native compiler/link compatibility, partial-init cleanup, actual EPK endpoint counters, actor/font/PCM behavior, actual scheduler and resource release, audio/visual parity and Camp gameplay have NOT been validated. No claim of hardware readiness yet. On the existing known-good native E021 build configuration, configure with -DLAGI_E021_ACTIVATE=ON -DLAGI_E022_BUILD_SERVICES=ON -DLAGI_E022_ACTIVATE=ON and compile Lagi.vpk-vpk. This exercises the complete activated route in the compiler. Do not deploy until build/link succeeds and any errors are addressed. Then perform the single intended hardware acceptance run from the pre-Gigralyph save through E021, E022 and Camp, including logs and visual comparison. Main unchanged.
