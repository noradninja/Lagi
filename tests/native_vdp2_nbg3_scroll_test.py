"""Disc anchor and host exercise of the actual shared NBG3 row raster."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

repo=Path(__file__).resolve().parents[1]
entries=dict(CAMP=0x6073bc8,CARA=0x6077c80,E006=0x605dbac,E011=0x605ec58,
 E014=0x605def8,E021=0x605e528,E022=0x605dc40,EXCA=0x605f528,
 JIRI=0x605dc68,RUIN=0x605e5e4,SEEK=0x6077cf4,ZOAH=0x609ffa4)
with zipfile.ZipFile(sys.argv[1]) as z:
    main=z.read('1ST_READ.PRG')
    for name,entry in entries.items():
        b=z.read('TWN_'+name+'.PRG')
        def span(ea,size):
            offset=ea+entry-entries['CARA']-0x6054000
            return b[offset:offset+size].hex()
        assert span(0x6077a98,14)=='d3136431644d24d88924a024e400'
        assert span(0x6077aec,2)=='e410'
        assert span(0x6077af2,18)=='0e45d33b70040e4570fc2ad005ed4528430b'
        assert span(0x6077b06,14)=='e20390622a2005edd335430be400'
    assert main[0x6028970-0x6006000:0x6028984-0x6006000].hex()=='607088038b05907306450145700206550155000b'

source=(repo/'src/platform/vita/neptune_renderer.cpp').read_text()
start=source.index('    unsigned text(std::uint32_t* out,int scrollX,int scrollY) const {')
end=source.index('\n};',start)
pre=r'''
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
constexpr unsigned kVdp2TextLayerWidth=352,kVdp2TextLayerHeight=224;
#include "lagi/vdp2_text_banks.h"
static lagi::vdp2_snapshot::TextBanks<0x80000,4096> g_textBanks;
static auto& g_vdp2TextVram=g_textBanks.front().vram;
static uint16_t readVdp2Be16(const auto& buf,size_t address){return uint16_t(buf[address]*256u+buf[address+1]);}
struct MenuRowRaster {
    std::array<uint32_t,2048> palette{};
'''
post=r'''
};
static std::array<uint32_t,kVdp2TextLayerWidth*kVdp2TextLayerHeight> out{};
void cell(unsigned x,unsigned y,unsigned pattern){
    auto off=0x6000u+(y*64+x)*2;
    g_vdp2TextVram[off]=pattern>>8;g_vdp2TextVram[off+1]=pattern;
}
int main(){
    MenuRowRaster r;r.palette[0x701]=0xAABBCCDD;r.palette[0x702]=0x11223344;
    std::fill_n(g_vdp2TextVram+32,32,0x12);cell(10,4,1);
    assert(r.text(out.data(),0,16)==8);
    assert(out[16*352+80]==0xAABBCCDD&&out[16*352+81]==0x11223344&&out[15*352+80]==0);
    out.fill(0);assert(r.text(out.data(),0,0)==8);
    assert(out[32*352+80]==0xAABBCCDD&&out[16*352+80]==0);
    out.fill(0);assert(r.text(out.data(),1,17)==8);
    assert(out[15*352+79]==0xAABBCCDD&&out[15*352+80]==0x11223344);
    out.fill(0);cell(63,63,1);assert(r.text(out.data(),-1,-1)>0);
    assert(out[0]==0x11223344);
    puts("PASS Disc 1 NTSC/PAL scroll origin and shared NBG3 row raster");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    (root/'test.cpp').write_text(pre+source[start:end]+post)
    subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-I',str(repo/'include'),'-Wall','-Wextra','-Werror',
      '-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie',
      str(root/'test.cpp'),'-o',str(root/'test')],check=True)
    subprocess.run([str(root/'test')],check=True)
