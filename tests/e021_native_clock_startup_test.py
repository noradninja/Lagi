"""Run timed effects with the actual Azel clock queries and Lagi metadata guard.
Usage: python tests/e021_native_clock_startup_test.py AZEL_LIB EXTRACTED_DISC1
Controlled host services; not a complete scheduler, renderer or Vita test.
"""
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
source = (Path(sys.argv[1]) / 'town/townCutscene.cpp').read_text()
disc = Path(sys.argv[2]).resolve()


def function(signature):
    assert source.count(signature) == 1, signature
    start = source.index(signature)
    end = source.index('\n}', start) + 2
    return source[start:end] + '\n'


# Match the actual safety guard installed into the shared query by CMake.
guard = ('if(e021TownCurrent()&&gCutsceneTask&&(!lagi::tasks::find_linked_work_area_task(gCutsceneTask)'
         '||!gCutsceneTask->m0||!gCutsceneTask->m0->m194||gCutsceneTask->m0->m28.m0==5'
         '||gCutsceneTask->m0->m28.m0<0))return 0;')
assert guard in (repo / 'cmake/native_e021_stream_close.cmake').read_text()
query = function('s32 townGetCutsceneHalfPosition()\n{').replace(
    's32 townGetCutsceneHalfPosition()\n{',
    's32 nativeTownGetCutsceneHalfPosition()\n{\n    ' + guard)
# Upstream has an unused local in getPositionInEDK. Keep the source intact
# and suppress that specific warning only around the extracted functions.
functions = ('#pragma GCC diagnostic push\n#pragma GCC diagnostic ignored "-Wunused-variable"\n'
             + function('s32 udivsi3(s32 r0, s32 r1)\n{')
             + function('s32 getPositionInEDKSub0(sStreamingFile* iParm1)\n{')
             + function('s32 getPositionInEDK(sStreamingFile* iParm1)\n{')
             + query + '#pragma GCC diagnostic pop\n')
with tempfile.TemporaryDirectory(prefix='lagi-e021-native-clock-') as tmp:
    root = Path(tmp)
    (root / 'e021_native_clock_query.inc').write_text(functions)
    exe = root / ('test.exe' if os.name == 'nt' else 'test')
    flags = ['-std=c++17', '-Wall', '-Wextra', '-Werror', '-O1', '-g',
             '-fsanitize=address,undefined', '-no-pie']
    env = dict(os.environ, ASAN_OPTIONS='halt_on_error=1', UBSAN_OPTIONS='halt_on_error=1')
    for native in (False, True):
        extra = ['-DLAGI_TEST_NATIVE_E021_CLOCK'] if native else []
        subprocess.run(shlex.split(os.environ.get('CXX', 'g++')) + flags + extra + [
            '-I' + str(repo / 'include'), '-I' + tmp,
            str(repo / 'tests/e021_timed_effect_task_test.cpp'), '-o', str(exe)], check=True)
        subprocess.run([str(exe), str(disc / 'TWN_E021.PRG'), str(disc / 'EVT021MP.MCB')],
                       check=True, env=env)
        print('PASS ' + ('original Azel clock' if native else 'controlled clock'), flush=True)
