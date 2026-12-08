# E.3K.2 — Mounted E022 admission and overlay assembly

The staged E022 overlay factory now combines the prior resource/geometry/EPK preflight and original script ABI contract. No native translation unit, loader or module transition is changed.

## Original script

include/lagi/e022_script_contract.h checks the semantic instruction records in 06054158..060542A4 (including the three intervening return records), opcode, aligned branch destinations, call arities and operands, wait and compare immediates and E022.EPK filename. There are 21 native call sites and 16 distinct target addresses. Four are existing kernel functions (initNPC, updateWorldGrid, playSystemSoundEffect and terminateTown); 12 are overlay functions (six zero-argument, five one-argument and one two-argument). Match Azel townScript.cpp's kernel-first dispatch and resident pointer-map priority, rather than accepting address-only matches. A candidate with missing/null/shadowed or surplus callbacks is rejected. This is a read-only contract, not a substitute interpreter.

The existing camera and dragon binders supply four local callbacks. Eight still require production implementations: open 06057444, configure 06058420, start 0605746C, suspend 060569AC, done 0605748E, remaining 060574CC, close 06057504, restore 060569BA. They are explicit required typed function pointers in E022ScriptServices; none defaults to a successful stub. The shared kernel terminateTown at 0603011E immediately marks the town task finished and closes files; the future E022-specific interception must route it into coordinated owner teardown. The current ABI check does not prove that interception exists or that a supplied callback implements the original semantics.

## Mounted admission and overlay

The new read-only mounted adapter checks Disc 1 and the original PRG, four startup resources, two background resources and E022.EPK. It combines the earlier startup, grid, background, script and EPK structural validators. A scoped handle and existing 64 KiB read-ahead window keep the EPK read bounded; the 3,500,208-byte stream needs 54 underlying block reads in the fixture. The separate packet scratch is 64 KiB. No complete EPK allocation. Audio bank/sequence validation is a separate unresolved startup dependency, not covered by these eight resource checks. The structural validation is not cryptographic verification of all contents.

The staged concrete sTownOverlay factory loads the normal native overlay, verifies its bytes against the just-admitted mounted overlay, constructs the candidate map and calls readTownSetup for the original setup at 0605E008. It retains the overlay and decoded setup for process lifetime, as in E021, rejects modified mounted bytes and refuses to rebuild the map while that overlay is current. It does not assign gCurrentTownOverlay or start tasks. Unknown dynamic object factories are unsupported; the authored entry uses initNPC(0), and environment targets are positions consumed by readTownGridSetup, not dynamic object definitions. Any future dynamic object path must be traced, not stubbed.

## Host validation

Executed locally with C++17, -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie:

- tests/e022_script_contract_test.cpp against original TWN_E022.PRG: PASS. Mutates each opcode, call arity, argument/target byte, branch target byte and wait/compare operand byte; checks missing/null/shadowed/surplus callbacks.
- tests/e022_mounted_admission_test.cpp against extracted Disc 1: PASS. Rejects wrong disc, unmounted disc, each of eight missing resources, wrong background size and injected I/O failure at each of 54 sequential block reads; all opened handles closed and prior summary/PRG bytes preserved. The local harness uses exact prior E022 validator/read-window files (Git blob hashes checked) and an extraction of the shared E021Bytes/e021EpkModel declarations, not a full checkout build.
- tests/e022_overlay_test.cpp against original TWN_E022.PRG: PASS. Includes actual staged overlay adapter with representative native overlay/map interfaces and controlled callbacks/preflight. Rejects changed/missing data, absent service, kernel shadow and current overlay; 100 repeated preparations reuse one decoded setup. This does not execute the native scene or test the real missing callbacks.

All eight new implementation/test files were fetched after commit and their blob hashes matched the locally compiled files. No Vita build or hardware validation.

Next: implement the eight actual stream/main-logic services, E022 startup audio, guarded kernel exit and fault containment, then connect the native owner, teardown and generated translation unit before activation. Main unchanged.
