# E.6H.20A — field sound owner boundary

Baseline: E.6H.19C, remote 7b4a3c6. Device capture: e6hlagi.log
(12,122 lines, 1,947,524 bytes). User observations are diagnostic hypotheses,
not an authored behavior specification.

## Confirmed observations

- Sequence 11, sound 112 (0x70): eight start requests (lines 2459–2468,
  all in the first burst) and sixteen stop requests.
- Sequence 11, sound 117 (0x75): ten start requests, including later
  segment interactions. A request log precedes audio command acceptance,
  and neither is proof of audible playback.
- Both existing camera paths decoded and naturally completed (450 and
  600 task ticks). Do not alter their timing or ownership.
- The generated/pinned native segment source initializes its field
  byte counter in the shared field initialization. The existing segment
  code has one increment site and two decrement sites, and a zero-test
  before requesting travel audio. An unbalanced mutation or unsigned
  wrap is a strong hypothesis, not a device-confirmed conclusion.

## Change

Instrument the existing native owner paths at exactly the gate, one
increment, two decrements, four start request sites and two stop request
sites. Capture actual owner and field identity, current state, counter
and before/after byte values. No change to the original expression,
counter width, order, branching, request identifiers, renderer or audio
driver; the 192-event budget is process-local. Do not treat field identities
as permanent across unload/reload or correlate events across captures
by pointer address.

The generated audit verifies that these exact sites remain present and
that both previously validated typed native callback forwarders and
all five unavailable registrations stay unchanged. Vita Release build
PASS. This audit is read-only; no new PRG code or behavior is supplied.
Device counter values remain pending and are needed before any correction.

## Separate performance finding

Six low-presentation windows in E.6H.19C coincide with the six battle
entries (roughly 1.7 s presentation pause, renderer timing within
the budget in these windows). Josh confirms short battle transitions
also interrupt audio in all currently enabled areas. Loading and
audio starvation are plausible; attribution to disc I/O, decompression,
overlay startup, or specific audio scheduling remains to be measured.
Defer to a separate cross-area streaming/transition pass; do not mix
this problem with quadrant, target, or effect service behavior.
