"""Verify six original native motion bodies and relocated step helper anchors."""
import struct
import sys
import zipfile

BASE = 0x06054000
with zipfile.ZipFile(sys.argv[1]) as disc:
    cara = disc.read('TWN_CARA.PRG')
    def span(data, ea, n):
        return data[ea-BASE:ea-BASE+n]
    def lit(data, ea, op):
        return struct.unpack('>I', span(data, ((ea+4)&~3)+4*(op&255), 4))[0]
    for name, completion, motion, step in (
        ('RUIN',0x0605AA6A,0x0605ACA6,0x06059D20),
        ('EXCA',0x0605B9AE,0x0605BBEA,0x0605AC64),
        ('CAMP',0x0607004E,0x0607028A,0x0606F304),
        ('ZOAH',0x0609C42A,0x0609C666,0x0609B6E0),
        ('SEEK',0x0607417A,0x060743B6,0x06073430),
    ):
        data=disc.read('TWN_'+name+'.PRG')
        assert span(cara,0x06074106,16)==span(data,completion,16)
        assert span(cara,0x060733BC,0x80)==span(data,step,0x80)
        code=span(cara,0x06074342,0x23A)
        assert code==span(data,motion,len(code))
        for i in range(0,len(code),2):
            op=struct.unpack_from('>H',code,i)[0]
            if op>>12==13:
                original=lit(cara,0x06074342+i,op)
                expected=step if original==0x060733BC else original
                assert lit(data,motion+i,op)==expected
print('PASS six native animation-completion and target-motion bodies with relocated step helper')
