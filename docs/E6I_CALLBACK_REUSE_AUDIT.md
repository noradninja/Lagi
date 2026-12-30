# E.6I.3A - Cross-image callback reuse audit

Base: E.6I.2B (`1c65001`), `feature/forbidden-zone`. This is an offline
provenance/ownership check, not a translation of missing callbacks or a new
playable-area change. Retain E.6H's unavailable-address guards.

## Earlier-area integration precedent

The Valley (`field_a3`) sources already register native functions with
`createLCSTarget`; its dispatcher type is `void(*)(p_workArea, sLCSTarget*)`.
Actual linked symbols for the mine-cart, fan, waterfall and crashed-ship
callbacks have that signature. The Garil model callbacks were registered as
existing native functions through `initFieldModelRenderContext`; the exit and
scenery handlers use their respective concrete owner types, and the sandfall
handler additionally takes `sFieldModelRenderContext*`. Same interface does
not mean same owner type/semantics. E.6H.18 already provides a typed thunk
for existing model handlers, preserving the real base subobject and context.

The older tunnel investigation (`TUNNEL_EXIT_2026_10_23.md`) established a
shared engine-service boundary; the E.6G battle lighting work established an
identical earlier helper and reused the already-native service. Neither
precedent justifies assuming a match when the owning handler is absent.

## Source owners and readiness

| FLD_A7 address | Concrete owner | Model context | Native source present | Matching native callback |
| --- | --- | --- | --- | --- |
| 06055B74 | sA7BeamEmitter | m40_modelCtx | Creator, update/draw | Not identified |
| 0605975A | sRepairBit | mA8_renderCtx | Native task init/update/draw; separate helpers | Not identified |
| 0605A3A4 | sA7EnvEntity50 | m1C_modelCtx | Init/update/draw | Not identified |
| 0605E70A | sA7EnvEntity60 | m28_modelCtx | Init/update/draw; separate debris helper | Not identified |
| 0605DBB8 | sA7EnvEntity54 | m20_modelCtx | Init/update/draw | Not identified |

The source contains these exact raw registrations, not implementations with
matching entry identities. The same address 0605A3A4 occurs in an unrelated
field C8 comment and is not a candidate. The actual Release compile database
contains 25 A3, 28 A5 and 24 A7 field source entries; the three A7 owner
translation units above and the two native transporter owners are included.
The retained ELF includes native A3 dispatcher callbacks, A5 model handlers,
A7 creator/owner init/update/draw definitions, and the typed transporter
forwarders. Symbols or source methods for other phases of an owner's life
are not replacements for its unresolved interaction callback.

## Comparison against supplied images

The user-provided raw images were analyzed locally, using exact aligned opaque
entry-prefix comparisons. No image bytes or instruction bodies are stored in
this commit. All three use overlay base 06054000. Input identification:

| Image | Bytes | SHA-256 |
| --- | ---: | --- |
| FLD_A3.PRG | 268888 | e362d3be1905cd46f845d29ab645d4fd75dd2ca236eb45153ba0295a308fe3a4 |
| FLD_A5.PRG | 316576 | 3743201c4b369da9bd88377c315711be5fd18246ba6ac3d1d656048c026efeb4 |
| FLD_A7.PRG | 217660 | b2c85de177dd6380e60b6ada62907d47aa94a44a139228018a2d2987c44ed136 |

Exact matches of the first 8 bytes (excluding each A7 source entry itself):

| Entry | A3 | A5 | Other A7 locations |
| --- | ---: | ---: | ---: |
| 06055B74 | 0 | 1 | 0 |
| 0605975A | 0 | 0 | 0 |
| 0605A3A4 | 0 | 0 | 0 |
| 0605E70A | 1 | 1 | 1 |
| 0605DBB8 | 0 | 0 | 0 |

For **every** entry, all three comparisons have zero matches at widths
16, 32 and 64. The short prefixes are insufficient to establish equivalent
function bodies. Each of the five registrations still has one aligned
pointer literal and one candidate PC-relative load in the source image.
This preserves the existing provenance result, not evidence of runtime ABI.
Exact-match failure does not establish semantic difference: relocation,
compiler variation, short functions, and boundaries can defeat prefix
matching. Conversely a matching prefix might be common code or data. Do not
infer function equivalence, task layout, calls or binding from this scan.

The previous script now supports reproducible optional comparison:

```text
python tools/audit_guest_callback_image.py FLD_A7.PRG --base 0x06054000 --compare-image FLD_A3.PRG --compare-image FLD_A5.PRG --compare-self 0x06055b74 0x0605975a 0x0605a3a4 0x0605e70a 0x0605dbb8
```

It reports counts only, never image contents. Synthetic tests cover matching,
nonmatching, misaligned, repeated, self-exclusion, distinct-base, truncated
and invalid-range cases. The actual three supplied images were checked and
all five original literal/load counts retained. Generated callback forwarding
and boundary regressions remain unchanged.

## Decision and gate

No positive native binding was established in this pass. The remaining gate
is a verified native implementation for each concrete owner, matched to the
owning image and exact registration interface. Integrate source-owned
implementations when available; do not call generic updates/initializers or
an earlier area's differently typed handlers as an invented substitute.
This commit modifies only offline tooling, tests and documentation. No new
VPK or hardware request: E.6I.2B remains the diagnostic candidate, not proof
of newly restored progression. `main` is unchanged.
