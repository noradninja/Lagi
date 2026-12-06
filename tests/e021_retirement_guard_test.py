"""Run generated stream retirement callbacks with controlled stream/task services.
Usage: python tests/e021_retirement_guard_test.py PATH_TO_AZEL_LIB
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
azel = Path(sys.argv[1]).resolve()
cmake = (repo / 'CMakeLists.txt').read_text()
start = cmake.index('  string(REPLACE\n   [=[s32 cutsceneCommand1(sStreamingFile* param_1)')
end = cmake.index('source_text "${source_text}")', start) + len('source_text "${source_text}")')
pcm = cmake[start:end]
start = cmake.index('  string(REPLACE\n   [=[void sCutsceneTask::Init(sCutsceneTask* pThis, s32 arg)')
end = cmake.index('source_text "${source_text}")', start) + len('source_text "${source_text}")')
init = cmake[start:end]
with tempfile.TemporaryDirectory() as temp:
    p = Path(temp)
    script = f'''cmake_minimum_required(VERSION 3.17)
include("{repo.as_posix()}/cmake/native_e021_playback.cmake")
include("{repo.as_posix()}/cmake/native_e021_stream_font.cmake")
include("{repo.as_posix()}/cmake/native_e021_stream_close.cmake")
include("{repo.as_posix()}/cmake/native_e021_retirement_guard.cmake")
file(READ "{azel.as_posix()}/town/townCutscene.cpp" source_text)
{init}
{pcm}
lagi_adapt_e021_stream_font("${{source_text}}" source_text)
lagi_adapt_e021_playback("${{source_text}}" source_text)
lagi_adapt_e021_stream_close("${{source_text}}" source_text)
lagi_adapt_e021_retirement_guard("${{source_text}}" source_text)
file(WRITE "{p.as_posix()}/stream.cpp" "${{source_text}}")
'''
    (p/'generate.cmake').write_text(script)
    subprocess.run(['cmake','-P',str(p/'generate.cmake')],check=True)
    source=(p/'stream.cpp').read_text()
    def function(signature):
        a=source.index(signature+'\n{')
        b=source.index('\n}',a)+2
        return source[a:b]
    native_init = function('void sCutsceneTask::Init(sCutsceneTask* pThis, s32 arg)')
    assert 'dramAllocate(0x28000)' in native_init and 'dramAllocate(0x20000)' not in native_init
    assert 'pThis->m4.m28.m0 = -1;\n        pThis->m0 = &pThis->m4;\n        return;' in native_init
    assert source.count('register_work_area_disposer(gCutsceneTask,')==1
    (p/'callbacks.inc').write_text('\n'.join(function(s) for s in (
        'void sCutsceneTask::Draw(sCutsceneTask* pThis)', 's32 townIsCutsceneDone()', 's32 townDeleteCutscene()')))
    exe=p/'test'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g','-fsanitize=address,undefined','-no-pie',
        '-I'+str(repo/'include'),'-I'+temp,str(repo/'tests/e021_retirement_guard_test.cpp'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
