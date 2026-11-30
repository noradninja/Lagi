# Pgoraias controller quadrant and completion rules

Disc 1 BTL_A5.PRG, original 0607EC1E and 0607FC38.

0607EC1E rotates absolute quadrants through table 060B4420 (four rows of four bytes), maps through 060B4528 (6,4,2,0), extracts a two-bit value from the current 36-byte attack descriptor at +1E, and ORs across live groups. Value 3 calls 060718B2, value 0 calls 0607191A; 1 and 2 publish neither. For subbattle 15 there is only group zero, pattern byte 2 at 060ADF14, two rows 060ADE78 / 060ADE9C each status 3F. Native result: danger quadrant 0, safe quadrants 1–3. The host helper is deliberately single-group, and must not replace general multi-group controller logic. 0607DE3E publishes group liveness from actors whose slot flag 4 is clear. 0607FDB0 clears group liveness bytes after controller update; 0607EB50 checks them on the next pass and selects mode 3/subphase 0 if none are active.

For this encounter root +1C is zero, so 0607FC38 completion selects subphase 10 from subphase 0. Subsequent passes conditionally set engine flag 100 if frozen and current battle mode is greater than 6. In manager battle-kind 9 and engine phase not 4, clear running count and do not decrement; otherwise predecrement signed word +14 (initial 60) and retire at negative. Keep this behavior distinct from Pludger's 90 counter. Actor construction failure is not a successful defeat, and must be kept out of this completion path.

Host validation compiled with -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie; all 1024 orientation/status combinations compared against original disc tables, the authored row and all completion counter steps passed. Compile command as in GARIL_PGORAIAS_DATA_TRACE.md with tests/garil_pgoraias_controller_test.cpp. Not connected to live factory yet.
