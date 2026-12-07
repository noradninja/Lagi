"""Apply the real dispatcher transforms to supplied Azel sources and exercise
selected generated guards and the native town entry function with controlled
services. This is not a complete native runtime or Vita link test.
Usage: python tests/e021_dispatch_transform_test.py PATH_TO_AZEL_LIB
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
azel = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as temp:
    p = Path(temp)
    script = f'''cmake_minimum_required(VERSION 3.17)
include("{repo.as_posix()}/cmake/native_e021_playback.cmake")
include("{repo.as_posix()}/cmake/native_e021_owner.cmake")
include("{repo.as_posix()}/cmake/native_garil_story_exit.cmake")
include("{repo.as_posix()}/cmake/native_e021_dispatch.cmake")
file(READ "{azel.as_posix()}/kernel/moduleManager.cpp" source)
file(READ "{repo.as_posix()}/src/integration/lagi_garil_story_exit.inc" adapter)
lagi_adapt_garil_story_exit("${{source}}" "${{adapter}}" source)
lagi_adapt_e021_owner_guard("${{source}}" source)
lagi_adapt_e021_module_dispatch("${{source}}" source)
file(WRITE "{p.as_posix()}/module.cpp" "${{source}}")
file(READ "{azel.as_posix()}/town/town.cpp" source)
string(REPLACE [=[#include "PDS.h"]=] [=[#include "lagi/lagi_azel_upstream_prelude.h"]=] source "${{source}}")
lagi_adapt_e021_town_dispatch("${{source}}" source)
file(WRITE "{p.as_posix()}/town.cpp" "${{source}}")
'''
    (p/'generate.cmake').write_text(script)
    subprocess.run(['cmake','-P',str(p/'generate.cmake')],check=True)
    module=(p/'module.cpp').read_text();town=(p/'town.cpp').read_text()
    # The real moduleManager.h needs Azel task templates and integer types.
    prelude=town.index('#include "lagi/lagi_azel_upstream_prelude.h"')
    assert '#include "kernel/moduleManager.h"' not in town[:prelude]
    def extract(source,start,end):
        a=source.index(start);b=source.index(end,a);return source[a:b]
    (p/'story_cases.inc').write_text(extract(module,'    case 0x0B: // MAIN','    case 0x4A: // load savegame?'))
    (p/'pre_guard.inc').write_text(extract(module,'    if (lagiHoldE021ModuleTransition','    switch (pWorkArea->state)'))
    (p/'state1_guard.inc').write_text(extract(module,'        if (lagiHoldGarilStoryExit','        if ((gGameStatus.m8_nextGameStatus == 0)'))
    (p/'skip_exit.inc').write_text(extract(module,'if (!(gGameStatus.m4_gameStatus==0x0b','                    if (pWorkArea)')+'assert(false);\n}\n')
    (p/'town.inc').write_text(extract(town,'void loadTownPrg(s8 r4, s8 r5)','p_workArea loadTownSub('))
    for activation in (0,1):
        exe=p/'test'
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g','-fsanitize=address,undefined','-no-pie',
            '-DLAGI_E021_ACTIVATE='+str(activation),'-I'+str(repo/'include'),'-I'+temp,str(repo/'tests/e021_dispatch_transform_test.cpp'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
