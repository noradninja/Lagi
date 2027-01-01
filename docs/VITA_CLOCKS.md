# Vita clock requests and clean exit

Lagi reads all four clocks after platform initialization and before the
disc selector. It uses the VitaSDK ScePower application imports only.
The requests in MHz are ARM 500, GPU 222, BUS 222 and GPU XBAR 166.
The last two map to PSVshell's BUS and XBAR controls. A 500 MHz CPU
readback is not guaranteed. PSVshell uses a kernel-specific multiplier
path for that speed. When the CPU reads below 444 after the request,
Lagi tries 444. A denied request does not prevent startup.

The profile is applied once. Existing clocks at or above target are
left alone. A failed initial read skips that clock. An unverifiable
change triggers immediate rollback. On normal shutdown Lagi attempts to
restore changed values that still match its own readback. A later manual
change takes precedence. No system settings or plugin profiles are saved.

After saving, hold L + R + Start + Select together for two seconds in the
launcher or game to quit through platform shutdown. This is not a save
command. Forced termination, closing the LiveArea card and crashes can
bypass application cleanup. Suspend/resume does not force a new profile.

For hardware validation, launch without a forced plugin profile. Check
the [Clocks] active MHz line, quit with the shortcut, and copy lagi.log
before relaunching. Compare exit MHz with each before value. Repeat
with an existing profile to verify higher clocks are preserved.

References

- https://github.com/vitasdk/vita-headers/blob/master/include/psp2/power.h
- https://github.com/Electry/PSVshell/blob/master/src/oc.c
