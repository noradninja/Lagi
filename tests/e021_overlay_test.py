"""Run the E021 overlay preparation adapter with controlled native services.
Usage: python tests/e021_overlay_test.py DISC_DIR
"""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
disc = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="lagi-e021-overlay-") as temp:
    p = Path(temp)
    header = p / "lagi/e021_mounted_admission.h"
    header.parent.mkdir()
    header.touch()
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + [
        "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g",
        "-fsanitize=address,undefined", "-no-pie", "-I"+temp,
        str(repo / "tests/e021_overlay_test.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe), str(disc / "TWN_E021.PRG")], check=True)
