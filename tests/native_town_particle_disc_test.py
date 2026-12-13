"""Verify native Camp/Caravan 0x28 particle equivalence on an extracted Disc 1 ZIP."""
import struct
import sys
import zipfile

BASE = 0x06054000
with zipfile.ZipFile(sys.argv[1]) as disc:
    cara = disc.read('TWN_CARA.PRG')
    camp = disc.read('TWN_CAMP.PRG')

def span(data, address, n):
    return data[address-BASE:address-BASE+n]

def words(data, address, n):
    return struct.unpack('>' + 'I'*n, span(data, address, 4*n))

assert words(cara, 0x06087AC0, 5) == (0x06073268,0x06073292,0,0x060732C8,0x28)
assert words(camp, 0x06080124, 5) == (0x0606F1B0,0x0606F1DA,0,0x0606F210,0x28)
relocated = {0x0607322C:0x0606F174,0x06073258:0x0606F1A0}
for a, b, n in (
    (0x0607322C,0x0606F174,0x2C),
    (0x06073258,0x0606F1A0,0x10),
    (0x06073268,0x0606F1B0,0x2A),
    (0x06073292,0x0606F1DA,0x36),
    (0x060732C8,0x0606F210,0x36),
):
    code = span(cara,a,n)
    assert code == span(camp,b,n)
    for i in range(0,n,2):
        op = struct.unpack_from('>H',code,i)[0]
        if op >> 12 == 13:
            ca = words(cara,((a+i+4)&~3)+4*(op&255),1)[0]
            cb = words(camp,((b+i+4)&~3)+4*(op&255),1)[0]
            assert cb == relocated.get(ca,ca)
for record, quad in ((0x06082F84,0x06082BC4),(0x06082FAC,0x06082D14)):
    assert words(cara,record,2) == (2,0x06087AC0)
    assert words(cara,record+0x20,1)[0] == quad
    assert span(cara,record+0x24,4) == bytes.fromhex('0000ffff')
print('PASS identical native 0x28 particle callbacks and Caravan records')
