"""Validate relocated shop presentation data and Azel's existing map decoder."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

repo = Path(__file__).resolve().parents[1]
source = (Path(sys.argv[2]) / 'VDP2.cpp').read_text()
start = source.index('void unpackGraphicsToVDP2(u8* compressedData, u8* destination)')
end = source.index('\nvoid loadFont()', start)
entries = dict(CAMP=0x06073BC8, CARA=0x06077C80, E006=0x0605DBAC,
               E011=0x0605EC58, E014=0x0605DEF8, E021=0x0605E528,
               E022=0x0605DC40, EXCA=0x0605F528, JIRI=0x0605DC68,
               RUIN=0x0605E5E4, SEEK=0x06077CF4, ZOAH=0x0609FFA4)
with tempfile.TemporaryDirectory() as tmp, zipfile.ZipFile(sys.argv[1]) as disc:
    root = Path(tmp)
    assert disc.getinfo('SHOP.SCB').file_size == 0x2f80
    for name, count in [('SHOP.FNT', 626), ('ITEM.FNT', 9586)]:
        assert disc.getinfo(name).file_size == count
        assert disc.read(name)[2:4] == b'\0\4'
    for name in entries:
        (root / name).write_bytes(disc.read('TWN_' + name + '.PRG'))
    pre = '''#include "lagi/native_shop_art.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstdio>
using u8=uint8_t;using s16=int16_t;
'''
    post = r'''
using namespace lagi::shop;
int main(int argc,char** argv){
    assert(argc==25);
    Art reference;
    std::array<u8,mapBytes> referenceMap{};
    for(int i=1;i<argc;i+=2){
        std::ifstream stream(argv[i],std::ios::binary);assert(stream);
        std::vector<u8> bytes{std::istreambuf_iterator<char>(stream),{}};
        OverlayView view{0x06054000,bytes.data(),bytes.size()};
        auto entry=static_cast<uint32_t>(std::stoul(argv[i+1],nullptr,16));
        Art art;assert(read_art(view,entry,art));
        std::array<u8,mapBytes> decoded{};
        unpackGraphicsToVDP2(art.map.data(),decoded.data());
        assert(decoded[0]==0x0e&&decoded[1]==1&&decoded[mapBytes-1]==0);
        if(i==1){reference=art;referenceMap=decoded;}
        else assert(art.map==reference.map&&art.palette==reference.palette&&art.layer==reference.layer&&
            art.rows==reference.rows&&art.rowsPal==reference.rowsPal&&art.category==reference.category&&decoded==referenceMap);
        assert(art.category[0]==Art::Point(28,28)&&art.rows[0]==Art::Point(80,16)&&art.rowsPal[0]==Art::Point(80,32));
        auto corrupt=art.map;corrupt.fill(0);assert(!valid_map_stream(corrupt));
        const auto pc=entry-0x15e;const auto index=pc-view.base;
        const auto saved=bytes[index];bytes[index]=0;
        assert(!read_art(view,entry,art)&&art.map==reference.map);bytes[index]=saved;
        assert(!read_art({view.base,view.data,16},entry,art));
        assert(!read_art(view,0xffffffffu,art));
    }
    puts("PASS 12 relocated shop art descriptors, validated original map decoder, malformed data rejection");
}
'''
    (root / 'test.cpp').write_text(pre + source[start:end] + post)
    subprocess.run([os.environ.get('CXX','g++'), '-std=c++20','-Wall','-Wextra','-Werror',
        '-fsanitize=address,undefined','-no-pie','-I'+str(repo/'include'),str(root/'test.cpp'),'-o',str(root/'test')],check=True)
    subprocess.run([str(root/'test'), *[value for name, ea in entries.items()
                    for value in (str(root/name),hex(ea))]],check=True)
