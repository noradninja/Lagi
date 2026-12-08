# E.3K.2 — Generated native E022 playback integration

2026-12-08. This checkpoint connects the previously staged stream control, dragon resource, and stream open/close services to the generated native townCutscene.cpp, but does NOT enable E022 dispatch. New independent CMake option LAGI_E022_BUILD_SERVICES defaults OFF and requires LAGI_BATTLE_NATIVE_BUILD. It exists for eventual native compile validation without disturbing the existing hardware-validated E021 route; normal builds do not apply the new transforms.

## Implemented

- Bounded E022PacketView supports wrapped command-ring headers and payloads. E022 frame packets are 872–916 bytes; the decoder checks complete command shapes before dispatching the original Azel camera, animation and VDP2 text functions. Several original subtitle payloads have no trailing NUL; the bounded native payload scratch supplies one.
- The three native type-1 actor allocations use the previously developed checked model/texture allocation and decoded-bundle services, with exact E022 extents and bone counts. E022ActorRegistry records their stream, actor and model identities and releases them at the native actor Delete boundary. Frame dispatch checks those identities, live resource parentage, pose capacity and the separately borrowed type-3 dragon service.
- Header admission checks all 24 original bytes before native in-place endian conversion. Outer packet admission verifies the four initial resource packet positions and later frame/PCM packet shapes. The four FFFFFFFF audio packets retain their payloads and pass through the existing PCM service. No early end or discarded audio solely because of the markers.
- The native 30 Hz clock is limited by actual frame frontier, EOF, and PCM queue drain before the final two header-only ticks. The native endpoint hook observes counters before cleanup. The native E022 stop hook uses the scene-scoped stream adapter; terminal Draw retains the task until the authored close request. Generic townDeleteCutscene is rejected for this scene.
- The original 740-byte/22-glyph font command uses the bounded ring copy, existing font decoder, and actual native font publication/ownership recording. Stream retirement now waits for the type-1 allocation registry to empty rather than assuming a markFinished request is retirement. A failed factory without a task produces a fault receipt rather than an indefinitely pending one.

## Verification

Actual original E022.EPK scanned and used in the new C++17 host fixtures. Locally run with -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie:

- tests/e022_packet_view_test.cpp: PASS — all 1944 frames / 9752 commands, seven representative ring cursors per frame, byte-for-byte payload copying, malformed packet rejection and clock boundary checks.
- tests/e022_native_frame_test.cpp: PASS — exact staged frame adapter with controlled native callback and scheduler interfaces, 1944 camera, 7776 pose, 16 subtitle set and 16 clear calls; actor registry and malformed pose capacity checks.
- tests/e022_live_header_test.cpp: PASS — all 2257 outer packets, 856872 PCM sample frames, four marker packets, all 24 header-byte mutations and each outer opcode mutation.
- tests/e022_stream_test.cpp: PASS after registry/retirement changes — closure waits for actor deletion, rejects foreign actor ownership, retains natural versus failure receipt.
- cmake -P tests/e022_generated_hooks_test.cmake: PASS — both source transformations applied to representative post-E021 source anchor fixture. This tests text anchors and transformation ordering; it is NOT a compile of generated native code or a full CMake configuration.

Locally executed source/test blobs were matched to GitHub after commit. The new code was NOT built with VitaSDK. This environment does not have arm-vita-eabi-g++ and a full checkout; direct git access failed DNS resolution. The opt-in must be compiled with the actual native source tree before activation. Existing source transforms are guarded; no changes to the main branch.

## Still required before hardware acceptance

1. Compile/verify the generated native stream TU and its actual Azel interfaces; test the exact native parser, allocation, font publication and error/partial-Init cleanup paths together. The host fixtures simulate native callbacks. Unexpected recursive deletion and real audio drain remain unverified.
2. Resolve E022 main-logic Init/Update/Draw and the runtime writers of the dragon transforms; implement the real main-logic creator and startup audio (authored bank 45) rather than supplying placeholder hooks.
3. Assemble the E022 overlay, background and camera task adapters and entry owner in the production TU; connect fault containment and intercept the kernel terminateTown callback. Ensure stream/actor/dragon/audio/display cleanup and actual scheduler unlink precede the final completion receipt.
4. Activate only the authenticated 0C -> 0D transition and the original post-E022 status handler (bit operations and status 58 Camp) after successful retirement. Verify no skip/fault can advance the story.
5. Full native build, then Vita hardware acceptance.

No hardware test requested at this checkpoint. Do not claim E022 plays yet or turn on its dispatcher solely because source generation is connected.
