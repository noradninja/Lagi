# P1.4B.8 publication and frame deadlines

## 8A | 7E device decision

Release e49d971, 20261220-173442, 2744 sampled intervals. See
[P1.4B.7](P14B_7_FRAME_PACING.md) for eligibility and pairing.
Heavy mode 2 composite (>4400 tests) recovered 1093 / 1094.5 us median
render time by order (107 / 90 matches). 28 matched intervals recovered
two vblanks, none regressed. Late counts 229/230 vs 189/232. Median
pre + render + post measured per sample fell from 34680 to 33586 us.
The last on-time and first late observations with overlap were 33161
and 33174 us. This boundary is empirical. Both median intervals were
about 50 ms. Other mode 2 matched savings were +38 / -36 us.

Garil 3/4 late counts rose from 22/103 to 37/96 with only six matches
in one order. Retain overlap as a candidate pending controlled holds.
Field 3/0, 3/2, 3/4 and 2/0 build medians went from roughly 4.70,
3.89, 3.96, 2.64 ms on time to 7.91, 5.88, 7.91, 6.46 ms late.
The largest final wait (17847 us, publication 12112) was on time.
Final wait includes exposed retirement. Draw count and finish alone
cannot explain misses. Sampled video supports 20 FPS in populated
Caravan and 30 with large foreground fire in an open view. Manual
visual acceptance outstanding. No change to production defaults.
