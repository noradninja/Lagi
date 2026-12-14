"""Exercise actual native shop map with the existing Azel map decompressor."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zipfile

repo=Path(__file__).resolve().parents[1]
source=(Path(sys.argv[2])/'VDP2.cpp').read_text()
start=source.index('void unpackGraphicsToVDP2(u8* compressedData, u8* destination)')
end=source.index('\nvoid loadFont()',start)
with tempfile.TemporaryDirectory() as tmp,zipfile.ZipFile(sys.argv[1]) as disc:
    root=Path(tmp)
    overlay=disc.read('TWN_CARA.PRG')
    pc=0x06077b22
    base=0x06054000
    op=struct.unpack_from('>H',overlay,pc-base)[0]
    assert op>>12==13
    addr=struct.unpack_from('>I',overlay,((pc+4)&~3)+4*(op&255)-base)[0]
    assert addr==0x06087bcc
    (root/'map').write_bytes(overlay[addr-base:addr-base+0x128])
    scb=disc.read('SHOP.SCB')
    assert len(scb)==0x2f80
    (root/'chars').write_bytes(scb)
    pre=r'''
#include "lagi/native_vdp2_nbg1_ui.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <vector>
using u8=uint8_t;using s16=int16_t;
'''
    post=r'''
using namespace lagi;
int main(int argc,char** argv){
    assert(argc==3);
    auto read=[](const char* name){std::ifstream f(name,std::ios::binary);assert(f);
        return std::vector<u8>{std::istreambuf_iterator<char>(f),{}};};
    auto map=read(argv[1]),chars=read(argv[2]);
    std::array<u8,0x800> decoded{};
    unpackGraphicsToVDP2(map.data(),decoded.data());
    const auto town=captureNbg1UiLayout(0x1a,0x100,0x8100,0,0,0x0b0b,0x70);
    assert(town.captured&&town.valid&&!town.noFlip&&town.mapBase==0x5800&&town.caos==7);
    const auto shop=captureNbg1UiLayout(0x111a,0x100,0xc100,0,0x30,0x1c1c,0x60);
    assert(shop.valid&&shop.noFlip&&shop.mapBase==0x6e000&&shop.caos==6);
    assert(!captureNbg1UiLayout(0,0x100,0xc000,0,0x30,0x1c1c,0x60).valid);
    assert(!captureNbg1UiLayout(2,0x1100,0xc000,0,0x30,0x1c1c,0x60).valid);
    assert(!captureNbg1UiLayout(2,0x100,0x4000,0,0x30,0x1c1c,0x60).valid);
    assert(!captureNbg1UiLayout(2,0x100,0xc000,4,0x30,0x1c1c,0x60).valid);
    assert(!captureNbg1UiLayout(2,0x100,0xc000,0,0x40,0,0x60).valid);
    std::set<unsigned> patterns;
    for(unsigned y=0;y<nbg1UiTileRows;++y)for(unsigned x=0;x<nbg1UiTileColumns;++x){
        auto offset=2*(y*32+x);unsigned pattern=decoded[offset]*256+decoded[offset+1];
        patterns.insert(pattern);
        assert(nbg1UiFlip(pattern,shop.noFlip)==0);
        const auto address=nbg1UiCharacterNumber(pattern,shop.supplemental,shop.noFlip)*32;
        assert(address>=0x70000&&address+128<=0x70000+chars.size());
        for(unsigned dot=1;dot<16;++dot){
            auto palette=nbg1UiPaletteEntry(pattern,shop.supplemental,shop.caos,dot)*2;
            assert(palette>=0xc00&&palette<0xd20);
        }
    }
    assert(patterns.size()==94&&patterns.size()>64&&patterns.size()<=nbg1UiAtlasTiles);
    for(unsigned pattern=0;pattern<65536;++pattern){
        for(unsigned scn:{0u,12u,0x1fu,0xe0u}){
            assert(nbg1UiCharacterNumber(pattern,scn,false)==((pattern&1023)*4|(scn&3)|((scn&28)<<10)));
            assert(nbg1UiCharacterNumber(pattern,scn,true)==((pattern&4095)*4|(scn&3)|((scn&16)<<10)));
            assert(nbg1UiFlip(pattern,false)==((pattern>>10)&3));
        }
    }
    puts("PASS native NBG1 capture, both auxiliary character modes, all 94 shop patterns, palette and atlas bounds");
}
'''
    (root/'test.cpp').write_text(pre+source[start:end]+post)
    subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror',
        '-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie',
        '-I'+str(repo/'include'),str(root/'test.cpp'),'-o',str(root/'test')],check=True)
    subprocess.run([str(root/'test'),str(root/'map'),str(root/'chars')],check=True)
