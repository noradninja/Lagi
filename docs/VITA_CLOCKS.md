# Vita clock control

From E6I13 onward, the system and the player's clock utility own all
four settings. Lagi neither requests nor restores CPU, GPU, BUS or XBAR
frequencies. The launcher and game share this policy. The release link
no longer includes ScePower_stub.

For performance comparisons record actual clocks from PSVShell. Check
that changing CPU frequency works during play and check the reading again
after a disc change, which starts a fresh process. The E6I12 completion
log recorded 500/222/222/166 MHz at launch and skipped all four requests.
That sample cannot establish why a later override failed.
