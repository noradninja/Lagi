# Lagi

**Panzer Dragoon Saga / Azel — native PlayStation Vita runtime**

Lagi brings Panzer Dragoon Saga to the PlayStation Vita by running reconstructed game logic directly on the Vita's ARM CPU. It translates the original game's Saturn display and platform behavior into native Vita services, with **Neptune** handling SceGxm rendering.

This is not a Saturn emulator and does not use VitaGL. Lagi uses the original game data supplied by the player.

Instruction-level SH-2 diagnostics, if used during development, remain host-only tools. They are not compiled into the Vita executable and do not participate in gameplay. Native ARM task and platform services remain the runtime boundary.

## Where development stands

**Development update — 21 December 2026**

Lagi has progressed from the opening scenes through the Ruins, Excavation, the Valley and Garil Desert, including the area's boss battle and both post-boss cinematics, including the return to Camp.

The earlier VitaTV validation (2e321ea) confirms 30 FPS during stationary and active dragon morphing in Camp, Valley and Garil Desert, and normal combat. The report records 97 PASS, zero FAIL, two untested Urchin checks and a pending combat checkbox corroborated by the measured 30 FPS and runtime log.

| Disc 1 progression | Current status |
| --- | --- |
| Opening movies, title screen and name entry | Working |
| Ruins, early town exploration and flight | Working |
| Excavation and Valley combat | Working |
| World map, camp visits and story transitions into Garil Desert | Working |
| Garil Desert exploration, passages and encounters | Working along the tested story route |
| Garil Desert boss battle and rewards | Hardware validated |
| First post-boss cinematic (E021) | Hardware validated |
| Second post-boss cinematic (E022) and return to Camp | Hardware validated on the tested route |
| Caravan | Entry, shop and WORLD return tested |
| Forbidden Zone | Unlocked on the tested save. Field entry pending |
| Remaining Disc 1 story and later discs | Not yet fully implemented or validated |

These milestones describe the tested progression route, not complete parity with every optional encounter, effect or interaction in the Saturn game. **Lagi is still a work in progress, and the full game is not yet playable.**

### What we are working on next

The next milestone is enabling and testing Forbidden Zone entry on
`feature/forbidden-zone`. The [Caravan handoff](docs/E5_CAMP_CARAVAN_MORPH_AUDIO_AUDIT.md)
records status 61, mode 3 with zero model submissions. Trace the existing
field admission path and preserve the authored unlock and save state.

The [production profile](docs/BUILDING.md) on `main` includes the 10G
field optimizations. The [11 device regression](docs/Lagi_P14B11_validation.html)
is pending. The [graphics ledger](docs/GRAPHICS_OPTIMIZATION_LEDGER.md)
distinguishes hardware results from build checks.

## Current capabilities

- **Game flow:** Original movies, title, name entry, town exploration, native cinematics, flight, world map, Camp, radar, menus and native save/load.
- **Combat:** Native battles with gun and laser attacks, enemy formations and lifecycles, targeting, position-dependent weakness indicators, boss transformations, victory and rewards. Some Berserk effects and encounter-specific behavior still need work.
- **Graphics:** Neptune renders original VDP1 models and sprites, textured and distorted quads, Gouraud lighting, mesh transparency, VDP2 backgrounds and rotation, windows, palettes and fades. Recent work has improved field geometry caching and cinematic presentation.
- **Audio and video:** Native game audio, ARM SCSP DSP translation and Sega FILM/Cinepak movie playback. Audio processing and synchronization have improved, although some playback issues remain.
- **Discs and saves:** Four-disc CUE/BIN selection, ISO9660 resource access and Vita storage through native save/load flows. Being able to mount all four discs does not mean their entire story is playable.

## Performance and known limitations

The target is a consistent **30 FPS** on Vita hardware. The 10G hardware run measured 29.86 FPS across 3,910 Garil A5 gameplay intervals and passed Caravan pans at 30 FPS. Occasional missed presentation deadlines remain possible; heavier boss transformations and later scenes require separate validation.

Full-resolution gameplay (960×544) is enabled by default, with a lower-resolution rendering option available for testing. Further graphics and audio optimization, missing effects and story coverage remain part of ongoing development.

The current development source is ahead of earlier public releases. The milestone described here is not a new release announcement. Refer to the build documentation and development ledger for the tested feature configuration.

## Disc setup

Supply your own legally obtained disc images in the appropriate folders:

```text
ux0:data/lagi/
  Disc 1/
    <disc>.cue
    <disc>.bin
  Disc 2/
  Disc 3/
  Disc 4/
```

Only present discs appear in the selector. No copyrighted game files are included in the repository. The selector is documented in [disc selection](docs/DISC_SELECTION_FRONTEND.md).

![Disc selection on Vita](docs/images/iso-loader-accepted-960x544.png)

## How Lagi is organized

```text
Original PDS disc data
       |
Azel — game logic, tasks and script state
       |
Lagi — native Vita services and presentation bridge
       |
Neptune — SceGxm rendering
       |
     PS Vita
```

**Azel decides. Lagi services. Neptune renders.**

We work from the original game's code and data rather than simulating individual scenes or attacks with custom Vita substitutes. `extern/Azel` stays pinned to upstream; Vita adaptations live in Lagi.

## Documentation and builds

Start with the [build instructions](docs/BUILDING.md) and [documentation guide](docs/README.md). The [November status report](docs/STATUS.md) and dated engineering notes preserve earlier milestones, source addresses and test evidence. The technical details for Berserk support are in [Disc 1 Berserks](docs/BERSERKS_DISC1.md) and [battle effects recovery](docs/BATTLE_EFFECTS_RECOVERY.md).

For the current public-facing progress summary, refer to the development update at the top of this README.

## AI-assisted development

Lagi uses AI-assisted development for research, implementation, debugging and documentation. I direct the architecture and priorities, and the results are checked against Azel, original disc data and real Vita behavior. A successful build or host test is not a substitute for hardware acceptance.

## Credits and legal

Lagi uses **Azel** as its reconstructed runtime and credits **ATOLM**, **pds-tools**, **Yabause / Vita Yabause**, **libvita2d**, **AOSDK**, **Musashi**, **minimp3** and the wider Sega Saturn reverse-engineering community.

Lagi is intended for free, noncommercial distribution. The project's original code is covered by the scoped [MIT license](LICENSE); upstream and third-party portions retain their original terms. The current linked audio dependencies carry legacy noncommercial and source-distribution requirements, so the complete VPK is not MIT-only. See [third-party notices](THIRD_PARTY_NOTICES.md), [license texts](licenses/) and the [release checklist](docs/LICENSING.md).

Panzer Dragoon Saga and its assets belong to Sega and their respective rights holders. Lagi is an independent community project; users must supply game files they are entitled to use.
