# P1.4B.9 | Fixed pacing hardware gate

## 9A | 8E results, 20261220-205458

Release 7f841a3. 1951 eligible samples, no excluded fallbacks.
Both arms overlapped clear and CPU lighting. Only the second text
snapshot copy varied. See [the trial](P14B_8_PUBLICATION.md).

Heavy mode 2 composite missed 224/242 deadlines copying vs 1/243
exchanging. Of 211 matched pairs, 206 recovered and none lost.
Median publication savings were 1916 and 1932 us by order. Elapsed
savings through presentation entry were 2320.5 and 2364 us. Median
text cost went from 1960 to 2 us, final wait from 7914 to 7904 us.
This supports continuous exchange. Do not add separate trial medians
as a measured combined gain.

Garil 3/0, 3/2, 3/4 late counts fell from 10/92, 12/49, 41/120 to
2/86, 2/53, 15/122. 3/1 and 3/3 stayed on time. In 3/4 the 33
matched pairs recovered three deadlines and lost four despite about
2250 us median elapsed savings. Motion and cache state remain relevant.
The operator saw alternation in Caravan and Garil. Valley and visual
correctness remain open. Test both optimizations continuously before
any global default change. No geometry changes in this build.
