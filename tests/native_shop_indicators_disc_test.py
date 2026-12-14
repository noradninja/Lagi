"""Verify original indicator descriptors relative to native shop entry EAs."""
import struct
import sys
import zipfile

entries=dict(CAMP=0x06073BC8,CARA=0x06077C80,E006=0x0605DBAC,
    E011=0x0605EC58,E014=0x0605DEF8,E021=0x0605E528,E022=0x0605DC40,
    EXCA=0x0605F528,JIRI=0x0605DC68,RUIN=0x0605E5E4,SEEK=0x06077CF4,ZOAH=0x0609FFA4)
base=0x6054000
expected=[(8400,264,0,0,-14),(8400,264,16,0,-14),
          (176,1296,0,0,-16),(216,1296,0,0,-16),(256,3094,0,-5,-19)]
with zipfile.ZipFile(sys.argv[1]) as z:
    for name,entry in entries.items():
        d=z.read('TWN_'+name+'.PRG')
        for back,row in zip((0x165a,0x164c,0x1630,0x1626,0x15fa),expected):
            pc=entry-back
            op=struct.unpack_from('>H',d,pc-base)[0]
            assert op>>12==13
            ptr=struct.unpack_from('>I',d,((pc+4)&~3)+4*(op&255)-base)[0]
            assert struct.unpack_from('>HHHhh',d,ptr-base)==row
print('PASS native shop indicator descriptors across 12 overlays')
