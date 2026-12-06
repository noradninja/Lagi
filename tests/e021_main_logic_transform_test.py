"""Test the generated main-logic collision selection against original E021.
Usage: python tests/e021_main_logic_transform_test.py AZEL_LIB DISC_DIR
"""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
azel, disc = [Path(arg).resolve() for arg in sys.argv[1:]]
with tempfile.TemporaryDirectory(prefix="lagi-e021-main-") as temp:
    p = Path(temp)
    cmake = p / "generate.cmake"
    cmake.write_text(f'''include("{repo / 'cmake/native_e021_main_logic.cmake'}")
file(READ "{azel / 'town/townMainLogic.cpp'}" source)
lagi_adapt_e021_main_logic("${{source}}" generated)
file(WRITE "{p / 'generated.cpp'}" "${{generated}}")
''')
    subprocess.run(["cmake", "-P", str(cmake)], check=True)
    original = (azel / "town/townMainLogic.cpp").read_text()
    generated = (p / "generated.cpp").read_text()
    start = generated.index('    if (gCurrentTownOverlay && gCurrentTownOverlay->m_name == "TWN_E021.PRG")')
    end = generated.index("\n\n    npcData0.mFC &= ~0x10;", start)
    replacement = generated[start:end]
    old = '    setCollisionBounds(&pThis->m74_townCamera, readSaturnVec3(gTWN_RUIN->getSaturnPtr(0x605EEE4)), readSaturnVec3(gTWN_RUIN->getSaturnPtr(0x605EEF0)));'
    assert generated[:start]+old+generated[end:] == original
    test = p / "test.cpp"
    test.write_text('''#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using Vec=std::array<std::int32_t,3>;
struct Overlay {std::string m_name;std::vector<unsigned char> bytes;unsigned reads{};
    struct Ptr{Overlay* file;unsigned address;};Ptr getSaturnPtr(unsigned a){++reads;return {this,a};}};
static Overlay e021,ruin;static Overlay* gCurrentTownOverlay=&e021;static Overlay* gTWN_RUIN=&ruin;
struct Logic{int m74_townCamera;};static Vec lo,hi;static unsigned calls;
static Vec readSaturnVec3(Overlay::Ptr p){
    if(p.file==&ruin){assert(p.address==0x605EEE4||p.address==0x605EEF0);return p.address==0x605EEE4?Vec{-1,-2,-3}:Vec{1,2,3};}
    Vec v{};for(unsigned i=0;i<3;++i){unsigned o=p.address-0x06054000+i*4;auto& b=p.file->bytes;std::uint32_t u=(std::uint32_t(b.at(o))<<24)|(std::uint32_t(b.at(o+1))<<16)|(std::uint32_t(b.at(o+2))<<8)|b.at(o+3);v[i]=u<=0x7fffffffu?std::int32_t(u):std::int32_t(std::int64_t(u)-0x100000000ll);}return v;
}
static void setCollisionBounds(int*,Vec a,Vec b){lo=a;hi=b;++calls;}
static void select(Logic* pThis){
''' + replacement + '''
}
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);e021.bytes.assign(std::istreambuf_iterator<char>(f),{});e021.m_name="TWN_E021.PRG";
    Logic logic{};select(&logic);assert((lo==Vec{-0xb33,-0x999,-0xb33}&&hi==Vec{0xb33,0x999,0xb33}));assert(e021.reads==2&&!ruin.reads);
    for(const char* name:{"TWN_E011.PRG","TWN_E006.PRG","TWN_RUIN.PRG","TWN_CAMP.PRG"}){e021.m_name=name;select(&logic);assert((lo==Vec{-1,-2,-3}&&hi==Vec{1,2,3}));}
    gCurrentTownOverlay=nullptr;select(&logic);assert(calls==6&&e021.reads==2&&ruin.reads==10);
}
''')
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + ["-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g", "-fsanitize=address,undefined", "-no-pie", str(test), "-o", str(exe)], check=True)
    subprocess.run([str(exe), str(disc / "TWN_E021.PRG")], check=True)
