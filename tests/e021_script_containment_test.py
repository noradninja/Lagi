"""Exercise actual generated E021 interpreter guard and NPC grid admission.
Usage: python tests/e021_script_containment_test.py AZEL_LIB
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
include("{repo.as_posix()}/cmake/native_e021_script_containment.cmake")
file(READ "{azel.as_posix()}/town/townScript.cpp" source)
lagi_adapt_e021_termination("${{source}}" source)
lagi_adapt_e021_script_containment("${{source}}" source)
file(WRITE "{p.as_posix()}/script.cpp" "${{source}}")
file(READ "{azel.as_posix()}/town/town.cpp" source)
lagi_adapt_e021_grid_admission("${{source}}" source)
file(WRITE "{p.as_posix()}/town.cpp" "${{source}}")
'''
    (p/'generate.cmake').write_text(script)
    subprocess.run(['cmake','-P',str(p/'generate.cmake')],check=True)
    script=(p/'script.cpp').read_text();town=(p/'town.cpp').read_text()
    def function(source,signature):
        a=source.index(signature+'\n{');b=source.index('\n}',a)+2
        return source[a:b]
    a=script.index('        if(gCurrentTownOverlay&&gCurrentTownOverlay->m_name=="TWN_E021.PRG"){',script.index('sSaturnPtr runScript('))
    b=script.index('        u8 r0_opcode',a)
    (p/'guard.inc').write_text(script[a:b])
    (p/'callbacks.inc').write_text(function(script,'s32 terminateTown()')+'\n'+function(town,'s32 initNPC(s32 arg)'))
    exe=p/'test'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g','-fsanitize=address,undefined','-no-pie',
        '-I'+str(repo/'include'),'-I'+temp,str(repo/'tests/e021_script_containment_test.cpp'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
