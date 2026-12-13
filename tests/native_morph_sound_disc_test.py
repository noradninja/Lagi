"""Check native morph audio anchors against a user-supplied extracted Disc 1 zip."""
import struct
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as disc:
    main = disc.read('1ST_READ.PRG')
    common = disc.read('COMMON.DAT')
    driver = disc.read('SDDRVS.TSK')
    camp = disc.read('TWN_CAMP.PRG')
    def u16(data, offset):
        return struct.unpack_from('>H', data, offset)[0]
    def u32(data, offset):
        return struct.unpack_from('>I', data, offset)[0]
    def c32(address):
        return u32(common, address - 0x200000)
    def cstr(address):
        off = address - 0x200000
        return common[off:common.index(b'\0', off)].decode('ascii')
    def task(address):
        return struct.unpack_from('>4I', main, address - 0x06006000)
    assert task(0x060436E0) == (0x0601B000, 0, 0x0601B270, 0x0601B46A)
    assert task(0x060436D0) == (0, 0, 0x0601B2B0, 0)
    # 68K dispatcher index 9: PC-relative JMP -> FIFO enqueue at 1C02.
    assert u16(driver, 0x1B88) == 0x4EFA
    assert 0x1B8A + u16(driver, 0x1B8A) == 0x1C02
    # Four-byte message copied into driver's internal MIDI FIFO.
    assert u16(driver, 0x1C20) == 0x2CD8
    # MIDI-like subcommand table: note off/on, control change, pitch bend.
    assert tuple(u16(driver, 0x2D56+2*i) for i in (0,1,3,6)) == (0x3A34,0x3444,0x2DE6,0x3350)
    assert u16(driver, 0x2DF4+2*7) == 0x3096  # CC7 handler
    for level in range(8):
        p = c32(0x213D90 + level*4)
        assert (cstr(c32(p)), c32(p+4), c32(p+8)) == ('DRG_SE.SEQ',0x25A0D000,2)
        assert (cstr(c32(p+12)), c32(p+16), c32(p+20)) == ('DRG1SE.BIN',0x25A0D500,2)
    p = 0x213DC0
    assert (cstr(c32(p)), c32(p+4), c32(p+8)) == ('EDGE_SE.SEQ',0x25A0D000,2)
    assert (cstr(c32(p+12)), c32(p+16), c32(p+20)) == ('EDGE_SE.BIN',0x25A0D500,2)
    assert common[0x2152D8-0x200000+64*16+13] == 1  # Camp player bank type
    for seq in (1,2,3,7):
        assert common[0x2152D8-0x200000+seq*16+13] == 0
    def sequence16(name):
        data = disc.read(name)
        count = u16(data,0)
        assert count > 16
        lo = u32(data,2+16*4)
        hi = u32(data,2+17*4) if count > 17 else len(data)
        assert 2+count*4 <= lo < hi <= len(data)
        return data[lo:hi].rstrip(b'\0')
    assert sequence16('DRG_SE.SEQ') == sequence16('EDGE_SE.SEQ')
    # Both authored player sequences use the same two MIDI program changes.
    seq = sequence16('DRG_SE.SEQ')
    assert bytes.fromhex('C0 0D') in seq and bytes.fromhex('C1 0E') in seq
    # Camp setup2 selects its own registration script; secondary NPC gate
    # returns for setup2, rather than entering setup1/3's extra Gash branches.
    base = 0x06054000
    assert camp[0x06057FA1-base:0x06057FA4-base] == bytes((0x15,9,9))
    assert u32(camp,0x06057FA4-base+2*4) == 0x06057FF1
    assert u32(camp,0x06057FF1-base+3) == 0x06071E20
    assert u32(camp,0x06057FF1-base+7) == 1
    assert u32(camp,0x06057FF1-base+15) == 0x06065E70
    assert u32(camp,0x06058104-base+2*4) == 0x06058125
    assert camp[0x06058125-base] == 1
print('PASS native morph driver, player bank routes, shared sequence16, Camp setup2 anchors')
