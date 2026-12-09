"""Trace the E022 main-logic entry, normal cinematic path and local LCS records."""
import struct
import sys
from zipfile import ZipFile


def audit(read):
    p = read('TWN_E022.PRG')
    base = 0x06054000
    def word(ea): return struct.unpack_from('>H', p, ea-base)[0]
    def literal(ea):
        w = word(ea)
        assert w >> 12 == 13
        return struct.unpack_from('>I', p, ((ea+4)&~3)-base+4*(w&255))[0]
    def bsr(ea):
        w = word(ea)
        assert w >> 12 == 11
        d = w & 4095
        return ea+4+2*(d-4096 if d&2048 else d)
    assert len(p) == 49208
    assert literal(0x06054c7a) == 0x0605e608
    assert struct.unpack_from('>4I',p,0xa608) == (0x06054c82,0x06054cfa,0x060563f4,0)
    assert p[0xcfa:0xd6e].hex() == '2fe62fd66e434f2250e52008890e5de59346d2303d3c55d2420b64d263d21e36933f52d1323c1e2751d21e18b02264e3b0ab64e3d3296032c8018b01b105000951e4410b64e363e373386132e05462e37250221264e35131121151321212d31fe10002ee323c0e261e114f266df6d21c422b6ef6'
    assert literal(0x06054d0c)==0x060144c0
    assert bsr(0x06054d26)==0x06054d6e and bsr(0x06054d2a)==0x06054e84
    assert bsr(0x06054d36)==0x06054f44 and literal(0x06054d68)==0x06056c10
    assert literal(0x06056440)==0x060074cc and bsr(0x0605644c)==0x0605628a
    assert literal(0x06056450)==0x0604b604
    # LCS path only executes with bit 0x10 set AND bit 0x08 clear.
    assert p[0x2298:0x22b0].hex()=='d3467ffcdc46da47d247642221488d646d32e30823488b60'
    assert literal(0x060562a0)==0x0604a380 and literal(0x060561c8)==0x0605e630
    assert p[0xa630:0xa684].hex()=='01011001008800000315086c0001800000015000ffff40000000b0000101100100880020061508700003000000015000ffff40000000b0000101100100880060051108740002800000011000ffff600000009000'
    cgb=read('COMMON3.CGB')
    for i in range(3):
        _,ctrl,pmod,src,size,lut,*_ = struct.unpack_from('>6H4i',p,0xa630+28*i)
        assert ctrl==0x1001 and pmod==0x88
        assert src*8 + ((size>>8)&63)*8*(size&255)//2 <= len(cgb)
        assert lut*8+32<=len(cgb)
    # The two separate transform vectors are zero initialized. Check all
    # direct PC-relative literal loads; this is not a proof of no indirect writers.
    assert p[0xbb04:0xbb1c]==bytes(24)
    refs=[]
    for ea in range(base,base+len(p)-4,2):
        w=word(ea)
        if w>>12!=13: continue
        pool=((ea+4)&~3)+4*(w&255)
        if pool+4>base+len(p):continue
        val=literal(ea)
        if 0x0605fb04<=val<0x0605fb1c:refs.append((ea,val))
    assert refs==[(0x0605860c,0x0605fb10),(0x06058610,0x0605fb04)]
    print('E022 main logic and direct dragon transform references: PASS')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z: audit(z.read)
