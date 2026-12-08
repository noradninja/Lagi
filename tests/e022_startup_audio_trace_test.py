"""Verify E022 startup sound and main-logic init records against Disc 1."""
import struct
import sys
from zipfile import ZipFile


def audit(read):
    p = read('TWN_E022.PRG')
    c = read('COMMON.DAT')
    main = read('1ST_READ.PRG')
    def u16(data, at): return struct.unpack_from('>H', data, at)[0]
    def u32(data, at): return struct.unpack_from('>I', data, at)[0]
    def literal(data, base, ea):
        offset = ea - base
        word = u16(data, offset)
        assert word >> 12 == 13
        return u32(data, ((offset + 4) & ~3) + 4 * (word & 255))
    base = 0x06054000
    assert len(p) == 49208
    assert p[0x12:0x2c].hex() == 'e5001324d335430be4ffd233e500420be445d332e564430b64e3'
    assert literal(p, base, 0x06054016) == literal(p, base, 0x0605401c) == 0x0602b400
    assert literal(p, base, 0x06054024) == 0x0602c166
    assert literal(main, 0x06006000, 0x0602c168) == 0x0602fc72
    assert literal(main, 0x06006000, 0x0602c16e) == 0x0602c128
    assert main[0x0602c17a-0x06006000:0x0602c182-0x06006000].hex() == 'e27f63f125311521'
    assert main[0x0602c142-0x06006000:0x0602c150-0x06006000].hex() == 'e70053e12f3264e16633b81ce501'
    off = 0x2152d8 + 0x45 * 16 - 0x200000
    assert c[off:off+16].hex() == '0021515800213c7c000000030d000000'
    names = [('E22SE.SEQ',78),('E22SE.BIN',25634),('CAMPBGM.SEQ',6866),('CAMPBGM.BIN',147740),('CAMPDSP.EXB',1344),None,('E74SE.BIN',58946),('E74SE.SEQ',164),('E78BGM.SEQ',3824),('E78BGM.BIN',161072),('E78DSP.EXB',1344),None,('E78SE.BIN',130882)]
    for i, item in enumerate(names):
        ptr, dest, flags = struct.unpack_from('>III', c, 0x215158-0x200000+12*i)
        if item is None:
            assert (ptr, dest, flags) == (0,0,0)
            continue
        name, size = item
        assert c[ptr-0x200000:].split(b'\0',1)[0] == name.encode('ascii')
        assert len(read(name)) == size
    assert c[0x213c7c-0x200000:0x213c88-0x200000].hex() == '020001000300000403010004'
    # Main logic creator, definition, initializer collision records and projection.
    assert literal(p,base,0x06054c7a)==0x0605e608
    assert literal(p,base,0x06054c7c)==0x0602fb9e
    assert struct.unpack_from('>4I',p,0x0605e608-base)==(0x06054c82,0x06054cfa,0x060563f4,0)
    assert literal(p,base,0x06054cc4)==0x0600794c
    assert literal(p,base,0x06054cd8)==0x06007964
    assert literal(p,base,0x06054cda)==0x0605e624
    assert struct.unpack_from('>6i',p,0x0605e618-base)==(-2867,-2457,-2867,2867,2457,2867)
    assert literal(p,base,0x06056bbe)==0x01c71c71
    assert literal(p,base,0x06056bc0)==0x06030c18
    print('E022 startup audio bank, sound routes and main-logic init trace: PASS')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        audit(z.read)
