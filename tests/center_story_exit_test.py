"""Run from a developer shell with a center build and a user-supplied Disc 1 ZIP."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zipfile

root = Path(sys.argv[1]).resolve() / "azel_upstream"
source = (root / "kernel_moduleManager.cpp").read_text()
with zipfile.ZipFile(sys.argv[2]) as disc:
    main = disc.read("1ST_READ.PRG")
    common = disc.read("COMMON.DAT")
    movie = disc.read("MOVIE.DAT")
    assert disc.getinfo("EVT029.CPK").file_size == 17126288
    assert disc.getinfo("EVT029.FNT").file_size == 466
    assert disc.getinfo("BTL_X0.PRG").file_size == 446076

def read(address, kind="H"):
    return struct.unpack_from(">" + kind, main, address - 0x06006000)[0]

def literal(pc):
    op = read(pc)
    assert op >> 12 == 0xd
    return read((pc + 4 & ~3) + (op & 255) * 4, "I")

for status, pc, dest in [(14, 0x06027d0a, 0x060283f2), (15, 0x06027d1a, 0x0602836a)]:
    entry = 0x06027aa8 + read(0x06027aac + 2 * (status - 1), "h")
    assert entry == (pc if status == 14 else pc - 12)
    assert read(pc) >> 12 == 10 and pc + 4 + 2 * (read(pc) & 4095) == dest
    assert read(pc + 2) == 0xe400 + status + 1
    assert literal(dest) == 0x06027110
assert literal(0x06027d0e) == 0x0604a3f8 + 5
assert read(literal(0x06027d10), "B") == 0x20
assert common[0x12ec8:0x12ece] == bytes.fromhex("0402 0005 0403")
assert common[0x12f9c:0x12f9e] == bytes([2, 8])
ptr = struct.unpack_from(">I", common, 0x6f8)[0] - 0x200000
assert common[ptr:].split(b"\0", 1)[0] == b"BTL_X0.PRG"
assert movie[0x758 + 11 * 8:0x758 + 11 * 8 + 2] == b"\xff\xff"
player = (root / "movie_movie.cpp").read_text()
assert "{0x0C, 0x01, 0xFFFF}, // 0x05" in player
assert '"EVT029.CPK"' in player and '"EVT029.FNT"' in player

def section(begin, end):
    i = source.index(begin)
    return source[i:source.index(end, i)]

# Compile the generated switch arms and actual state-1 decision with host task services.
cases = section("case 0x0E: // MAIN", "case 0x0C: // MAIN")
decision = section("if (gGameStatus.m4_gameStatus == 0x0E)\n        {", "//06027574")
request = section("if (gGameStatus.m8_nextGameStatus == 0)\n    {", "\n    return 0;")
with tempfile.TemporaryDirectory() as work:
    path = Path(work)
    (path / "cases.inc").write_text(cases)
    (path / "decision.inc").write_text(decision)
    (path / "request.inc").write_text(request)
    test = Path(__file__).resolve().with_suffix(".cpp")
    exe = path / "test.exe"
    command = (["cl", "/nologo", "/EHsc", "/std:c++17", "/I.", str(test), "/Fe:test.exe"]
               if os.name == "nt" else
               [os.environ.get("CXX", "c++"), "-std=c++17", "-I.", str(test), "-o", str(exe)])
    subprocess.run(command, cwd=path, check=True)
    subprocess.run([str(exe)], cwd=path, check=True)
print("PASS Disc 1 exit targets, flag, movie, X0 selection and generated native exits")
