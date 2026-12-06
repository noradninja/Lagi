"""Verify generated EPK actor hooks and actual packet split extents.
Usage: python tests/e021_stream_actor_transform_test.py AZEL_LIB DISC_DIR
"""
from pathlib import Path
import os
import shlex
import struct
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
azel, disc = [Path(arg).resolve() for arg in sys.argv[1:]]
with tempfile.TemporaryDirectory(prefix="lagi-e021-actor-") as temp:
    p = Path(temp)
    cmake = p / "generate.cmake"
    cmake.write_text(f'''include("{repo / 'cmake/native_e021_stream_actor.cmake'}")
file(READ "{azel / 'town/townCutscene.cpp'}" source)
lagi_adapt_e021_stream_actor("${{source}}" result)
file(WRITE "{p / 'generated.cpp'}" "${{result}}")
''')
    subprocess.run(["cmake", "-P", str(cmake)], check=True)
    source = (p / "generated.cpp").read_text()
    assert source.count("if (lagiE021StreamDrawClaimed(pThis)) return;") == 1
    assert source.count("lagiForgetE021StreamActor(pThis);") == 1
    assert source.count("lagiPublishE021StreamActor(psParm1,") == 1
    start = source.index("    const bool e021 = ")
    end = source.index("    sCutsceneCommandDefaultTask* piVar2", start)
    admission = source[start:end]
    start = source.index("    u32 iVar6 = ", end)
    end = source.index("    cutsceneCommandDefaultSub0(", start)
    lengths = source[start:end]
    test = p / "test.cpp"
    test.write_text('''#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using u8=std::uint8_t;using u32=std::uint32_t;
struct Overlay{std::string m_name;};static Overlay overlay;static Overlay* gCurrentTownOverlay=&overlay;
static u32 READ_BE_U32(const u8* p){return (u32(p[0])<<24)|(u32(p[1])<<16)|(u32(p[2])<<8)|p[3];}
static int sizes(const u8* local_r13_28,u32& mcb,u32& cgb){
''' + admission + lengths + '''    mcb=iVar6;cgb=iVar5;return 0;
}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<u8> data(std::istreambuf_iterator<char>(f),{});
    unsigned actors=0;
    for(std::size_t p=24;p<data.size();){assert(data.size()-p>=16);const auto* packet=data.data()+p;auto n=READ_BE_U32(packet),op=READ_BE_U32(packet+4),split=READ_BE_U32(packet+8);assert(n>=16&&n<=data.size()-p);
        if(op>=16&&op<32){u32 mcb=0,cgb=0;overlay.m_name="TWN_E021.PRG";assert(sizes(packet,mcb,cgb)==0&&mcb==split-16&&cgb==n-split&&mcb+cgb+16==n);
            overlay.m_name="TWN_E011.PRG";assert(sizes(packet,mcb,cgb)==0&&cgb==n-split+16);++actors;}
        p+=n;
    }
    assert(actors==17);overlay.m_name="TWN_E021.PRG";u8 bad[16]{};u32 mcb=1,cgb=2;assert(sizes(bad,mcb,cgb)==-1&&mcb==1&&cgb==2);
    bad[3]=16;bad[11]=17;assert(sizes(bad,mcb,cgb)==-1&&mcb==1&&cgb==2);
}
''')
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + ["-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g", "-fsanitize=address,undefined", "-no-pie", str(test), "-o", str(exe)], check=True)
    subprocess.run([str(exe), str(disc / "E021.EPK")], check=True)
