# Neptune — native Vita rendering architecture and feature map

For all new graphics work, apply the [PowerVR SGX543MP4+ engineering standard](NEPTUNE_POWERVR_GRAPHICS_STANDARD.md) and consult the [optimization ledger](GRAPHICS_OPTIMIZATION_LEDGER.md) before proposing changes.

**Current context (20 November 2026):** Neptune's common rendering design remains in use for native A3/A5 battles and Garil's VDP1 horizon sprites. The detailed October measurements and scene coverage below are historical. [Status](STATUS.md) covers current acceptance; [battle effects recovery](BATTLE_EFFECTS_RECOVERY.md) covers unfinished original visual producers.

This reference describes Neptune's rendering architecture and feature coverage as of October 12, 2026, on `feature/menu-save-load-restoration`. It distinguishes implemented functionality from hardware-validated results. Neptune provides native rendering services for Azel rather than emulating the Saturn or replacing Azel's task graph.

## Responsibility and frame flow

The rendering pipeline separates game state, transport and presentation. **Azel** determines scene behavior and Saturn display state; **Lagi** captures and transports it; **Neptune** renders it. Azel owns game tasks, cameras, model transforms, lighting selectors, VDP1 commands, VDP2 registers and VRAM/CRAM, animation, particle behavior, priorities and fades. Lagi captures and adapts native state without duplicating game decisions. Neptune consumes a published, stable frame and translates it to **SceGxm/SGX** draw and sampling operations; VitaGL is not used.

```text
Azel task graph / VDP1 commands / VDP2 state
       |
       v
Lagi native capture + resource adapters
       |  begin_frame -> runTasks -> publish_frame
       v
Immutable presentation frame / model and UI submissions
       |
       v
Neptune render thread -> SceGxm -> selected display framebuffer
```

The producer/consumer presentation-slot boundary also serves movie and front-end presentation. Native model identity and texture generations are tracked separately; static and dynamic submissions share the rendering service. Scene-specific texture identifiers, hand-authored draw order and replacement cameras are not part of this architecture.

## VDP1 — geometry, sprites, effects

| Feature | Current Neptune service / behavior |
| --- | --- |
| Textured polygonal models | Adapts native Azel processed models and Saturn polygon records; triangulates original quads for GXM while retaining per-quad attributes. |
| Town and field geometry | Shared renderer; field and town have distinct established coordinate/winding conventions, not separate game renderers. |
| Dynamic actors | Native task-owned model submissions, including Edge, dragon and rider, with captured transforms and resource identities. |
| Normal and scaled sprites | Translates Azel VDP1 UI commands, coordinates, source addresses and color/pixel mode state. |
| Distorted quads, polylines and cursor/effects | VDP1 command-oriented rendering, including HUD/LCS and line-based effects; support varies by command path. |
| Textures and palettes | Saturn VDP1 texture decode/cache, palette dependency and selective VRAM/CRAM invalidation; geometry-only changes need not force texture reupload. |
| Gouraud | Four-corner RGB555 values and native lighting modes are retained; GXM shaders interpolate corner/scanline color. Flat-authored faces retain their unlit appearance. |
| Directional lighting | Native per-submission vector, color and falloff captured from Azel and consumed by lit meshes; cached static lighting can refresh independently of geometry. |
| Point lights | A11D selector capture, native matrix-relative point evaluation, signed model-space vector, native colors/falloff and single-consumption path; **recent point-light color and correction verified working on hardware**. |
| Shadows and transparency | Existing mesh-shadow/stipple behavior, polygon opacity and native composition conventions. |
| Particles | Azel owns animation, orbits and lifetimes. Neptune draws native animated-quad sprites, sparkle/orb and trail Gouraud color tables, rays and other world effects. |
| Depth and ordering | Preserves producer world depth, normalized sprite depth and native sort metadata; separates background/world effects/screen overlays without hard-coded item identity. |
| Filtering | World/map/radar paths preserve intended point sampling; selected scaled UI, menus and title use screen-space dithered sampling with hardware bilinear available for comparison. |
| Diagnostics | Textured, textured-Gouraud, grayscale-lighting, polygon-color and wireframe modes are exposed by `Vdp1RenderMode`. |

### Lighting detail

The point-light implementation is **not** an invented modern inverse-square shader. It reconstructs native selector push/pop/reset and the SH7604-style distance, integer root, division and cutoff operations. The bridge captures light state at the actual `addObjectToDrawList()` boundary. `SubmissionState::nativeModelLight` is already transformed into model space; Neptune consumes this model-space vector without a second rotation. The field collection effect is intentionally scoped to dragon/rider on original Saturn hardware, not the environment. Town and environment lighting originates from their respective native task paths. The special light position uses the original *transform-and-add* matrix operation, unlike ordinary directional vectors.

**Validation status:** the recent point-light position correction and color output are confirmed working on hardware by the project maintainer. Earlier out-of-range zero-vector captures were resolved by restoring position translation. Host math tests and shader compilation remain additional implementation checks, not the basis for this visual acceptance. See [NATIVE_POINT_LIGHT_RESTORATION.md](NATIVE_POINT_LIGHT_RESTORATION.md).

### Particle ordering

World-space particles, rays and pickup effects are composed behind the native pickup NBG1 panel and NBG3 glyphs. Late screen overlays, including the radar, are composed in front. The classification uses Azel's submitted world-depth metadata rather than texture names. The animated-quad adapter `lagiDrawParticleWithColorTable` preserves Saturn-authored Gouraud tables, including frame-indexed orb colors and overlapping trail windows. See [PICKUP_COMPOSITION.md](PICKUP_COMPOSITION.md).

## VDP2 — backgrounds and composition

| Feature | Current Neptune service / behavior |
| --- | --- |
| Normal scroll backgrounds | NBG tile/map/palette interpretation, including title, menus, D5 keyboard and NBG3 text. |
| Rotation backgrounds | RBG0 maps, rotation parameters, coefficient-driven sampling and A/B-related state from Azel. |
| VRAM/CRAM | Captured Saturn memory and live palette state, dependency-aware updates and selective invalidation. |
| Windows | Native VDP2 line/window masks and layer visibility/composition. |
| Priorities | Composes VDP2 layers and VDP1 world/UI passes using native state and producer ordering metadata. |
| Color calculation and fades | VDP2 color offsets, fade color/direction and per-frame native state. |
| Line effects | Line scroll, subtitle matte/black bars and other line/window composition. |
| Front-end | Title high-resolution mode, name-entry backgrounds, keyboard, text, save/load and System menu presentation. |
| Field backgrounds | Sky, rotation backgrounds, mountain/horizon layering and scene presentation; incorrect floor/map interpretation remains under investigation. |
| Sampling and output | Source-raster VDP2 interpretation on SGX, then final sampling/scaling to the selected Vita framebuffer; point-exact game backgrounds and dithered scaled UI where selected. |

The RBG0 interpretation path resolves Saturn source pixels into a source-sized RGBA surface before GPU point scaling. This avoids repeatedly executing expensive map/coefficient interpretation at the larger output size. The current title mode uses a 720×408 framebuffer, gameplay defaults to 480×272 (with optional 960×544 configuration), and Cinepak has its own presentation mode. These are **selected framebuffer/display modes**, not a claim that everything is rendered to a full-resolution intermediate.

## Shared composition and movie integration

Neptune composes 3D geometry, depth-aware VDP1 world effects, VDP2 background layers, UI backing tiles, text, late HUD sprites and fades in the required native order. This is a generalized presentation service, not a collection of special cases for individual screens. The movie backend demuxes Sega FILM and decodes Cinepak separately; Neptune handles the SGX-assisted video presentation, matte, native VDP2 subtitles and fades. Audio is outside Neptune.

## Source navigation

- `src/platform/vita/neptune_renderer.cpp` — native SceGxm renderer and composition implementation.
- `include/lagi/vdp1_renderer.h` — model layout, rendering modes and prepare/submit API.
- `include/lagi/lagi_render_bridge.h` — published Azel model, transform, light and VDP1 UI command state.
- `include/lagi/lagi_point_light.h` — portable native point-light evaluator.
- `include/lagi/lagi_particle_color_adapter.h` — native animated particle Gouraud adapter.
- `shaders/` — texture, Gouraud, dithering, RBG/VDP2 and video programs.
- [ARCHITECTURE.md](ARCHITECTURE.md), [DITHER_PERFORMANCE.md](DITHER_PERFORMANCE.md), [RADAR_PRESENTATION.md](RADAR_PRESENTATION.md), [NATIVE_POINT_LIGHT_RESTORATION.md](NATIVE_POINT_LIGHT_RESTORATION.md) — implementation context and validation limits.

## Architectural boundaries and implementation characteristics

Azel remains the source of VDP commands, scene and task state, lighting selectors and ordering. Lagi captures transforms, colors and palette metadata at the native submission boundary rather than reconstructing them from scene names or texture identifiers. Neptune uses SGX for rasterization, sampling and composition, with native integer math retained where Saturn behavior depends on it.

The same rendering infrastructure serves fields, towns, menus and cinematics. Sampling exceptions, including point-filtered radar elements, follow the requirements of the original presentation. Frame ownership and resource lifetime are managed across the producer/consumer boundary. Feature descriptions distinguish source-level implementation, host-side verification and visual confirmation on Vita hardware.

## Future Saturn-style model rasterization experiment

Benchmark projecting model vertices with Azel's native fixed-point transform,
clip and projection routines, including conversion to integer Saturn screen
coordinates. Reuse projected shared vertices where the model instance and
projection state match. Preserve the local origin and scale the projected
coordinates to the Vita viewport only after Saturn pixel quantization.

For textured quads, evaluate a batched GXM strip path. Step along opposite
edges in VDP1 texture-row order and emit screen-space triangles with matching
UVs. Use constant clip-space W and point sampling for screen-linear UV
interpolation. Carry depth independently for Neptune's existing depth tests.
Start with the existing subdivision budget and compare adaptive row splits
against a one-strip-per-source-row reference.

This approximates the VDP1 mapping shape. GXM still uses triangle coverage,
so edge pixels, degenerate quads and repeated writes can differ from VDP1.
Compare against Saturn captures of a steeply angled face and a slow camera
pan. Measure CPU projection and batch preparation separately from GPU time
on a busy Deep Valley Gulch frame against the 33 ms frame budget.
