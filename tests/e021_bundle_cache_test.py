"""Exercise actual generated fileBundle.cpp cache hooks with controlled native decoder types.
Usage: python tests/e021_bundle_cache_test.py PATH_TO_AZEL_LIB
"""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
source = Path(sys.argv[1]).resolve() / 'kernel'
with tempfile.TemporaryDirectory(prefix='lagi-e021-cache-') as temp:
    p = Path(temp)
    (p / 'kernel').mkdir()
    (p / 'lagi').mkdir()
    shutil.copyfile(source / 'fileBundle.h', p / 'kernel/fileBundle.h')
    for name in ('PDS.h', 'kernel/animation.h', 'processModel.h', 'lagi/lagi_render_bridge.h'):
        (p / name).write_text('#include "canonical_dragon_bundle_test_types.h"\n')
    script = p / 'generate.cmake'
    script.write_text(f'''include("{(repo / 'cmake/native_canonical_dragon_cache.cmake').as_posix()}")
file(READ "{(source / 'fileBundle.cpp').as_posix()}" input)
lagi_adapt_canonical_dragon_cache("${{input}}" output)
file(WRITE "{(p / 'fileBundle.cpp').as_posix()}" "${{output}}")
''')
    subprocess.run(['cmake','-P',str(script)],check=True)
    exe = p / 'test'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g','-fsanitize=address,undefined','-no-pie',
        '-I'+temp,'-I'+str(p/'kernel'),'-I'+str(repo/'tests'),'-I'+str(repo/'include'),
        str(p/'fileBundle.cpp'),str(repo/'tests/e021_bundle_cache_test.cpp'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
