# Pgoraias subbattle 15 — data and ownership boundary

Disc 1 BTL_A5.PRG SHA256 639328c247713e686e6b638caa94396092e7cc89e46cfab66f3d09067dfc0186, base 06054000.

- 060585E8 is Pludger, not this controller. 06058DF8 checks arg 15 and tail-dispatches 06080106 with 060ADEFC.
- 0607E930 uses byte 0 as total actor count for a 0x20-stride slot allocation. Bytes 1–3 are per-group counts (6,0,0); longwords at +4/+8/+C are corresponding actor descriptors (060ADEC0,0,0). +10 points to shared motion descriptor 060ADD94 whose first longword is the position list at 060ADD4C.
- 0607E856 initializes the six slots, clears the first three longs, copies 12-byte authored positions to +C/+10/+14, sets slot byte +18 to 4, clears +19 and word +1C. It initializes shared group bytes +4 to 1, +7 and +A to 0, +10 to 1.
- 0607E930 allocates the NPC slot from actor descriptor +1 (24), then creates all six actors through 0607E6C8 with sequential actor index and group index zero. It passes bytes 25,1,10 from formation +15/+16/+17 to 06070AF8 (formation-name display). +20/+21/+22 are FF (no optional per-group sequence activation).
- 0607E6C8 allocates the actor under the NPC resource task, with native descriptor 060B4518: Init 0607C464, Update 0607DC5A, Draw 0607E5A0, Delete 0607E63C. Copies slot positions and sets current/desired rotation from group facing. The actor stores shared slot/group context rather than using controller byte offsets on host.
- 0607C464 uses actor +8 hierarchy 4, +A pose 38, +C hotpoint table 060AD864, +1C attack table 060ADE78. Enemy life meter uses actor byte 0 (21). Actor callback-specific motion, model and attack services still need translation.
- 0607FDB0 increments formation-running count, checks group liveness via 0607EB50, then branches through normal controller modes 0 (0608059C), 1 (0607EDD8), 2 (0607F0A4), 3 (completion). 0607FC38 handles completion; for this descriptor +1C is null so subphase 0 selects subphase 10, where the signed counter initialized to 60 is decremented to negative, subject to engine gating. Do not award victory at spawn or substitute an unrelated formation.

The new typed decoder is deliberately restricted to the authored six-member descriptor. It does not activate the runtime dispatch. Validate against actual disc bytes with:
```
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -Iinclude tests/garil_pgoraias_data_test.cpp -o pg_data_test
./pg_data_test /path/to/BTL_A5.PRG
```
This passed on the original supplied disc file, including malformed descriptor rejection. Next work: typed actor and controller tasks and the attack callbacks. No Vita build or hardware claim.
