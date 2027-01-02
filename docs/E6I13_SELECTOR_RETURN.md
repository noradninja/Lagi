# E6I13 · Vita disc selector

The E6I12 hardware log endDisc1lagi.log confirms the Disc One handoff.
Lines 9232–9307 cover the completion picture, mandatory mode-zero Disc 2
save, 1252-byte write and readback of PANDRA_3_02, and status 4C page 1.
Only Disc 1 was available. Disc Two loading is still unverified.

Pages 0–3 retain the original artwork and disc heading. With the mounted
ASCII font, Lagi replaces the Saturn CD door lines with the Start
instructions. Page 4 retains its mandatory save flow. A fresh Start edge
after the swap fade lowers picture and PCM gain for 30 ticks. After the
last frame, main writes the one-byte selector.once hint, drains platform
workers via normal shutdown and calls sceAppMgrLoadExec on app0:eboot.bin.
This keeps old Azel globals out of the next session.

Boot consumes the hint before log setup. Valid return boots append to
lagi.log and highlight the requested disc if available. An unavailable
target falls back to the first available image. Confirmation is manual.
A missing hint gives a normal cold boot. If LoadExec fails, copy the log
and relaunch manually. The hint never causes automatic mounting or a
second reload.

## Hardware check

Back up the completion save. Put the second CUE and referenced tracks in
ux0:data/lagi/Disc 2/. Start Disc 1 and use Continue on the Disc 2 slot
to exercise the mismatch route without repeating Atolm. Check the message,
press Start, verify Disc 2 is highlighted and confirm. Verify PSVShell
control again, load the same slot on Disc 2 and record the first playable
screen. Keep lagi.log before another cold boot. Also check an unavailable
target when convenient. No subsequent story exits are added by this change.
