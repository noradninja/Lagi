"""Compare native CARA/RUIN NPC routines and idle descriptors."""
import struct
import sys
import zipfile
BASE = 0x06054000
with zipfile.ZipFile(sys.argv[1]) as z:
    def span(name, address, size):
        data = z.read('TWN_' + name + '.PRG')
        assert BASE <= address <= BASE + len(data) - size
        return data[address-BASE:address-BASE+size]
    for a,b,n,rel in (
        (0x06075858,0x0605C1BC,0x11E,((0x06087B1C,0x060604B0),)),
        (0x06075976,0x0605C2DA,0x1B8,()),
        (0x060734A8,0x06059E0C,0x140,((0x060745D8,0x0605AF3C),(0x0606ECA0,0x06055604))),
        (0x06073652,0x06059FB6,0x320,((0x0606ECA0,0x06055604),(0x06073652,0x06059FB6),(0x06073E08,0x0605A76C))),
    ):
        code=span('CARA',a,n)
        for old,new in rel:
            assert code.count(struct.pack('>I',old))==1
            code=code.replace(struct.pack('>I',old),struct.pack('>I',new))
        assert code==span('RUIN',b,n)
    for name,address in (('RUIN',0x060604B0),('EXCA',0x06066324),
                         ('CAMP',0x06080180),('CARA',0x06087B1C),
                         ('ZOAH',0x060BA9F8),('SEEK',0x0608351C),
                         ('E006',0x0605FBAC),('E011',0x060621E8),
                         ('E014',0x0605FCF8)):
        assert span(name,address,20)==span('RUIN',0x060604B0,20)
print('PASS shared animation instruction regions and nine native idle descriptors')
