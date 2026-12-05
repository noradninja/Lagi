"""Compile actual followup adapter and original Azel VDP2 font/icon bodies.
Usage: python tests/garil_boss_growth_followup_native_test.py AZEL_LIB DISC_DIR
"""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
azel, disc = map(Path, sys.argv[1:])
source = (azel / "VDP2.cpp").read_text()
# Extract function bodies exactly, excluding unrelated rendering dependencies.
def body(signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end] + "\n"

with tempfile.TemporaryDirectory(prefix="lagi-growth-followup-") as temp:
    p = Path(temp)
    (p / "battle").mkdir()
    (p / "battle/battleGenericData.h").touch()
    (p / "commonOverlay.h").touch()
    (p / "vdp2_font.inc").write_text("".join(body(s) for s in (
        "void vdp2DebugPrintSetPosition(", "int drawStringLargeFont(",
        "int drawLineLargeFont(", "void vdp2PrintfLargeFont(", "void displayObjectIcon(")))
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + [
        "-std=c++17", "-Wall", "-Wextra", "-Werror", "-Wno-unused-variable", "-Wno-unused-parameter", "-Wno-sign-compare",
        "-O1", "-g", "-fsanitize=address,undefined", "-no-pie", "-I" + str(repo / "include"), "-I" + temp,
        str(repo / "tests/garil_boss_growth_followup_native_test.cpp"), "-o", str(exe)
    ], check=True)
    subprocess.run([str(exe), str(disc / "BTL_A3.PRG"), str(disc / "COMMON.DAT")], check=True)
