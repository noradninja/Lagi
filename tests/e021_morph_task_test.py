"""Run the native E021 adapter with controlled scheduler/model/matrix services.
Usage: python tests/e021_morph_task_test.py DISC_DIR
"""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
disc = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="lagi-e021-morph-") as temp:
    p = Path(temp)
    for header in ("kernel/graphicalObject.h", "kernel/fileBundle.h", "processModel.h", "audio/systemSounds.h"):
        path = p / header
        path.parent.mkdir(parents=True, exist_ok=True)
        path.touch()
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + [
        "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g",
        "-fsanitize=address,undefined", "-no-pie", "-I"+str(repo / "include"), "-I"+temp,
        str(repo / "tests/e021_morph_task_test.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe), str(disc / "TWN_E021.PRG"), str(disc / "DRAGONM1.MCB"), str(disc / "E021.EPK")], check=True)
