"""Verify medium-entity task code across six overlays and native init byte."""
import struct
import sys
import zipfile
BASE=0x06054000
with zipfile.ZipFile(sys.argv[1]) as z:
    def span(name,address,size):
        data=z.read('TWN_'+name+'.PRG')
        assert BASE<=address<=BASE+len(data)-size
        return data[address-BASE:address-BASE+size]
    assert struct.unpack('>5I',span('CARA',0x06087A98,20))==(0x06072F5A,0x06072F9A,0,0x06073060,0x90)
    code=span('CARA',0x06072EF0,0x170)
    for name,address in (('RUIN',0x06059854),('EXCA',0x0605A798),('CAMP',0x0606EE38),('SEEK',0x06072F64),('ZOAH',0x0609B214)):
        relocated=code
        for old,new in ((0x06072EF0,address),(0x06072F28,address+0x38)):
            assert relocated.count(struct.pack('>I',old))==1
            relocated=relocated.replace(struct.pack('>I',old),struct.pack('>I',new))
        assert relocated==span(name,address,0x170)
    # Mode4 native initialization: load word 0x14e, move 1, store BYTE.
    assert span('CARA',0x060734F8,6)==bytes.fromhex('9064e2010e24')
    assert span('CARA',0x060735C4,2)==bytes.fromhex('014e')
print('PASS native medium entity task and mode4 initialization anchors')
