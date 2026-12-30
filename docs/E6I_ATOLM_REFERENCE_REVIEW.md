# E.6I.3C - ATOLM reference availability check

Base: E.6I.3B (`7018c80`). Review only, 2026-12-30. No game routine
derived, no source copied, no runtime or build changes.

## Public reference scope

Read the complete public [ATOLM repository tree](https://github.com/blythos/atolm/tree/3c79a0b67a37ae84bcc25d089399a066799728d0)
at main `3c79a0b67a37ae84bcc25d089399a066799728d0` (192 entries including
directories; 170 blobs; recursive tree not truncated). The public branch
listing contained main only. Under src/ there are 8 files under 1ST_READ
(including the permutation fixture), one under SEGALOGO, and 20 under
TWN_RUIN. There is no field or battle overlay source directory. The target
manifests cover 1ST_READ, SEGALOGO and TWN_*; the sole symbol map is
1ST_READ.PRG.sym. This is public-tree evidence, not a claim about unpublished
work or private branches.

ATOLM's [README](https://github.com/blythos/atolm/blob/3c79a0b67a37ae84bcc25d089399a066799728d0/README.md)
describes a byte-matching Saturn decompilation, not a ready-to-run native
port. Its [field/battle research](https://github.com/blythos/atolm/blob/3c79a0b67a37ae84bcc25d089399a066799728d0/docs/FINDINGS/FLD_BTL_reachability.md)
is methodological and aggregate: it acknowledges that the preliminary
boundary selector over-seeds candidate functions, and that clean analysis
manifests per overlay were not built in that work. Its directional estimates
concern compiler-byte-match reachability, not gameplay or Vita completion.
The finding reinforces the existing requirement not to equate similar
prefixes, addresses or structural fingerprints with a verified native handler.

## Outstanding dependency check

The 143 data rows in ATOLM's Azel-derived
[overlay-dispatch name table](https://github.com/blythos/atolm/blob/3c79a0b67a37ae84bcc25d089399a066799728d0/config/azel_overlay_dispatch.tsv)
have zero numeric-address matches for each of the five A7 registration
identities:

| Field registration identity | Exact name-table rows | Existing ATOLM source identified |
| --- | ---: | --- |
| 06055B74 | 0 | No |
| 0605975A | 0 | No |
| 0605A3A4 | 0 | No |
| 0605E70A | 0 | No |
| 0605DBB8 | 0 | No |

The table is a naming reference derived from Azel script-dispatch tables,
not an exhaustive image-qualified registry or implementation inventory.
Even a positive address match would not establish owner, ABI or overlay
identity. No BTL_A7_2 C source or target manifest exists in the inspected
tree; neither unavailable native enemy factory has an identified provider
in this reference. None of the seven dependencies has a new verified
native binding as a result of this review.

## Source-use and next gate

Repository metadata reports license:null. No LICENSE, COPYING, COPYRIGHT
or NOTICE-named file was found in the full public tree. This agrees with
the prior licensing review (see THIRD_PARTY_NOTICES.md). Absence of a
located grant is not a legal determination; retain ATOLM as a factual
reference and obtain permission before incorporating its source. No new
third-party code or data is added.

Reuse the existing native interface and engine services when a verified,
authorized implementation becomes available. Keep the raw-address guards,
the rejected center-overlay admission, and the accepted E.6H.22 main
baseline unchanged. No new VPK or hardware test is warranted by this
reference-only checkpoint.
