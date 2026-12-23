# Licensing, provenance and release checklist

Reviewed 2026-12-23 on main baseline `cf2f7a10dcdaae06b8e7d164e54c6f375de4b79f`.
The project is intended for free, noncommercial distribution. No change to audio, rendering, or game behavior is made by this licensing checkpoint.

## Confirmed provenance

* The root tree at the baseline identifies `extern/Azel` as gitlink `4cebb24b91ed1499b8754cf992c2fc90dbfb044d` (not the older c52329f documentation value). Its MIT and AOSDK license contents are identical to those at c52329f. Preserve upstream terms and notices; the MIT license is not a relicense of the bundled AOSDK.
* The actual CMake source list includes the old SSF mixer, m68k source set, `sat_hw.c`, modified generated `lagi_scsp_service.c` and `lagi_scspdsp_predecoded.c`. The CMake generation copies upstream `scsp.c` and instruments it, so that is incorporation, not merely reference use.
* The legacy Musashi 3.3 file requires its original notice in source and in compiled binaries. The build adds a metadata-only C object with the verbatim notice and a linker retention flag. Keep the existing upstream notice intact; check executable and VPK contents on an actual Release build.
* Minimp3 is a vendored CC0 decoder. Frontend shaders identify libvita2d provenance. Native Vita SDK headers are MIT; actual installed stub/runtime licenses must be checked against the release toolchain.
* A full recursive Git-tree blob-hash comparison of Lagi against publicly accessible default-branch trees of Yabause (7e38821d), noradninja/vita-yabause (same tree), ATOLM (3c79a0b6) and pds-tools (476d99ef) found **zero identical whole files**. This is a byte-identity check, not a similarity or copyright determination. The tree snapshots were not truncated.
* Repository search for ATOLM and pds-tools found credits/external-source documentation; the active build has no corresponding submodule. Yabause references include the CDDA byte-order comment in `include/lagi/cdda_stream.h`, VDP2 priority/sprite pixel observations in `docs/WORLD_MAP_HANDOFF.md`, RBG/line-color discussion in `docs/GARIL_GIGRALYPH_GIGRA_TRACE.md` and a separate tracing workspace in `docs/GARIL_ENEMY_ATTACK_TRACE.md`. These establish reference use; they do not prove the absence of copied or adapted routines. Review those code paths and history against original manuals and reference source before certifying GPL-free provenance.
* The repository includes `assets/frontend/bgm.mp3`, `navigate.wav`, `confirm.wav`, portrait art and generated UI / manual assets. CMake packages the audio when those files are present. The old frontend documentation says optional audio was not distributed, which is not accurate for a checkout containing these tracked files. Verify ownership or redistribution permission for each asset; exclude or replace unlicensed media rather than putting it under the software license. Do not distribute actual game data or proprietary tools.

## Legacy audio decision

For the intended free noncommercial distribution, do not migrate an accepted audio core just to acquire commercial rights. The AOSDK modified-work source and notice requirements and the Musashi binary notice still apply; separate permissions may be necessary for other restrictions or use cases. Free-of-charge distribution is not, by itself, sufficient for all license obligations, and bounty/monetization arrangements should be reviewed if applicable.

If genuine GPL-derived code is found, the current combined work may not be distributable under mutually incompatible GPL and legacy noncommercial terms. Resolve by acquiring explicit permission for the specific code versions, removing/reimplementing the restricted portion, or using compatible replacements. Do not simply rename headers. Check [GPLv2 §§ 6–7](../licenses/Yabause-GPL-2.0-reference.txt).

A future optional permissive migration was evaluated, but not implemented:

1. Modern [Musashi](https://github.com/kstenerud/Musashi/blob/master/m68kcpu.c) has an MIT-style grant and a compatible family of memory/register APIs, but configuration macros and generated opcode sources changed. Pin a reviewed version and replace the entire legacy 68k source/header set, preserve only separately cleared adapters, and check memory callbacks, IRQ acknowledgement, instruction/cycle results and audio worker pacing.
2. Modern MAME's [SCSP](https://github.com/mamedev/mame/blob/master/src/devices/sound/scsp.cpp), [DSP](https://github.com/mamedev/mame/blob/master/src/devices/sound/scspdsp.cpp) and [header](https://github.com/mamedev/mame/blob/master/src/devices/sound/scsp.h) are marked BSD-3-Clause. The SCSP is a C++ device tied to MAME interfaces, unlike the current C mixer; port only explicitly compatible files and audit transitive dependencies. A new license on a newer source file does not automatically prove every legacy AOSDK variant or local adaptation was relicensed.
3. Preserve the shared DSP translator and worker boundary only after reviewing their source provenance; rerun the existing DSP state equivalence tests and synthetic programs, sound IRQ/PCM checks and real Vita audio and frame-pacing gates. Compare Camp morph loop, BGM, dialogue, battle audio and retained scenes. No license-driven runtime rewrite is required simply because Lagi is a noncommercial project; do so only if needed to resolve an incompatibility or with separate approval.

## Per-release gate (source and binary)

- [ ] Record actual clean built commit, recursive submodule commits (`git submodule status --recursive`), SDK/toolchain versions, flags and build script inputs. Record whether a local DSP corpus generated code; do not distribute copyrighted captures without permission. Make a public, reproducible build using cleared inputs.
- [ ] Record ownership/license and exact versions of third-party source, headers/stubs/libraries, optional media, fonts, artwork and generated material; retain relevant notices. Confirm no incompatible GPL/legacy noncommercial combination and no unapproved ATOLM-derived code. Resolve ambiguous lineage rather than describing it as cleared.
- [ ] Run the normal Release build. Inspect the executable (e.g. matching `lagi.velf` with strings tool) for the Musashi notice, and the VPK (Zip-compatible) for LICENSE, THIRD_PARTY_NOTICES.md and all license files. Check clean rebuild and hardware smoke test. Existing released VPKs cannot be made compliant by only updating this repository; replace or supplement them with the matching notices/source as appropriate.
- [ ] Publish complete corresponding source alongside the exact VPK, including pinned Azel sources actually needed by the binary, local adaptations, build scripts and configuration. A recursive clean checkout can be prepared with the commands below. Retain the complete license directory and source file notices; review source tree for proprietary or unnecessary inputs before publishing. Keep source and binary SHA-256 and package identity together. Do not ship disc data, proprietary tools, or uncleared optional media.
- [ ] Noncommercial distribution only under current dependency terms; do not market the combined binary as MIT-only. Source and game rights are separate.

Example reproducible source staging (PowerShell, substitute actual released commit and an empty staging directory; no disc data in staging):

```powershell
git clone https://github.com/noradninja/Lagi.git Lagi-release-source
cd Lagi-release-source
git checkout --detach <released-commit>
git -c core.longpaths=true submodule update --init --recursive
git rev-parse HEAD
git submodule status --recursive
git status --porcelain
```

Archive all corresponding source and build files including the populated submodule sources, not just the top GitHub ZIP, with a manifest of the revisions and build configuration. Exclude Git metadata, proprietary/game inputs and any unapproved optional assets. If an excluded input is essential to reproduce the shipped binary and cannot legally be redistributed, resolve that issue before distribution. Attach the reviewed source archive beside the VPK; a future source bundle cannot attest to an old binary of unknown provenance. See [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

## Verification of this checkpoint

A host C compiler/linker test with section garbage collection verified that the exact Musashi notice bytes plus NUL are retained when the undefined-symbol retention option is used. A static package-list check resolved all eleven license source/destination pairs. No VitaSDK installation or CMake executable was available on that host; Vita compilation, executable inspection and VPK packaging remain required on the normal build machine. No device run is claimed.
