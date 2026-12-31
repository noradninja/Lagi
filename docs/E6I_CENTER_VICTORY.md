# E.6I.5 | Forbidden Zone center victory and movie

## E.6I.4 device baseline

The tester saw all three enemies and completed the fight on ee980aa. In
e6L4lagi.log lines 9133-35 the disc supplied 370416 bytes and overlay 19/0
entered. Lines 14311-38 show one award of 321 XP and 802 dyne and level
10 to 11. Lines 14382-92 show status 0E leaving with next still zero
through file-layout initialization and EVT000_1.CPK opening. The missing
normal completion case left zero in place. The movie player opened the
requested file. Preserve the working A7_2 build and use a pre-fight save.

## Disc 1 trace

Addresses below are hexadecimal. 1ST_READ.PRG loads at 06006000.
Its SHA-256 is 2bb6c2d66ec17fe3e2333009f82cd0df29a5e7ac6c407d84077edeec070671c6.
The source data stays on the user's disc.

- MAIN 060274EE checks COMMON mode 4 and battle result 2 before normal
  completion. That path requests 49. The existing Garil-only check would
  miss defeat here. Preserve pending requests through setNextGameStatus.
- MAIN 06027AA4 uses base 06027AA8 and signed words at 06027AAC
  indexed by (status - 1). Entry 06027AC6 reaches 06027D0A. The branch
  to 060283F2 loads 0F in its delay slot and calls 06027110 through
  06028508. No story bit is written by this exit.
- COMMON 00212EAC maps 0F to movie setup 5. Azel resolves that setup to
  one clip, index 0C (EVT029.CPK, 17126288 bytes), fade target FFFF.
  EVT029.FNT has 466 bytes. MOVIE.DAT at 00250758 has 11 subtitle
  records followed by a sentinel. Keep the existing movie task and player.
- Entry 06027AC8 reaches 06027D0E. The literals at 06027D60 and
  06027D2C point to 0604A3FD and 06042F16. The OR writes mask 20 at
  story byte 5 (MSB-first bit 2A). The branch at 06027D1A loads 10 in
  the delay slot and calls 06027110 through 0602836A. This bit belongs
  to movie completion, not to battle victory.
- COMMON status 10 selects battle slot 3. The pair at 00212F9C is 02/08.
  remapBattleOverlayId resolves that to 0E/00 (decimal 14/0). The PRG
  pointer at 002006F8 names BTL_X0.PRG, 446076 bytes on this disc.
  Battle overlay 0E and story status 0E are separate namespaces.

## Next device checkpoint

Use the optional E.6I.4 build profile. Finish the center fight, let the
movie run without skipping, and check picture, sound, subtitles and exit.
Capture the complete log through the X0 startup rejection. Stop at that
loading screen. X0 admission, its attacks and its eventual exit are out
of scope for this build. In particular the pinned X0 enemy source still
has unfinished beam, camera and damage handlers. Do not force WORLD.
