# Lagi

**Panzer Dragoon Saga / Azel — native PlayStation Vita runtime**

Lagi brings Panzer Dragoon Saga to the PlayStation Vita by running reconstructed game logic directly on the Vita's ARM CPU. It translates the original game's Saturn display and platform behavior into native Vita services, with **Neptune** handling SceGxm rendering.

This is not a Saturn emulator and does not use VitaGL. Lagi uses the original game data supplied by the player.

Instruction-level SH-2 diagnostics, if used during development, remain host-only tools. They are not compiled into the Vita executable and do not participate in gameplay. Native ARM task and platform services remain the runtime boundary.

## Disc 1 progression status

**Development update — 30 December 2026 (E.6H.22)**

The tested story route now extends from the opening through Garil Desert's boss and post-boss cinematics, into Forbidden Zone. Forbidden Zone field entry, its ordinary combat encounters and the initial and final transporter key-return camera sequences have been exercised on Vita.

**Current frontier: Forbidden Zone, after the eight key-return movements.** The central activation, separate center encounter and onward story handoff have not yet been validated. Disc 1 has therefore not been completed end to end; no percentage is claimed without a complete story/encounter checklist.

| Disc 1 progression | Current status |
| --- | --- |
| Opening movies, title screen and name entry | Working |
| Ruins, early town exploration and flight | Working on tested route |
| Excavation and Valley combat | Working on tested route |
| World map, Camp and story transitions into Garil Desert | Working on tested route |
| Garil Desert exploration, passages and ordinary encounters | Working on tested route; E.6H.22 target-readiness regression passed |
| Garil Desert boss battle, rewards and E021/E022 cinematics | Hardware validated on tested route |
| Caravan entry, shop and return to WORLD | Tested |
| Forbidden Zone field entry, ordinary battles, rewards and field returns | Hardware validated: six battles in latest run |
| Forbidden Zone transporter key-return movements, camera and travel/arrival audio | Hardware validated; both camera sequences completed |
| Forbidden Zone central activation, separate center encounter, onward progression | Not yet validated / guarded where native handlers are unavailable |
| Disc 1 ending and disc-change handoff; later discs' story | Not yet validated end to end |

The latest hardware baseline is [E.6H.21D (9b18345)](https://github.com/noradninja/Lagi/commit/9b1834575dd95690e7c88cc6f322c0af493dacdc). The E.6H.22 test confirmed the return-audio fix and the Garil battle softlock fix, with eight total completed battles across Garil and Forbidden Zone. See [the acceptance report](docs/E6H22_HARDWARE_ACCEPTANCE.md) for the evidence and [current development status](docs/STATUS.md) for scope. The merged development tree also carries the licensing and packaging changes; this combined tree has been build-checked, not independently hardware-validated.

These milestones describe the tested route, not complete parity with every optional battle, effect or interaction. **Lagi remains a work in progress; the full game is not yet playable.**

### Next milestone

E.6I continues on `feature/forbidden-zone`: audit existing field interaction bindings, central transporter activation dependencies, and the center encounter/transition readiness. Reuse native services and retain the guards for unavailable handlers. Do not force progression. The [build guide](docs/BUILDING.md), [native handoff](docs/E6H_NATIVE_HANDOFF.md) and [graphics ledger](docs/GRAPHICS_OPTIMIZATION_LEDGER.md) distinguish build checks, hardware acceptance and outstanding dependencies.

## Current capabilities

- **Game flow:** Original movies, title, name entry, town exploration, native cinematics, flight, world map, Camp, radar, menus and native save/load.
- **Combat:** Native battles with gun and laser attacks, enemy formations and lifecycles, targeting, position-dependent weakness indicators, boss transformations, victory and rewards. Some Berserk effects and encounter-specific behavior still need work.
- **Graphics:** Neptune renders original VDP1 models and sprites, textured and distorted quads, Gouraud lighting, mesh transparency, VDP2 backgrounds and rotation, windows, palettes and fades. Recent work has improved field geometry caching and cinematic presentation.
- **Audio and video:** Native game audio, ARM SCSP DSP translation and Sega FILM/Cinepak movie playback. Audio processing and synchronization have improved, although some playback issues remain.
- **Discs and saves:** Four-disc CUE/BIN selection, ISO9660 resource access and Vita storage through native save/load flows. Being able to mount all four discs does not mean their entire story is playable.

## Performance

The target is a consistent **30 FPS** on Vita hardware. The 10G hardware run measured 29.86 FPS across 3,910 Garil A5 gameplay intervals and passed Caravan pans at 30 FPS. Earlier morph-menu hardware validation recorded 30 FPS in Camp, Valley and Garil. Occasional missed deadlines remain possible, and heavier or later scenes require separate validation.

Full-resolution gameplay (960x544) is enabled by default, with a lower-resolution rendering option available for testing. The Forbidden Zone test configuration requires the explicit enablement described in the [build guide](docs/BUILDING.md).

## Known issues and incomplete coverage

| Area / subsystem | Known limitation |
| --- | --- |
| Forbidden Zone field interactions | Some targets (including the sky-laser interaction reported by the tester) are unavailable because the corresponding native handler is not present; fail-closed guards prevent the earlier invalid callback crash. |
| Forbidden Zone progression | Central activation, separate center encounter, onward story handoff and Disc 1 ending remain unvalidated. |
| Forbidden Zone combat behavior | Some formation behavior is provisional; multi-actor submergence/protection, persistent detection mesh effects, directional WEAK visibility and exact effect timing remain unverified. |
| Battle transitions (all tested areas) | Brief entry stalls interrupt audio; E.6H.22 captures recorded longest presentation intervals of approximately 1.69–1.70 s in Forbidden Zone and 1.87–1.89 s in Garil. Synchronous resource or audio scheduling attribution is not yet established. |
| Shared gun selection | Ordinary empty-target recovery is fixed and hardware validated. A separate pre-existing special-weapon substate route is not covered by that fix. |
| Garil Green Oasis exit | A brief camera-downward transition FPS drop was reported; deferred unless a similar issue recurs. |
| Other battle effects and optional content | Some Berserk effect producers, less-tested enemies, visual/timing parity and later-disc story content remain incomplete. |

A successful build or log marker alone does not certify visual parity. The current development source is ahead of earlier public releases; the milestone described here is not a new release announcement.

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
