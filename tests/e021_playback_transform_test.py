"""Exercise the generated E021 hook sites against supplied Azel source.
Usage: python tests/e021_playback_transform_test.py path/to/AzelLib [repo-root]
Uses controlled native objects, not the full Vita runtime.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

azel = Path(sys.argv[1]).resolve()
repo = Path(sys.argv[2] if len(sys.argv) > 2 else '.').resolve()

def function(source, signature):
    start = source.index(signature + '\n{')
    end = source.index('\n}', start) + 2
    return source[start:end]

with tempfile.TemporaryDirectory() as temp:
    tmp = Path(temp)
    # Native PCM replacement must already have been applied. Pull the exact
    # replacement from the generated-source pipeline, not a guessed stub.
    cmake = (repo / 'CMakeLists.txt').read_text()
    begin = cmake.index('  string(REPLACE\n   [=[s32 cutsceneCommand1(sStreamingFile* param_1)')
    end = cmake.index('source_text "${source_text}")', begin) + len('source_text "${source_text}")')
    pcm = cmake[begin:end]
    script = f'''cmake_minimum_required(VERSION 3.16)
include("{repo.as_posix()}/cmake/native_e021_playback.cmake")
file(READ "{azel.as_posix()}/town/townCutscene.cpp" source_text)
{pcm}
lagi_adapt_e021_playback("${{source_text}}" source_text)
file(WRITE "{tmp.as_posix()}/stream.cpp" "${{source_text}}")
file(READ "{azel.as_posix()}/town/townScript.cpp" source_text)
lagi_adapt_e021_termination("${{source_text}}" source_text)
file(WRITE "{tmp.as_posix()}/script.cpp" "${{source_text}}")
'''
    (tmp / 'transform.cmake').write_text(script)
    subprocess.run(['cmake', '-P', str(tmp / 'transform.cmake')], check=True)
    stream = (tmp / 'stream.cpp').read_text()
    script = (tmp / 'script.cpp').read_text()
    create = function(stream, 's32 createEPKPlayer(s32 arg)')
    terminate = function(script, 's32 terminateTown()')
    stop = function(stream, 'void stopPCMStreaming(sStreamingFile* pStreamingFile)')
    # Execute the real pre-stop hook with controlled legacy cleanup writes.
    stop = stop[:stop.index('    sPCMStreamMetadata* pMetadata')] + '''    pStreamingFile->m28.m84_frameIndex=6900;
    pStreamingFile->m28.m0=5;
}'''
    begin = stream.index('    if (((psParm1->m28).m88 != 0)')
    end = stream.index('\n    }', begin) + len('\n    }')
    natural = 'void executeTerminal(sStreamingFile* psParm1) {\n' + stream[begin:end] + '\n}'
    assert stream.count('lagi::e021NativePlayback.error(iParm1);') == 2
    assert stream.index('lagi::e021NativePlayback.beforeStop(pStreamingFile);') < stream.index('pStreamingFile->m28.m84_frameIndex = pMetadata->m10_totalFrames;')
    source = '''#include "lagi/e021_native_playback.h"
#include <cassert>
#include <string>
using s32=int;
struct Task{bool finished{};void markFinished(){finished=true;}};
struct Owner{Task task;Task* getTask(){return &task;}} owner;
Owner* townDebugTask2=&owner;
struct Overlay{std::string m_name;} overlay;
Overlay* gCurrentTownOverlay=&overlay;
struct Metadata{unsigned m10_totalFrames=6900;} metadata;
struct sStreamingFile{
    struct{int m0=2;unsigned m28=0,m88=0,m84_frameIndex=0;} m28;
    struct{unsigned m18_fileSize=5850808;} m198;
    Metadata* m194=&metadata;
} file;
struct sCutsceneTask{sStreamingFile* m0=&file;} cutscene;
sCutsceneTask* gCutsceneTask{};
void* twnMainLogicTask=&owner;
struct{int mF4{},mF0{};} npcData0;
int creations{},closes{};
template<class T>T* createSubTaskWithArg(void*,s32){++creations;return &cutscene;}
void closeAllOpenFiles(){++closes;}
''' + '\n'.join((stop,natural,create,terminate)) + '''
int main(){
    using namespace lagi;
    overlay.m_name="TWN_RUIN.PRG";
    assert(createEPKPlayer(1)==0&&creations==1);
    assert(terminateTown()==0&&owner.task.finished&&closes==1);
    owner.task.finished=false;overlay.m_name="TWN_E021.PRG";
    assert(createEPKPlayer(1)==-1&&creations==1&&terminateTown()==-1);
    auto token=e021NativePlayback.begin(&owner);
    assert(createEPKPlayer(1)==0&&creations==2);
    file.m28={4,5850808,6898,6900};executeTerminal(&file);
    assert(file.m28.m0==5&&e021NativePlayback.phase()==E021ScenePhase::closed);
    assert(terminateTown()==0&&terminateTown()==-1&&!owner.task.finished&&closes==1);
    assert(e021NativePlayback.retire(token));
    file.m28={2,0,0,0};token=e021NativePlayback.begin(&owner);
    assert(createEPKPlayer(1)==0);stopPCMStreaming(&file);
    assert(file.m28.m84_frameIndex==6900&&file.m28.m0==5);
    assert(terminateTown()==-1&&e021NativePlayback.retire(token));
    file.m28={2,0,0,0};token=e021NativePlayback.begin(&owner);
    assert(createEPKPlayer(1)==0);file.m28={4,5850804,6898,6900};executeTerminal(&file);
    assert(terminateTown()==-1&&e021NativePlayback.retire(token));
    file.m28={-1,0,0,0};token=e021NativePlayback.begin(&owner);
    assert(createEPKPlayer(1)==-1&&terminateTown()==-1&&e021NativePlayback.retire(token));
}
'''
    (tmp / 'fixture.cpp').write_text(source)
    executable = tmp / 'fixture'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g',
                    '-fsanitize=address,undefined','-no-pie','-I'+str(repo/'include'),
                    str(tmp/'fixture.cpp'),'-o',str(executable)], check=True)
    subprocess.run([str(executable)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
