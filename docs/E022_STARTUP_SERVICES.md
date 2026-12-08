# E.3K.2 — E022 startup and dragon cue services

2026-12-08. Preparatory native service code and tests, not live scene admission. Based on direct inspection of TWN_E022.PRG from the supplied PDS_Disc_1_contents.zip and the townCamera.cpp, townMainLogic.cpp and twn_e006.cpp in the supplied Azel-master.zip.

## Startup

include/lagi/e022_startup_preflight.h reads the original 49,208-byte overlay, resolves and verifies 15 SH-2 literal loads (including destination registers), checks the four-entry resource table and terminator at 0605DC74, verifies resource sizes against the mounted disc, and admits the startup descriptor, grid and camera argument pointers. It does not execute the overlay or fully validate its script/objects. The resource-size callback must query the same mounted disc as the PRG. It publishes no partial plan on failure.

| Resource | Bytes |
| --- | ---: |
| COMMON3.MCB | 284236 |
| COMMON3.CGB | 20416 |
| CAMPMP3.MCB | 7676 |
| CAMPMP3.CGB | 22688 |

Entry calls 060314E2 with DRAM base 00250000, size B0000 and file list, then 060316E8 with VDP1 base 25C18800 and length 63800. The native bridge must use its actual town allocation rather than dereferencing a Saturn physical address. Setup record 0605E008 references grid 0605DFF0 (1x1, cell 0605DF80) and script 06054158. Projection literal 01C71C71; final entry call 0600B3C6 with argument 1. Sound-bank calls have arguments -1 and 0x45, not E021's bank selection. Resource acquisition/cleanup and the background creator are not yet implemented.

## Display

0605BE98 matches the shared TwnFadeOut pattern: clears camera fade-active byte, converts current colors via 06034C20 and invokes 06034AAA on both channels (offsets 0 and 24 hex), target 8000, authored duration. Clears the menu-allowed byte at 0604FD51. 0605BE20 has the TwnFadeIn pattern: mode-dependent color computation, channel-zero target C210, second channel computed target, then camera fade-active=1. Use the existing town fade services and VDP2 color-offset path, not a new shader. The 0605BBB8 lighting setup reads angle arguments at 0605E048 and RGB records at 0605E050. Its matrix setup and color packing match the general townCamera_setup approach, but its local callbacks at 0605BF10/0605C1E8 still need equivalence checks before mapping directly. Do not claim full display parity from this trace.

060569AC clears the main-logic update/draw pair; 060569BA restores local callback addresses 06054CFA and 060563F4. Their exact native equivalents still need verification. The dragon draw at 060585AC..06058638 loops over the current model's bone count, initializes matrices and applies translations/rotations using shared 06035C10/06035C4C/06035D50, then submits model and shadow at 06009BB6 with local position/rotation data. This corresponds structurally to Azel's E006 draw function; no additional renderer path has been identified. Check the local callback behavior and live pose/matrix capacities before wiring it.

## Dragon sound cue

include/lagi/e022_dragon_cue.h implements the arithmetic in the E022 dragon resource child Update at 0605853C. Table at 0605FA98 has nine 12-byte entries (signed bone index field, padding, signed lower and upper rotation bounds); all nine read successfully. Descriptor at 0605E044 is 08 00 00 0B. The helper reads original table/descriptor bytes, checks index and bounds, and compares the current angle to the inclusive limits. The native caller must check the actual live model pose capacity before sampling. It uses the original 28-bit signed delta normalization (0605857A..88), strict threshold -0x222222 at 0605858A and nonnegative sound ID check at 06058592..A0. The previous angle is updated regardless of cue emission. The initial previous value is 80000000. Unlike the E006 source expression that adds the table index to the upper bound, the original E022 instruction sequence compares the upper bound directly. The helper does not play sound or mutate any game state outside its own cue state; the future resource task must use the shared Azel sound service.

## Host verification

Both fixtures compiled and ran against actual extracted original files in this session with g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie. Local file Git blob hashes were compared with the uploaded blobs before committing.

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_startup_preflight_test.cpp -o /tmp/e022-startup
/tmp/e022-startup /path/to/disc/TWN_E022.PRG /path/to/disc
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_dragon_cue_test.cpp -o /tmp/e022-cue
/tmp/e022-cue /path/to/disc/TWN_E022.PRG
```

Startup fixture rejects malformed register/literal, filename, pointer, setup, grid, camera argument, dragon level, absent resources and truncated overlay. Cue fixture checks the original level-one entry, all nine entries, invalid index/descriptor, both angle bounds, strict threshold, signed wrap, no repeated cue on stationary angle and negative sound IDs.

## Remaining

Live E022 startup allocation, background and camera callbacks, borrowed dragon child binding/update/draw/delete, stream/audio adapters, owner retirement, and dispatcher activation remain unimplemented. These new helpers are not yet called by the native runtime. No Vita build or hardware acceptance claimed. Main is not modified by these commits.
