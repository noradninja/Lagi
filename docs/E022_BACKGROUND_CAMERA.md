# E.3K.2 — E022 background and camera services

2026-12-08. Staged native adapters, not live scheduler tasks. The E021 loader hold remains unchanged. This checkpoint uses the original extracted Disc 1 TWN_E022.PRG, CAMPSCR2.SCB and CAMPSCR2.PNB, and the supplied Azel source (campVdp2Plane.cpp, townCamera.cpp, town.h, BTL_A3_map6.cpp and VDP2.cpp).

## Background Init

Original 0605433C..0605455C. Both palette copies are 0x200 bytes (the literal at 06054462). CRAM offsets A00/000, source 0605E05C/0605E25C. CAMPSCR2.SCB is 0x20000 bytes at VRAM offset 40000; CAMPSCR2.PNB is 0x1000 bytes at 60000. RBG0 commands at 0605E4DC: CHCN 1, CHSZ 1, PNB 1, CNSM 0, RPMD 2, SCN 8, W0E 1, W0A 1. Parameter A uses coefficient enable (0605E520); B has empty setup (0605E52C). All 16 A entries are 25E60000, all 16 B entries are 25E60800. RAMCTL low B4, CYCA0 13FF57FF; table 6 at 20000 (0x80 count), rotation parameter table 5 at 24000. LCTA/BKTA 12800/12801 point to zero words at 25000/25002. SPCTL low nibble 3, bits 8..10 replaced with 2, bits 12..13 with 1. Priorities 0204,0407,0404,0404,0600,0700,0003; OVPNRA=0. Do not import Camp's extra CCCTL/CCRR settings or E021's horizon strip/B coefficient table.

include/lagi/e022_background.h decodes exact data records and provides register and fixed-point frame arithmetic. src/integration/lagi_e022_background.inc preloads both assets before mutating video state, uploads the authored palettes and VRAM, records resident files, and invokes shared VDP2 setup. It relies on the native owner to verify overlay identity, scheduler liveness and generation before invocation, and does not independently restore video state on failure after setup.

## Background Update / Draw

Update 0605455E sets ground offset to zero. Draw 06054580..06054758 captures position, sign-extended 16-bit camera angles shifted left 16, clipping and projection. Ground helper 0605475C..060548D8 uses pitch -0x4000000-X, negative yaw/roll, scale 0x100000 >> 2, pivot/center from signed clipping averages (toward zero), translation X/Z from fixed-point scale times position shifted 4, and height term (Y-ground)*64. Commit pass A after cinematic bar 6, compute horizon, then pass B uses roll only, clipping-based scale and scroll X=-(yaw arithmetic-shift-right 12)*1024, Y=(511-horizon)*65536. Commit B and set window from clipping (horizontal coordinates doubled). Both paths use existing coefficient/rotation services. Arithmetic helper models SH-2 word wrapping instead of C++ signed overflow. Future background task must capture the real camera snapshot each draw; staged adapter receives that frame as an argument.

## Camera

Original creator 0605BB2C allocates the 0x64 camera and publishes it at 0605265C. Init 0605BB3E sets timer 5400 if story bit 7, otherwise zero; matches sCameraTask::Init. Static-light Update 0605BF10 uses bit 0 of 0604A380 and clamps timer to 0x1518; Draw 0605C1E8 transforms the light vector at offset 14 via 060360DC, submits vector/color via 0601DF14. Matches townCamera_update/townCamera_draw.

Original 0605BBB8 uses Y then X rotations and extracts column 2. Angle data at 0605E048 = 02888888/0D60B60B. RGB records at 0605E050 = 1A1A19,040202,202020,202020. Sets intensity 8000, shared light falloff, signed fade-status comparison, color offset select 10 in both banks, resets projection vector, mode 0. Script callback bindings in src/integration/lagi_e022_camera_script.inc use original 0605BBB8 (two args), 0605BE20 (fade in 60) and 0605BE98 (fade out 1 or 60); verify E022 admission gate, overlay, live root and direct camera child before touching native state. Existing town camera functions provide update/draw/fade behavior. The local main-logic suspend/restore callbacks and full camera/resource task creation still require integration; these bindings are not yet installed in a live script table.

## Tests

Host C++17 fixtures compiled and executed with -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie:

- tests/e022_background_test.cpp against TWN_E022.PRG: original map/config decoding, corrupted records, register preservation and wrapped arithmetic.
- tests/e022_background_adapter_test.cpp against extracted Disc 1 directory: actual staged adapter, mocked shared renderer calls, actual palette/file byte copies, missing-file no-mutation, exact two-pass ordering, window and missing coefficient bank rejection.
- tests/e022_camera_script_test.cpp against TWN_E022.PRG: actual staged callback and exact existing dispatch-gate header, mocked matrix/fade/scheduler services, original angles/color data, callback order and owner/fade rejection.

All three passed locally. Blob identities matched the tested source files before upload. The background fixture uses matching declarations for disc/resident-video functions; these are isolated host fixtures, not a full native build or actual Neptune rendering test. Run in the full checkout before live integration.

Next: assemble the native scene owner and task adapters (including camera capture, background and borrowed-dragon resource child), finish remaining local callbacks/stream and audio lifecycle, then test actual Vita build and hardware. E022 remains disabled. Main unchanged.
