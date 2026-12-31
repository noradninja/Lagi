"""Run with the configured center build and Disc 1 archive. No disc files are committed."""
import os
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

repo = Path(__file__).resolve().parents[1]
generated = Path(sys.argv[1]).resolve() / "azel_upstream"
wave = (generated / "shared_vdp2PlaneTask.cpp").read_text()
start = wave.index("void updateWaveDistortionParams(")
wave = wave[start:wave.index("\n}", start) + 2]
shader = (repo / "shaders/scene_nbg0.cginc").read_text()
host = (repo / "tests/scene_nbg0_test.cpp").read_text().split("int main()")[0]

with TemporaryDirectory() as tmp, ZipFile(sys.argv[2]) as disc:
    work = Path(tmp)
    (work / "wave.inc").write_text(wave)
    (work / "scalar.inc").write_text(host)
    (work / "scene_shader.inc").write_text(shader.replace(".xy", ".xy()").replace(".zw", ".zw()"))
    sine = struct.unpack_from(">4096i", disc.read("COMMON.DAT"), 0x16e80)
    assert sine[1024] == 65536 and sine[3072] == -65536
    (work / "sine.bin").write_bytes(struct.pack("<4096i", *sine))
    for name, base, palette in [("BTL_A7_2", 0x1f000, 0x060a5638), ("BTL_X0", 0x1e000, 0x060b28ec)]:
        env = (generated / "center" / (name + "_env.cpp")).read_text()
        assert "allocateHeapForTask(pThis, 2 * 0xC00)" in env
        assert "setupCinematicBarData(1, { reinterpret_cast<u32*>(dmaRows)" in env
        assert env.index("updateWaveDistortionParams(") < env.index("serializeNativeLineTable(") < env.index("drawCinematicBar(1)")
        assert f'loadFile("FNS_A7_2.PNB", getVdp2Vram({base:#X})'.lower() in env.lower()
        prg = disc.read(name + ".PRG")
        assert struct.pack(">I", 0x06014274) in prg
        offset = palette - 0x06054000
        vram = bytearray(0x81000)
        for file, pos in [("FNS_A7_2.SCB", 0x10000), ("FNS_A7_2.PNB", base)]:
            data = disc.read(file)
            vram[pos:pos+len(data)] = data
        vram[0x80a00:0x80a20] = prg[offset:offset+32]
        (work / (name + ".bin")).write_bytes(vram)
    test = Path(__file__).resolve().with_suffix(".cpp")
    cmd = (["cl", "/nologo", "/EHsc", "/O2", "/std:c++17", "/I.", "/I"+str(repo/"include"), str(test), "/Fe:test.exe"]
           if os.name == "nt" else
           ["c++", "-std=c++17", "-O2", "-I.", "-I"+str(repo/"include"), str(test), "-o", "test.exe"])
    subprocess.run(cmd, cwd=work, check=True)
    subprocess.run([str(work/"test.exe")], cwd=work, check=True)
