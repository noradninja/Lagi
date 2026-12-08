"""Audit Disc 1 E022 script, EPK packets and original Camp successor.
Usage: python tests/e022_sequence_trace_test.py <extracted Disc 1 or zip>
"""
import sys
from pathlib import Path
from struct import unpack_from
from collections import Counter
from zipfile import ZipFile


def audit(read):
    prg, epk, main, common = map(read, ('TWN_E022.PRG', 'E022.EPK', '1ST_READ.PRG', 'COMMON.DAT'))
    def u16(data, offset): return unpack_from('>H', data, offset)[0]
    def u32(data, offset): return unpack_from('>I', data, offset)[0]
    def literal(data, offset):
        word = u16(data, offset)
        assert word >> 12 == 13
        return u32(data, ((offset + 4) & ~3) + (word & 255) * 4)
    assert literal(prg, 0x82) == 0x06054158
    assert literal(prg, 0xac) == 0x0600b3c6
    assert prg[0xae:0xb2].hex() == '430be401'
    # Decode all instructions in the entry script and its two subroutines.
    decoded = {}
    for start, end in ((0x158, 0x169), (0x169, 0x185), (0x185, 0x261), (0x261, 0x281), (0x281, 0x2a5)):
        p = start
        while p < end:
            i, op = p, prg[p]
            p += 1
            args = ()
            if op in (3, 5, 6):
                p = (p + 3) & ~3
                args = (u32(prg, p),)
                p += 4
            elif op == 7:
                n = prg[p]
                p = (p + 4) & ~3
                args = tuple(u32(prg, p + 4*j) for j in range(n+1))
                p += 4*(n+1)
            elif op in (2, 8, 13, 46):
                p = (p + 1) & ~1
                args = (u16(prg, p),)
                p += 2
            else:
                assert op in (1, 25, 26, 32), (hex(i), op)
            decoded[i] = (op, args)
        assert p == end
    for i, (op, args) in decoded.items():
        if op in (3, 5, 6):
            assert args[0] - 0x06054000 in decoded
    assert decoded[0x158] == (6, (0x06054169,))
    assert decoded[0x160] == (3, (0x06054185,))
    assert decoded[0x1a2] == (7, (0x06057444, 0x060542a5))
    assert [args[0] for op, args in decoded.values() if op == 46] == [1545, 3548, 3658]
    assert decoded[0x264] == (7, (0x060574cc,))
    assert decoded[0x26c] == (13, (30,))
    assert decoded[0x281] == (7, (0x0605be98, 60))
    assert decoded[0x28c] == (32, ())
    assert decoded[0x28d] == (7, (0x06057504,))
    assert decoded[0x29c] == (26, ())
    assert decoded[0x29d] == (7, (0x0603011e,))
    assert decoded[0x2a4] == (1, ())
    # EPK is a packet stream, not a fixed-rate array of model frames.
    assert epk[:24].hex() == '0000001801100000562200000000003c00000f32000008d1'
    p, frames, outer, inner = 24, 0, Counter(), Counter()
    while p < len(epk):
        size, op, duration, _ = unpack_from('>4I', epk, p)
        assert size >= 16 and p+size <= len(epk)
        outer[op] += 1
        if op == 0:
            frames += duration
            q = p+16
            while q < p+size:
                length, kind = unpack_from('>2I', epk, q)
                assert length >= 8 and q+length <= p+size
                inner[kind] += 1
                q += length
            assert q == p+size
        p += size
    assert p == len(epk) and frames == 3888
    assert outer == {0:1944, 1:309, 2:1, 17:1, 18:1, 19:1}
    assert inner == {0:1944, 16:1944, 17:1944, 18:1944, 19:1944, 1:16, 2:16}
    # 1ST_READ.PRG loaded at 06006000; corroborate the prior 0C case.
    assert main[0x21cba:0x21cbe].hex() == 'a2f2e40d'
    assert u16(main, 0x21ac4) == 0x216
    assert main[0x21cbe:0x21d08].hex() == ('d328d21861206030201b2300d120d3256230601020292100'
        'd21860106220d31a202b2100d21b60106220202b2100d21e61306020201b2200'
        'd11dd3166230601020292100ba05e458a283')
    assert main[0x3cf14:0x3cf24].hex() == '80402010080402017fbfdfeff7fbfdfe'
    for offset, target in ((0x21cbe,0x0604a3fd),(0x21cc0,0x06042f14),
        (0x21cca,0x0604a405),(0x21ccc,0x06042f1f),(0x21cd6,0x06042f1a),
        (0x21cdc,0x06042f1b),(0x21ce2,0x06042f19),(0x21cec,0x0604a3f8),
        (0x21cf6,0x0604a3f9),(0x21cf8,0x06042f1c)):
        assert literal(main, offset) == target
    assert common[0x12eac+2*0x58:0x12eae+2*0x58] == bytes((2,2))
    assert common[0x166e8:0x166ea] == bytes((0,2))
    ptr = u32(common,0x165d8) - 0x200000
    assert common[ptr:].split(b'\0',1)[0] == b'TWN_CAMP.PRG'
    print('E022 original script, complete EPK and Camp successor: PASS')


if __name__ == '__main__':
    disc = Path(sys.argv[1])
    if disc.is_dir():
        audit(lambda name: (disc/name).read_bytes())
    else:
        with ZipFile(disc) as archive:
            audit(archive.read)
