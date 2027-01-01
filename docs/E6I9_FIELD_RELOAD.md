# E.6I.9 | Forbidden Zone reload and battle interruptions

## Saved keys

FLD_A7 0605C650 and 0605C686 use the table at 06086260. IDs 06EF
through 06F6 become 04B9 through 04C0 after subtracting 0236.
MAIN 06042F14 contains 80 40 20 10 08 04 02 01. Returning all keys
sets 7F in byte 97 and 80 in byte 98 (hex), preserving unrelated bits.
The prior recount used FE and 01 as masks, giving six matches with
adjacent bits clear. Segment visuals used the correct masks. Both
counters now read the same flags as the segments. The companion object
flag writer at 06055266 references the same mask table. No save migration,
progress override or forced activation is involved.

## Interrupted audio and destruction

In lagiAtolm.log the field resumes at lines 4655, 6863 and 7582 after
battle interrupted an owned loop. The next gate saw one owner. Rebind
sound 70 hex once when the field bank finishes loading for field 4/0
with a live owner. Preserve the owner count and the final release.
Look for [A7Water] resume followed by sound 112 command 1.

BTL_A7_2 060575A6 clears the draw callback before emitting bone debris.
The generic and concrete native tasks have distinct callback slots.
Clear the concrete Punisher slot. The death timer and kill credit stay
with the existing tasks.

Run tests/a7_key_reload_test.py BUILD_DIR DISC_ZIP and
tests/a7_return_and_debris_test.py BUILD_DIR from a developer shell.
On Vita load a copy of the all-keys save. Check targeting immediately
and after a random battle. Separately interrupt a moving key with a
battle and verify travel audio resumes and stops on arrival.

## Still open

The E.6I.8 capture reached [X0Missing] Update line 691 at log line
17981. That is BTL_X0 0605E8B0, the multi-beam update. Its delete
callback at 0605F1D8 owns camera release and attack completion.
Do not force task exit. No attack implementation is included here.

The center cloud path already reports nativeGpu=1, lineRows=1. The
sample median render time is 29.4 ms including 17.3 ms GXM wait and
1.0 ms NBG0 resolve. These overlapping measurements cannot isolate GPU
cloud cost. The Atolm mesh, ambient dots and steep-pitch sky coverage
also remain open. The vertical trails and center cloud appearance passed
on hardware in E.6I.8.
