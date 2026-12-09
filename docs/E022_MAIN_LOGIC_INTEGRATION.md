# E.3K — E022 main logic and native entry composition

2026-12-08. Follow-on to d3e2d71. No dispatcher activation.

## Trace and scope

Original E022 creator 06054C78 selects definition 0605E608 (Init 06054C82, Update 06054CFA, Draw 060563F4, no Delete). Update conditionally updates the grid from a walking Edge, calls local input 06054D6E and flags 06054E84, conditionally selects the camera callback 06054F44, calls the selected callback, sets the up vector, clears input flags and invokes local auto-walk 06056C10. This top-level sequence matches the supplied Azel shared main-logic routine. The local input/flags, camera-mode and debug paths are not asserted to be fully equivalent.

Draw calculates the extended camera target and invokes resident 060074CC, then local LCS draw 0605628A. The latter tests bit 0x10 set and 0x08 clear. Its three sprite descriptors at 0605E630 are different from Ruins; their texture/LUT extents fit COMMON3.CGB. The authored E022 script registers NPCs with flags 0x0F, does not create a walking Edge, and does not unlock input before termination. Thus the noninteractive cinematic path can use Azel's shared Update/Draw under a strict guard. Do not use Ruins descriptors for E022 or manufacture an interactive Camp path. The debug-only path is excluded. The script exit interception must pause these callbacks before normal script completion clears the input lock.

The two dragon position/rotation records at 0605FB04 and 0605FB10 contain 24 zero bytes. A scan of aligned PC-relative longword loads in the actual PRG finds only the two direct references at 0605860C and 06058610 (Draw). This establishes initial values and direct references, not absence of indirect runtime writes. Verify the final transforms on hardware.

## Implementation

The concrete main-logic factory calls startMainLogic only for the authenticated owner and the expected locked-input state. It checks direct-child identity, no walking Edge, original shared callback pair and successful control-service attachment. The generated Update/Draw hooks reject lost ownership, unexpected input unlock, unexpected Edge, unsupported 0x10000000 flag or debug state, latching a fault instead of entering a foreign town's interactive logic. The old bodies and non-E022 paths remain unchanged. The task can retire only after its actual stream subtree has unlinked; disposal provides a sticky failure receipt. These checks depend on the final owner polling the fault and stopping children before script completion.

The new lagiAssembleE022NativeEntry composes the actual stream and control binders, mounted overlay factory, startup audio and main-logic creators and authored entry journal. The scene services TU includes the background, camera, display task, startup audio, mounted admission, overlay and entry implementations, and CMake adds it only under LAGI_E022_BUILD_SERVICES (default OFF). This is real source wiring, not a claim that the generated native sources have compiled or linked. No active owner or module dispatch route calls it yet.

## Executed verification

- python tests/e022_main_logic_trace_test.py /path/to/PDS_Disc_1_contents.zip: PASS against actual original PRG and COMMON3.CGB.
- g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_main_logic_test.cpp -o /tmp/e022-main-logic; /tmp/e022-main-logic: PASS. Representative native task and control interfaces; exact production adapter and shared headers. Covers unauthorized/duplicate creation, unexpected interactive state, overlay change, failed control binding, failed creation, stream-child-first retirement and sticky fault receipt.
- cmake -DAZEL_TOWN_MAIN_LOGIC=/path/to/AzelLib/town/townMainLogic.cpp -P tests/e022_main_logic_callbacks_test.cmake: PASS on actual supplied Azel source. The test removes the two injected guards and compares the entire remaining source, verifying no shared body changes. It does not compile the native TU.

All locally tested new files and the three existing fixture headers matched their Git blob hashes. The composed entry TU was reviewed and committed but not built in this environment (no VitaSDK compiler or full checkout). Remaining: actual scene owner and coordinated teardown, native script interception/fault containment and authenticated status 0D to 58 Camp transition, complete compile/link verification and hardware acceptance. Keep the E022 dispatcher disabled. Main unchanged.
