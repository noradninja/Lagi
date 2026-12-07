"""Verify the Disc 1 E022 route without enabling its runtime loader.

Usage: python tests/e022_entry_trace_test.py <extracted Disc 1 directory or zip>
"""
import argparse
from pathlib import Path
from zipfile import ZipFile


def verify(read):
    common = read('COMMON.DAT')
    base = 0x200000

    def at(address, size):
        offset = address - base
        return common[offset:offset + size]

    def route(status):
        mode, selector = at(0x212EAC + 2 * status, 2)
        assert mode == 1
        town, sub = at(0x2166E4 + 2 * selector, 2)
        ptr = int.from_bytes(at(0x2165D8 + 16 * town, 4), 'big')
        name = common[ptr - base:].split(b'\0', 1)[0].decode('ascii')
        return selector, town, sub, name

    assert route(0x0C) == (0x16, 9, 0, 'TWN_E021.PRG')
    assert route(0x0D) == (0x17, 10, 0, 'TWN_E022.PRG')
    # 0E is a battle descriptor, not proof that E022 exits directly to it.
    assert at(0x212EAC + 2 * 0x0E, 2) == bytes((4, 2))

    prg = read('TWN_E022.PRG')
    epk = read('E022.EPK')
    assert len(prg) == 49208 and len(epk) == 3500208
    assert epk[:32].hex() == '0000001801100000562200000000003c00000f32000008d1000002e400000002'

    def literal(offset):
        insn = int.from_bytes(prg[offset:offset + 2], 'big')
        assert insn >> 12 == 0xD  # SH-2 MOV.L @(disp,PC),Rn
        pool = ((offset + 4) & ~3) + (insn & 0xff) * 4
        return int.from_bytes(prg[pool:pool + 4], 'big')

    for offset, target in ((0x16, 0x0602B400), (0x1C, 0x0602B400),
                           (0x24, 0x0602C166), (0x92, 0x06054312),
                           (0x98, 0x06054C78), (0xA0, 0x06056B90),
                           (0xA6, 0x0605BB2C)):
        assert literal(offset) == target, hex(offset)
    assert prg[0x18:0x1C] == bytes.fromhex('430be4ff')
    assert prg[0x20:0x24] == bytes.fromhex('420be445')

    for offset, name in ((0x2A5, 'E022.EPK'), (0xA014, 'COMMON3.MCB'),
                         (0xA020, 'COMMON3.CGB'), (0xA02C, 'CAMPMP3.MCB'),
                         (0xA038, 'CAMPMP3.CGB'), (0xA540, 'CAMPSCR2.SCB'),
                         (0xA550, 'CAMPSCR2.PNB')):
        expected = name.encode('ascii') + b'\0'
        assert prg[offset:offset + len(expected)] == expected, name
        assert read(name), name
    # These names are present; their actual runtime use is not established.
    assert read('E22SE.BIN') and read('E22SE.SEQ')
    print('E022 Disc 1 entry route, literal targets and resource evidence: PASS')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('disc', type=Path)
    args = parser.parse_args()
    if args.disc.is_dir():
        verify(lambda name: (args.disc / name).read_bytes())
    else:
        with ZipFile(args.disc) as archive:
            verify(archive.read)
