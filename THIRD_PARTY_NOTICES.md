# Third-party notices and license scope

Audit baseline: Lagi `cf2f7a10dcdaae06b8e7d164e54c6f375de4b79f` (main), reviewed 2026-12-23.
Actual Azel gitlink: `4cebb24b91ed1499b8754cf992c2fc90dbfb044d`. The older external-source note named a different revision; the license and AOSDK license file contents at both revisions are identical.

Lagi is intended to be distributed free of charge for noncommercial use. Original project contributions are offered under the scoped MIT grant in [LICENSE](LICENSE); the entire linked VPK is **not MIT-only**. No rights in Sega's game or third-party assets are granted. The notices below must accompany redistribution; they do not replace upstream terms or prove that all material has been cleared.

## Included code

| Component | Use in Lagi | Applicable notice |
|---|---|---|
| [Azel](https://github.com/yaz0r/Azel/tree/4cebb24b91ed1499b8754cf992c2fc90dbfb044d) | Compiled reconstructed runtime, with build-generated Vita adaptations | [MIT](licenses/Azel-MIT.txt); retain original authorship and terms. Vendored dependencies retain separate licenses. |
| [AOSDK](https://github.com/yaz0r/Azel/blob/4cebb24b91ed1499b8754cf992c2fc90dbfb044d/ThirdParty/aosdk/license.txt) SSF engine | Linked Saturn audio emulation; CMake reads and modifies `eng_ssf/scsp.c` into a generated service and compiles it, including its LFO code. The optimized DSP replacement retains the original interface and semantics; treat potentially derived portions as subject to upstream terms pending provenance review. | [Original AOSDK file-by-file license inventory](licenses/AOSDK-license.txt). Legacy MAME terms cover SCSP/LFO/DSP files, associated headers and old 68k files. They prohibit commercial use/redistribution and require complete source for modified binary distributions. |
| [Musashi 3.3](https://github.com/yaz0r/Azel/blob/4cebb24b91ed1499b8754cf992c2fc90dbfb044d/ThirdParty/aosdk/eng_ssf/m68kcpu.c) | Compiled m68kcpu.c, m68kopac.c, m68kopdm.c, m68kopnz.c and m68kops.c via AOSDK | [Exact legacy Musashi notice](licenses/Musashi-3.3-notice.txt), preserved in source and embedded in the executable as well as packaged. Its noncommercial restriction is not superseded by modern Musashi licensing. |
| [AOSDK sat_hw](https://github.com/yaz0r/Azel/blob/4cebb24b91ed1499b8754cf992c2fc90dbfb044d/ThirdParty/aosdk/eng_ssf/sat_hw.c) | Linked sound hardware glue | [File-specific BSD notice](licenses/AOSDK-sat_hw-BSD.txt), also covered by the original inventory. |
| [libvita2d](https://github.com/xerpi/libvita2d/blob/master/LICENSE) | Referenced/adapted shader materials: `shaders/texture_v.cg` and vendored `src/platform/vita/gxm_color_shaders.cpp`; the inventory covers source redistribution even where a shader path is not linked | [MIT (Sergi Granell/xerpi)](licenses/libvita2d-MIT.txt). Neptune uses native SceGxm, not a linked libvita2d/VitaGL rendering backend. |
| [minimp3](https://github.com/lieff/minimp3) | Vendored `src/platform/vita/third_party/minimp3.h`, frontend audio | [CC0 1.0](licenses/minimp3-CC0-1.0.txt); preserve its dedication and provenance. |
| [VitaSDK headers](https://github.com/vitasdk/vita-headers/blob/master/LICENSE.md) | Build headers and Vita API stubs | [MIT header license](licenses/vita-headers-MIT.txt); review actual installed toolchain/runtime libraries separately for each release. |

The AOSDK inventory also lists GPL-licensed PSF/P.E.Op.S. modules and zlib. The reviewed Lagi build list compiles the SSF sources above, not those PSF modules or the AOSDK zlib implementation. The inventory is reproduced intact for provenance, not as a claim that every AOSDK engine is linked. Its informal comments about compatibility are not permission or a waiver.

## Reference projects

| Project | License / status | Treatment |
|---|---|---|
| [pds-tools](https://github.com/blythos/pds-tools/blob/master/LICENSE) | [MIT](licenses/pds-tools-MIT.txt) | Credited asset-format and tooling reference; keep notices if material is incorporated. |
| [ATOLM](https://github.com/blythos/atolm) | No public license located at time of audit | Reference findings only; do not distribute protected source or adapted material without permission. |
| [Yabause](https://github.com/Yabause/yabause/blob/master/yabause/src/vidsoft.c) / [Vita Yabause](https://github.com/noradninja/vita-yabause/blob/master/yabause/src/vidsoft.c) | GPL-2.0-or-later in the inspected renderer files; [GPLv2 text](licenses/Yabause-GPL-2.0-reference.txt) for reference | Behavioral/format reference and tracing tools. No GPL code is claimed to be licensed under MIT. If copyrightable GPL-derived implementation is found in the linked program, resolve the incompatibility with the old noncommercial components before distributing that combination. |

Targeted provenance review: see [license audit and release checklist](docs/LICENSING.md). The absence of verbatim files or explicit imports does not establish independent authorship of adapted routines. Do not copy code from reference projects merely because it is public.

## Distribution

The existing noncommercial audio terms remain applicable even when the VPK is offered free. Include the full corresponding source for each exact modified binary, including the matching submodule, build scripts/configuration and required generated-source inputs that can lawfully be distributed (or a source-generation procedure that does not redistribute game data). Keep upstream copyrights and notices alongside the package and in the source tree. A branch URL alone or GitHub's root-only source ZIP does not constitute a complete recursive source archive.

Do not include original game data, proprietary SDK binaries, or third-party media without redistribution rights. The current build can bundle optional frontend audio and art, so those assets require separate provenance review. The software license does not grant rights to Panzer Dragoon Saga, Sega trademarks, or associated assets.

This inventory records known licenses and open review questions. It is not a blanket IP clearance or legal opinion.
