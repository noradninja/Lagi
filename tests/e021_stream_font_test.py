"""Exercise generated E021 font command and original font-close loop.
Usage: python tests/e021_stream_font_test.py AZEL_LIB DISC_DIR
"""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
Azel, disc = [Path(arg).resolve() for arg in sys.argv[1:]]
with tempfile.TemporaryDirectory(prefix="lagi-e021-font-") as temp:
    p = Path(temp)
    source = Azel / "town/townCutscene.cpp"
    cmake = p / "generate.cmake"
    cmake.write_text(f'''include("{repo / 'cmake/native_e021_stream_font.cmake'}")
file(READ "{source}" source)
lagi_adapt_e021_stream_font("${{source}}" output)
file(WRITE "{p / 'generated.cpp'}" "${{output}}")
''')
    subprocess.run(["cmake", "-P", str(cmake)], check=True)
    generated = (p / "generated.cpp").read_text()
    a = generated.index("s32 cutsceneCommand2(sStreamingFile* psParm1)")
    b = generated.index("void executeCutsceneCommands(sStreamingFile* psParm1)", a)
    command = generated[a:b]
    a = generated.index("    while ((s32)pVdp2StringControl->m0_index >")
    b = generated.index("    GFS_Close", a)
    cleanup = generated[a:b]
    # Use the actual upstream list insertion body with the existing Lagi
    # link/ownership correction; heap and glyph-cache services are controlled.
    vdp = (Azel / "VDP2.cpp").read_text()
    a = vdp.index("s32 resetVdp2StringsSub1(u16* pData)")
    b = vdp.index("void resetVdp2Strings()", a)
    insertion = vdp[a:b].replace("    pNew->m14 = pData[1];", "    pNew->m14 = pData[1];\n    pNew->m15 = 0;\n    pOld->pNext = pNew;")
    assert "pOld->pNext = pNew;" in insertion
    # Actual upstream unload implementation matches the native font release
    # path for the tail node used here.
    menu = (Azel / "mainMenuDebugTasks.cpp").read_text()
    a = menu.index("static void unloadFntSub0(")
    b = menu.index("u8 fieldSubTaskVar0;", a)
    unload = menu[a:b]
    test = p / "test.cpp"
    test.write_text('''#include "lagi/e021_stream_font.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <unordered_set>
#include <vector>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;using s32=std::int32_t;
struct sVdp2StringControl{u32 m0_index,m4;u16* m8;u16* mC;const char* m10;u8 m14,m15;sVdp2StringControl* pPrevious,*pNext;};
static u16 baseData[2]={0,5};static sVdp2StringControl base{3,0,baseData,nullptr,nullptr,5,0,nullptr,nullptr};
static sVdp2StringControl* pVdp2StringControl=&base,*extendedSprites=&base;
static unsigned resets{},logs{},frees{};static bool failAllocation{};static std::unordered_set<void*> allocations;
void* allocateHeap(u32 n){if(failAllocation)return nullptr;auto* p=std::malloc(n);assert(p&&allocations.insert(p).second);return p;}
void freeHeap(void* p){assert(allocations.erase(p)==1);++frees;std::free(p);}
void resetCharacterMaps(){++resets;}void resetVdp2StringsSub1Sub1(){assert(false);}
sVdp2StringControl* getEndOfvdp2StringControlBufferList(){auto* p=&base;while(p->pNext)p=p->pNext;return p;}
''' + insertion + unload + '''
struct sStreamingFile{struct{u8* m3C{},*m38{},*m34_pBufferRead{};s32 m20_vdp2StringIndex=3,m0=4;u32 m28=24;}m28;};
struct Overlay{std::string m_name="TWN_E021.PRG";};static Overlay overlay;static Overlay* gCurrentTownOverlay=&overlay;
namespace lagi::platform::logging{void writef(const char*){++logs;}}
u32 READ_BE_U32(const u8* p){return (u32(p[0])<<24)|(u32(p[1])<<16)|(u32(p[2])<<8)|p[3];}
void cutsceneCommandDefaultSub1(sStreamingFile*,u8*,u8*,u32){assert(false);}
''' + command + '''
void closeFont(sStreamingFile* pStreamingFile){
''' + cleanup + '''}
static std::vector<u8> read(const char* name){std::ifstream f(name,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);auto epk=read(argv[1]),main=read(argv[2]);auto mw=[&](unsigned a){auto i=a-0x06006000;return unsigned(main.at(i))*256+main.at(i+1);};
    assert(mw(0x0600ec04)==0xb354&&mw(0x0600f2c4)==0x7cf0&&mw(0x0600f2d8)==0x7510&&mw(0x06024fa0)==0x7e10&&mw(0x06024fb0)==0x1d47);
    assert(mw(0x0600e762)==0x4b0b&&mw(0x0600e764)==0x5942&&mw(0x0600e766)==0x480b);
    constexpr unsigned ringSize=1024;std::vector<u8> ring(ringSize);sStreamingFile stream;stream.m28.m3C=ring.data();stream.m28.m38=ring.data()+ring.size();
    auto setup=[&](unsigned offset){stream.m28.m34_pBufferRead=ring.data()+offset;stream.m28.m0=4;stream.m28.m28=24;for(unsigned i=0;i<676;++i)ring[(offset+i)%ringSize]=epk.at(24+i);};
    for(unsigned offset=0;offset<ringSize;++offset){setup(offset);assert(cutsceneCommand2(&stream)==0);auto* font=pVdp2StringControl;
        assert(font!=&base&&font->m0_index==4&&font->m4==20&&font->m14==4&&!font->m15&&font->mC==font->m8+8&&base.pNext==font&&font->pPrevious==&base&&extendedSprites==&base);
        for(unsigned i=0;i<330;++i)assert(font->m8[i]==unsigned(epk[40+2*i])*256+epk[41+2*i]);
        assert(allocations.size()==2);assert(cutsceneCommand2(&stream)==-1&&allocations.size()==2);closeFont(&stream);closeFont(&stream);assert(pVdp2StringControl==&base&&!base.pNext&&allocations.empty());}
    assert(frees==2048&&resets==2048&&logs==1024);
    for(unsigned at:{0u,7u,11u,15u,17u,19u,20u,675u}){setup(1000);ring[(1000+at)%ringSize]^=0xff;assert(cutsceneCommand2(&stream)==-1&&allocations.empty()&&pVdp2StringControl==&base);}
    setup(0);failAllocation=true;assert(cutsceneCommand2(&stream)==-1&&allocations.empty());failAllocation=false;
    setup(0);stream.m28.m28=700;assert(cutsceneCommand2(&stream)==-1&&allocations.empty());
    setup(0);stream.m28.m20_vdp2StringIndex=2;assert(cutsceneCommand2(&stream)==-1&&allocations.empty());
}
''')
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + ["-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g", "-fsanitize=address,undefined", "-no-pie", "-I"+str(repo / "include"), str(test), "-o", str(exe)], check=True)
    subprocess.run([str(exe), str(disc / "E021.EPK"), str(disc / "1ST_READ.PRG")], check=True)
