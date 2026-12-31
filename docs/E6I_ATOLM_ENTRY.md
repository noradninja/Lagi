# E.6I.6 | Center clouds and Atolm entry

Use 409f92d on feature/forbidden-zone. This replaces the E.6I.5 test
request. No separate run of that build is needed. Use the E.6I.4 CMake
profile with the full e00955ef AzelLib checkout. Reconfigure before building.
The pinned Azel tree remains in use for the rest of the runtime.

## Renderer

The center encounter in e6L4lagi.log reports BGON 011B, CHCTLA 0101,
PNCN0 80A0, SCRCTL 040E, WCTLA 0003, CCCTL 0143, PRINA 0604, PRIR 0003,
PRISA 0405 and a disabled NBG0. RBG0 has priority 3, NBG0 has 4 and
the primary sprite priority is 5. Neither previous priority band admitted it.
The shared additive pass now draws this middle band after RBG0 and before
primary sprites, once. Both native environments load FNS_A7_2.SCB and
FNS_A7_2.PNB and use the same ordering and wave parameters. Their different
map bases (1F000 and 1E000) remain owned by each environment. There is no
replacement texture or opacity override.

The NBG0 host script still required linear filtering even though the current
renderer sets both texture filters to point. The test now checks both actual
point settings, pass order and late-pass exclusion. Sampling settings did
not change. The scalar test cannot verify Vita pixels or frame rate.

## Battle

After EVT029, COMMON requests 02/08 which Azel remaps to overlay 14/0.
Disc 1 BTL_X0.PRG at 060B286C points to 060B257C, whose first word is
06060D94 (formation 0). The environment address at 060B2874 is 0605498A.
Both are present in the native dispatch. Other X0 encounters remain closed.
The updated Azel sources supply the enemy, formation, environment, hit
model and bolt services. The native camera grid uses typed fields instead
of offsets into a polymorphic C++ work area. Model owners register typed
cleanup. No embedded PRGs or additional CPU interpreter are required.

The newer upstream enemy still has unfinished beam, laser, death particle,
camera, collision, debug and lightning routines. Each reached omission
reports [X0Missing] once per site with the function and generated line.
No substitute damage or animation is supplied. The result of status 10
and subsequent disc progression have not been enabled in this build.

## Validation

The Release package passed the native boundary and archive checks. The
startup mock covers X0 selection, wrong slots, truncation, failed allocation
and retry. The disc-backed test checks both callback addresses, environment
priorities and asset presence. Run tests/center_story_exit_test.py with the
build directory and a Disc 1 ZIP, then the battle startup and scene NBG0
PowerShell tests from an MSVC developer shell.

On device use a backed-up pre-center save. Check the clouds against the
sky and model silhouettes during camera motion. Finish the center battle
and watch EVT029 without skipping. Look for overlay 14 sub 0 entry, check
clouds again, targeting, movement and one exchange with control restored.
Keep the full log even if a transition stalls. Stop before victory.
