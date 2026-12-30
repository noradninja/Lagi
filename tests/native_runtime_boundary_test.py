"""Verify the *actual* Vita build graph, linked ELF and VPK against host-only tooling."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import zipfile

FORBIDDEN = re.compile(
    r"tools/guest_runtime(?:/|\b)|lagi_guest_(?:memory|sh2|call|record|selftest)"
    r"|lagi/guest_(?:memory|sh2|call|record|selftest|host_only)\.h"
    r"|LAGI_GUEST_COMPAT_PROBE|GuestCompatProbe|lagi::guest::",
    re.IGNORECASE,
)


def clean(text, source):
    match = FORBIDDEN.search(text.replace("\\", "/"))
    if match:
        raise RuntimeError(f"{source}: host-only code present: {match.group(0)}")


def verify(build, nm):
    commands = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    if not isinstance(commands, list) or not commands:
        raise RuntimeError("empty compile_commands.json")
    # Do not mistake stale unreferenced object files for device dependencies.
    for entry in commands:
        clean(json.dumps(entry, ensure_ascii=False), "compile database")
    ninja = (build / "build.ninja").read_text(encoding="utf-8")
    if not re.search(r"^build lagi(?:\.elf)?:", ninja, re.MULTILINE):
        raise RuntimeError("missing linked Lagi target in build graph")
    clean(ninja, "Ninja compile/link graph")
    elf = build / "lagi"
    symbols = subprocess.run(
        [str(nm), "-a", "-C", str(elf)], check=True,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
    ).stdout
    if not re.search(r"\bmain$", symbols, re.MULTILINE):
        raise RuntimeError("ELF symbol table missing main (wrong or stripped input)")
    clean(symbols, "linked ELF symbol table")
    if b"GuestCompatProbe" in elf.read_bytes():
        raise RuntimeError("startup probe string in linked ELF")
    with zipfile.ZipFile(build / "Lagi.vpk") as vpk:
        bad = vpk.testzip()
        if bad:
            raise RuntimeError(f"VPK CRC failure: {bad}")
        if vpk.read("eboot.bin") != (build / "lagi.self").read_bytes():
            raise RuntimeError("VPK eboot.bin does not match generated SELF")
        count = len(vpk.infolist())
    print(f"PASS: {len(commands)} compile entries, Ninja link graph, "
          f"linked ELF symbols, and {count} VPK entries: no host diagnostics")


def selftest():
    for value in ("tools/guest_runtime/src/a.cpp",
                  r"C:\repo\tools\guest_runtime\src\a.cpp",
                  "lagi_guest_sh2.cpp.obj",
                  "000001 T lagi::guest::selftest()",
                  "-DLAGI_GUEST_COMPAT_PROBE=1",
                  "[GuestCompatProbe]"):
        try:
            clean(value, "synthetic")
        except RuntimeError:
            continue
        raise RuntimeError(f"negative fixture accepted: {value}")
    clean("src/integration/lagi_saturn_memory_vita.cpp", "synthetic native data bridge")
    clean("lagi::field_callback::prepare_registration", "synthetic native callback")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--nm", type=Path, required=True)
    args = parser.parse_args()
    selftest()
    verify(args.build_dir.resolve(), args.nm.resolve())
