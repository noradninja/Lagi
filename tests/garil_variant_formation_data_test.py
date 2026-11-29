"""Disc-backed regression for the A5 variant formation constructor.
Run: python tests/garil_variant_formation_data_test.py /path/to/BTL_A5.PRG
"""
import pathlib
import struct
import sys

base = 0x06054000
data = pathlib.Path(sys.argv[1]).read_bytes()
assert len(data) == 418316
def words(ea, count):
    return struct.unpack_from(">" + "H" * count, data, ea-base)
def vectors(ea):
    values = struct.unpack_from(">9i", data, ea-base)
    return [values[i:i+3] for i in range(0,9,3)]
assert vectors(0x060AD13C) == [(57344,0,-102400),(-20480,0,110592),(-114688,0,8192)]
assert vectors(0x060AD160) == [(57344,-45056,-102400),(-20480,-45056,110592),(-114688,-45056,8192)]
assert data[0x060AD5B8-base:0x060AD5B8-base+6] == bytes([2,1,0,3,0,1])
assert words(0x06054FAC,6) == (0x5332,0x4200,0x321C,0x4208,0x323C,0x6122)
assert words(0x06054FC4,6) == (0x5332,0x321C,0x903E,0x4208,0x323C,0x5121)
assert words(0x06054FDC,6) == (0x5332,0x4200,0x321C,0x4208,0x323C,0x5122)
assert words(0x06054760,4) == (0xD33A,0x0EC4,0xA005,0x70F7)
assert words(0x06054768,7) == (0x905A,0xE101,0xD338,0x0E14,0x9057,0x61E3,0x0E36)
cmake = (pathlib.Path(__file__).resolve().parents[1] / "CMakeLists.txt").read_text()
for required in ("const u8 dirBase = pParent->mF1_pad5[0];",
                 "const sSaturnPtr posTable = formationEA;",
                 "pThis->mF1_pad5[0] = 0;",
                 "pThis->mF1_pad5[0] = 1;",
                 "A5 inline variant formation boundary changed"):
    assert required in cmake, required
print("PASS A5 inline formation vectors, direction rows and native constructor anchors")
