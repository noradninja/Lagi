"""Verify the matching patrol code and the two authored Caravan mode-2 records."""
import struct
import sys
import zipfile
BASE=0x06054000
with zipfile.ZipFile(sys.argv[1]) as z:
    cara=z.read('TWN_CARA.PRG')
    camp=z.read('TWN_CAMP.PRG')
def span(data,address,size):
    return data[address-BASE:address-BASE+size]
code=span(cara,0x06074B74,0x3FC)
for old,new in ((0x06074A8E,0x060709D6),(0x060733A8,0x0606F2F0),(0x060733BC,0x0606F304)):
    assert code.count(struct.pack('>I',old))==1
    code=code.replace(struct.pack('>I',old),struct.pack('>I',new))
assert code==span(camp,0x06070ABC,0x3FC)
for record,table,bounds in ((0x06083C30,0x06083A40,(141312,200704,176128,231424)),
                            (0x06083D3C,0x06083D2C,(147456,204800,172032,229376))):
    assert struct.unpack('>I',span(cara,record+4,4))[0]==0x06087AE4
    assert span(cara,record+0x21,1)[0]&63==2
    assert struct.unpack('>I',span(cara,record+0x30,4))[0]==table
    assert struct.unpack('>4i',span(cara,table,16))==bounds
print('PASS native shared patrol and two Caravan patrol descriptors')
