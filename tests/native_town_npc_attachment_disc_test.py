"""Verify the original Camp/Caravan attachment code and authored tables."""
import struct
import sys
import zipfile

BASE = 0x06054000
with zipfile.ZipFile(sys.argv[1]) as disc:
    cara = disc.read('TWN_CARA.PRG')
    camp = disc.read('TWN_CAMP.PRG')

def span(data, address, size):
    return data[address-BASE:address-BASE+size]

def longs(data, address, count):
    return struct.unpack('>'+'I'*count, span(data,address,count*4))

assert longs(cara,0x06086530,4)==(0x0606EABC,0x0606EC40,0x0606EC8A,0)
assert longs(camp,0x0607EB94,4)==(0x0606AA04,0x0606AB88,0x0606ABD2,0)
code=bytearray(span(cara,0x0606E940,0x378))
for a, b in ((0x06086524,0x0607EB88),(0x06086498,0x0607EAFC),(0x06086530,0x0607EB94)):
    old=struct.pack('>I',a)
    assert code.count(old)==1
    code=code.replace(old,struct.pack('>I',b))
assert code==span(camp,0x0606A888,0x378)
assert span(cara,0x06086498,7*0x14)==span(camp,0x0607EAFC,7*0x14)
assert span(cara,0x06086524,12)==span(camp,0x0607EB88,12)
print('PASS shared attachment code, relocated pointers, seven-part data and anchor vector')
