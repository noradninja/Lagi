# E.6I.4 Forbidden Zone center battle

The E.6I.2B device log reached status 0x0E after the center callback returned. The white fade persisted while battle preflight rejected BTL_A7_2.PRG. The COMMON selection (2, 7) resolves to overlay 19, subbattle 0. See E6I_NATIVE_PROGRESSION_GATE.md for the earlier investigation.

## Build

Keep the project submodule at its existing revision. From the repo root, use a separate checkout for the matched upstream sources and an existing Forbidden Zone Release build directory.

~~~powershell
git clone --no-checkout https://github.com/yaz0r/Azel.git ../Azel-center
git -C ../Azel-center checkout --detach e00955efc2ce962f0d4a6a499647a7bb8c649acc
cmake -S . -B cmake-build-vita-release -DLAGI_FORBIDDEN_ZONE=ON "-DLAGI_CENTER_AZEL_ROOT:PATH=$((Resolve-Path ../Azel-center/AzelLib).Path)"
cmake --build cmake-build-vita-release --target Lagi.vpk-vpk -j 8
~~~

An empty LAGI_CENTER_AZEL_ROOT keeps the previous rejection. The optional build checks normalized source digests and compiles the newer formation, enemies, model, projectile and 16-bit item effect interfaces privately. The pinned overlay entry, data dispatch, environment and shared battle engine remain in use. Disc 1 supplies the PRG and resources. Startup checks the selection and a minimum PRG size of 370416 bytes. Size alone does not verify file contents.

## Device checkpoint

Use a backed-up save. Activate the center normally and retain the complete lagi.log. Look for the following after the white fade begins.

~~~text
[BattleStartup] enter BTL_A7_2.PRG overlay=19 sub=0
~~~

The line confirms allocation. Check separately for fade recovery, intro camera and audio, both enemy types, targets, movement, menu and return of control after an enemy action. Stop there. The host tests use mock factories and cannot establish on-device behavior.

The formation assigns display mode 1 at its explicit assignment sites. The shared mode 2 display helper remains unimplemented. The overlay effect dispatch also has an unsupported default. Record any assertion or stalled action. Status 0x0E completion still needs a verified result and destination before onward travel can be validated.
