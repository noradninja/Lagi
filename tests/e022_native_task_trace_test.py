"""Verify original E022 dragon Draw/Delete and background task bindings."""
import sys
from struct import unpack_from
from zipfile import ZipFile
from pathlib import Path


def audit(read):
    prg = read('TWN_E022.PRG')
    base = 0x06054000
    def word(ea): return unpack_from('>H', prg, ea-base)[0]
    def lng(ea): return unpack_from('>I', prg, ea-base)[0]
    def literal(ea):
        insn = word(ea)
        assert insn >> 12 == 13
        return lng(((ea+4)&~3)+4*(insn&255))
    # Original draw: initialize, translate and rotate each bone matrix.
    for address, target in ((0x60585bc,0x6035c4c),(0x60585be,0x6035c10),
                            (0x60585f4,0x6035d50),(0x6058620,0x6009bb6)):
        assert literal(address) == target
    # Original Delete: copy three longwords from default pose to pose zero.
    # Dragon state model offset 0x28; pose pointer at model+0x2c,
    # default pose pointer at model+0x34. NPC clear only on owner match.
    assert literal(0x6058670)==0x604a278
    assert literal(0x6058678)==0x604a284
    assert prg[0x6058672-base:0x605868c-base].hex() == 'e0546352023ed5436133e05c031e613222125131121151321212'
    assert prg[0x6058698-base:0x60586b2-base].hex() == '612231408b07e10062426320430862537270332c2312000b0009'
    # Background task creator and callbacks, palette sources and VDP2 files.
    assert literal(0x6054312)==0x605e530 and literal(0x6054314)==0x602fb9e
    assert word(0x6054318)==0xe640
    assert unpack_from('>4I',prg,0x605e530-base)==(0x605433c,0x605455e,0x6054580,0)
    for address,target in ((0x6054358,0x25f00a00),(0x605435a,0x605e05c),
                           (0x6054364,0x25f00000),(0x6054366,0x605e25c),
                           (0x6054386,0x25e40000),(0x6054388,0x605e540),
                           (0x6054390,0x25e60000),(0x6054392,0x605e550)):
        assert literal(address)==target
    for ea,name,size in ((0x605e540,'CAMPSCR2.SCB',131072),(0x605e550,'CAMPSCR2.PNB',4096)):
        assert prg[ea-base:].split(b'\0',1)[0]==name.encode('ascii')
        assert len(read(name))==size
    print('E022 original native task bindings: PASS')


if __name__=='__main__':
    path=Path(sys.argv[1])
    if path.is_dir():
        audit(lambda name:(path/name).read_bytes())
    else:
        with ZipFile(path) as archive:
            audit(archive.read)
