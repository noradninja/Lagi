"""Exercise native E021 stream-close transforms and mounted GFS ownership.
Usage: python tests/e021_stream_close_transform_test.py path/to/AzelLib [repo-root]
This applies selected real CMake replacements, not the full Vita pipeline.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

azel = Path(sys.argv[1]).resolve()
repo = Path(sys.argv[2] if len(sys.argv) > 2 else '.').resolve()
cmake = (repo / 'CMakeLists.txt').read_text()

def replacement(start):
    begin = cmake.index(start)
    end = cmake.index('source_text "${source_text}")', begin) + len('source_text "${source_text}")')
    return cmake[begin:end]

opened = replacement('  string(REPLACE\n   [=[GfsHn GFS_Open(')
pcm = replacement('  string(REPLACE\n   [=[s32 cutsceneCommand1(sStreamingFile* param_1)')
with tempfile.TemporaryDirectory() as temp:
    tmp = Path(temp)
    script = f'''cmake_minimum_required(VERSION 3.17)
include("{repo.as_posix()}/cmake/native_e021_playback.cmake")
include("{repo.as_posix()}/cmake/native_e021_stream_font.cmake")
include("{repo.as_posix()}/cmake/native_e021_stream_close.cmake")
file(READ "{azel.as_posix()}/town/townCutscene.cpp" source_text)
{opened}
{pcm}
lagi_adapt_native_gfs_close("${{source_text}}" source_text)
lagi_adapt_e021_stream_font("${{source_text}}" source_text)
lagi_adapt_e021_playback("${{source_text}}" source_text)
lagi_adapt_e021_stream_close("${{source_text}}" source_text)
file(WRITE "{tmp.as_posix()}/stream.cpp" "${{source_text}}")
'''
    (tmp / 'transform.cmake').write_text(script)
    subprocess.run(['cmake', '-P', str(tmp / 'transform.cmake')], check=True)
    source = (tmp / 'stream.cpp').read_text()
    assert source.count('if(e021StopOwnedStream(pStreamingFile))return;') == 1
    assert source.index('if(e021StopOwnedStream(pStreamingFile))return;') < source.index('sPCMStreamMetadata* pMetadata = pStreamingFile->m194;')
    assert source.count('if(!e021RecordFont(psParm1,payload,index))return reject();') == 1
    assert source.count('task->markFinished();return 0;') == 1
    start = source.index('struct LagiGfsHandle')
    end = source.index('void GFS_GetFileSize', start)
    wrapper = source[start:end]
    fixture = '''#include <cassert>
#include <string>
#include <cstdint>
#include <cstdio>
struct GfsHn{FILE* fHandle;};
namespace lagi::disc {
struct FileHandle {void* native{};unsigned size{};};
static unsigned opens{},closes{};static bool available=true;
bool open_file(const char*,FileHandle& h){if(!available)return false;h.native=&h;h.size=12;++opens;return true;}
void close_file(FileHandle& h){assert(h.native==&h);h.native=nullptr;++closes;}
}
namespace lagi::platform::logging { template<class...T>void writef(const char*,T...){} }
''' + wrapper + '''
int main(){
    GFS_Close({});
    lagi::disc::available=false;auto missing=GFS_Open("E021.EPK");assert(!missing.fHandle);GFS_Close(missing);
    lagi::disc::available=true;
    for(int i=0;i<100;++i){auto h=GFS_Open("E021.EPK");assert(h.fHandle);GFS_Close(h);}
    assert(lagi::disc::opens==100&&lagi::disc::closes==100);
}
'''
    (tmp / 'fixture.cpp').write_text(fixture)
    exe = tmp / 'fixture'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g',
                    '-fsanitize=address,undefined','-no-pie',str(tmp/'fixture.cpp'),'-o',str(exe)], check=True)
    subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
