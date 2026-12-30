# Building Lagi

**Updated 21 December 2026.** Use the P1.4B.11 production profile for field regression.

## Requirements

Windows 11, Python 3, CMake, Ninja, VitaSDK, Sony `psp2cgc.exe`, Git and your own Panzer Dragoon Saga CUE/BIN images.

The known home layout is `E:\dev\Lagi`, `E:\dev\VitaSDK` and `E:\PSVITA\sdk\host_tools\bin\psp2cgc.exe`. The work-machine layout uses `C:\Dev\Lagi`, `C:\Dev\VitaSDK` and `C:\Dev\sdk\host_tools\bin\psp2cgc.exe`.

## Update the checkout

After merging the development branch, `main` is the integration baseline:

```powershell
# Run inside the Lagi repository on either machine.
git status --short
git switch main
git pull --ff-only origin main
git -c core.longpaths=true submodule update --init --recursive
git rev-parse --short HEAD
```

Preserve local edits before switching. The Azel submodule stays pinned; Vita-specific changes are maintained outside it.

## Build from PowerShell

Run the same command at home or work from the repository root.

```powershell
.\tools\build_vita.ps1
```

The wrapper detects the installations above. Set VITASDK and PSP2CGC
to override detection. It configures Release with Ninja, applies
[the production profile](../cmake/LagiProduction.cmake) and builds
Lagi.vpk-vpk with eight jobs. Use -Jobs 16 to change concurrency.
Output is `cmake-build-vita-production\Lagi.vpk`.

Use `.\tools\build_vita.ps1 -Diagnostics` for per-frame outliers,
placement counters and timing windows in a separate
`cmake-build-vita-diagnostics` directory. Add -ConfigureOnly to
either invocation for cache inspection. Keep local SDK paths and
optional DSP captures outside the shared configuration.

## Direct CMake alternative

With VITASDK and PSP2CGC set and VitaSDK bin on PATH, run

```powershell
cmake -S . -B cmake-build-vita-production -G Ninja -C cmake/LagiProduction.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-vita-production --target Lagi.vpk-vpk --parallel 8
```

The profile reapplies all 94 switches from the accepted 10G build
and enables compact field reporting. It includes E021, E022,
Caravan, shop, fixed pacing and all three field optimizations at
960x544. For detailed logging append -DLAGI_FIELD_COMPACT_LOG=OFF
after the profile and use a separate build directory. Individual
experimental options retain their prior defaults outside the profile.

## Device testing

Place your own discs under `ux0:data/lagi/Disc 1/` through `Disc 4/`, with matching `.cue` and `.bin` files. The latest runtime log is `ux0:data/lagi/lagi.log`. For crashes, archive that log, the video, the core dump and the matching unstripped `lagi.velf`/executable together.

Our main authored test path runs from the title and Ruins through flight, Excavation, Valley, Canus/camp and Garil. See the [graphics ledger](GRAPHICS_OPTIMIZATION_LEDGER.md) for device results. A completed VPK is only a build result, not a runtime or rendering acceptance result.

Shaders are in `shaders/`. Portable and original-data fixtures live in `tests/`; logging/performance tools live in `tools/`. The SCSP DSP runtime ARM backend is the default and does not require a `dsp_backend.txt` override.


## Native execution boundary (E.6H.15, Forbidden Zone branch)

The bounded SH-2 diagnostic is strictly a host development tool under
`tools/guest_runtime/`. Do not compile or link it into the Vita binary, expose
its include directory to the device target, or route native task callbacks
through it. No device flag enables it. The former startup probe is retired;
if updating an older build directory, remove its stale cache option with
`-U LAGI_GUEST_COMPAT_PROBE` when configuring.

For a Release/Ninja build, add `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` at
configuration and run the boundary audit after building the VPK:

```powershell
python tests/native_runtime_boundary_test.py --build-dir cmake-build-vita-production --nm "$env:VITASDK/bin/arm-vita-eabi-nm.exe"
```

This checks the actual compile/link graph, unstripped linked ELF symbols,
absence of the retired probe string and the VPK CRC/SELF match. Stale object
files in a reused build directory are not treated as linked dependencies.
The host diagnostics use their own independent test driver:
`tests/guest_runtime_test.ps1` from an MSVC developer environment.

## License / release requirements

See [Licensing and release checklist](LICENSING.md) before distributing a VPK. Every new VPK includes the scoped project license and third-party notices; publish the matching complete corresponding source and review dependency and asset provenance separately. Free, noncommercial distribution does not remove the current audio license requirements.
