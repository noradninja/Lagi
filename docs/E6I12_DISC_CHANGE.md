# E6I12 · Disc One completion

E6I11 hardware reached the reward exit. Lines 15215–15223 of lagie6i11.log
show status 10 with next 00, followed by EVT000_1.CPK. Atolm stayed visible,
Rage completed 100 volleys and steep battle views had sky coverage. The
logged A offset went from neutral to −256 to +255 and back with CLOFSL 004A.
Check the actual layers in a capture. Forbidden Zone dots and some slow
cloud views remain open.

## Native path

* At MAIN 06027D70 apply the six story bit changes and set packed D4 to 1
  after the battle manager retires. Result 2 still takes the game-over path.
* Status 11 dispatches CHANGE page 4. Read the caption and palettes from
  CHANGE.PRG and decode the CHANGE2 and CHANGE tile planes from mounted media.
  Present the caption for 90 ticks and fade the still in over 30 ticks.
* A fresh Start press fades out over 30 ticks. MAIN 06026D90 clears field
  parameters and requests menu 8. The existing save task owns slot selection,
  confirmation, checksum, write and clearing the mandatory flag.
* After successful menu return MAIN 06027DC6 selects 4C, CHANGE page 1.
  Hold the original swap prompt. Vita disc selection happens on relaunch.
  Continue on matching Disc Two should select WORLD 4F for mode zero.
  No Disc Two gameplay or physical disc swap is claimed here.

## Reproduction

Run the generated exit test from the repository root with a configured
center build and the user-supplied archive.

```sh
python tests/center_story_exit_test.py BUILD_DIR DISC_1_ZIP
c++ -std=c++17 -Iinclude tests/change_art_test.cpp -o /tmp/change-art
c++ -std=c++17 -Iinclude tests/disc_change_test.cpp src/frontend_font.cpp -o /tmp/change-task
```

Run both executables in a scratch directory containing CHANGE.PRG,
CHANGE.PNB, CHANGE.SCB, CHANGE2.PNB and CHANGE2.SCB. The task harness mocks
the menu return and does not touch save storage. Both tests passed locally.
On device keep a backup, choose an unused slot, verify the Disc 2 label,
exit the save UI and capture the swap prompt and log before relaunching.
Look for [Change] page=4 decoded=1, mandatory save disc=2 mode=0, save
complete and page=1 decoded=1. Stop if any screen differs. Verify the
actual save and reload separately before treating Disc One as complete.
