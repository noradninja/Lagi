"""Verify E022's borrowed dragon stream binding against the original Disc 1.
Usage: python tests/e022_dragon_binding_trace_test.py <disc directory or zip>
"""
import sys
from pathlib import Path
from struct import unpack_from
from zipfile import ZipFile


def audit(read):
    prg, main, epk = map(read, ('TWN_E022.PRG', '1ST_READ.PRG', 'E022.EPK'))
    def word(data, base, ea):
        return unpack_from('>H', data, ea - base)[0]
    def literal(data, base, ea):
        insn = word(data, base, ea)
        assert insn >> 12 == 0xd
        return unpack_from('>I', data, ((ea + 4) & ~3) + 4*(insn & 255) - base)[0]
    def words(data, base, ea, expected):
        for i, w in enumerate(expected):
            assert word(data, base, ea + 2*i) == w, hex(ea + 2*i)
    b, m = 0x06054000, 0x06006000
    # Descriptor's NPC index is 8; its stream slot is 0.
    assert prg[0x605e044-b:0x605e046-b] == bytes((8, 0))
    # Allocate a 12-byte task via the current resource task and local definition.
    assert literal(prg,b,0x60586c4) == 0x0605fb1c
    assert literal(prg,b,0x60586c6) == 0x06052650
    assert literal(prg,b,0x60586c8) == 0x0602fb9e
    words(prg,b,0x60586c2,[0xe60c])
    assert unpack_from('>4I',prg,0x605fb1c-b) == (0,0x605853c,0x60585ac,0x6058670)
    # R5 = descriptor byte 1, R6 = new task, R7 = existing dragon model (+0x28).
    # R4 is the dereferenced streaming handle, not an EPK allocation.
    assert literal(prg,b,0x60586d4) == 0x0600f650
    assert literal(prg,b,0x60586da) == 0x0604a278
    assert literal(prg,b,0x60586e0) == 0x06052660
    words(prg,b,0x60586d2,[0x66e3])
    words(prg,b,0x60586dc,[0x84d1,0x6722])
    words(prg,b,0x60586e2,[0x7728,0x6432,0x6503,0x410b,0x6442])
    # Shared main-program wrapper calls entity registration with type 3.
    words(main,m,0x600f65e,[0xbc0e,0xe603])
    words(main,m,0x600ee92,[0xe310,0x3536])
    # Type, owner and model are written to the same entity record.
    words(main,m,0x600ee9c,[0x2462,0x1471,0x61f2,0x2118,0x8901,0x63f2,0x1432])
    p = 24
    outer = set()
    slot0 = 0
    while p < len(epk):
        length, opcode = unpack_from('>2I',epk,p)
        assert 16 <= length <= len(epk)-p
        outer.add(opcode)
        if opcode == 0:
            q = p+16
            while q < p+length:
                n,k = unpack_from('>2I',epk,q)
                assert 8 <= n <= p+length-q
                slot0 += k == 0x10
                q += n
            assert q == p+length
        p += length
    assert p == len(epk) and 0x10 not in outer and {0x11,0x12,0x13} <= outer
    assert slot0 == 1944
    print('E022 borrowed dragon slot-zero binding and stream evidence: PASS')


if __name__ == '__main__':
    disc = Path(sys.argv[1])
    if disc.is_dir():
        audit(lambda name: (disc/name).read_bytes())
    else:
        with ZipFile(disc) as archive:
            audit(archive.read)
