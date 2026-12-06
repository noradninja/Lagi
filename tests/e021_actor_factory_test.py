"""Exercise the late actor transform and exact generated factory body.
Usage: python tests/e021_actor_factory_test.py AZEL_LIB E021.EPK
Controlled native allocator/decoder services; not the full generated build.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
repo = Path(__file__).resolve().parents[1]
azel, epk = map(lambda x: Path(x).resolve(), sys.argv[1:])
with tempfile.TemporaryDirectory() as temp:
    tmp = Path(temp)
    script = f'''cmake_minimum_required(VERSION 3.17)
include("{repo.as_posix()}/cmake/native_e021_playback.cmake")
include("{repo.as_posix()}/cmake/native_e021_stream_actor.cmake")
include("{repo.as_posix()}/cmake/native_e021_actor_admission.cmake")
file(READ "{azel.as_posix()}/town/townCutscene.cpp" source)
lagi_adapt_e021_stream_actor("${{source}}" source)
string(REPLACE "        //patchFilePointers(iVar4->getRawBuffer(), uVar3);" "        piVar2->m0->setPatchFilePointers(uVar3);" source "${{source}}")
string(REPLACE "    pHierarchy->patchFilePointers(piVar2->m4->m4_vdp1Memory);" "    // The bundle patches each hierarchy model once at its native VRAM base." source "${{source}}")
string(REPLACE "            iVar1 = cutsceneCommandDefault(psParm1);" "            iVar1 = cutsceneCommandDefault(psParm1);\\n            if(iVar1!=0)lagi::e021NativePlayback.error(psParm1);" source "${{source}}")
lagi_adapt_e021_actor_admission("${{source}}" source)
file(WRITE "{tmp.as_posix()}/generated.cpp" "${{source}}")
'''
    (tmp/'generate.cmake').write_text(script)
    subprocess.run(['cmake','-P',str(tmp/'generate.cmake')],check=True)
    source=(tmp/'generated.cpp').read_text()
    start=source.index('s32 cutsceneCommandDefault(sStreamingFile* psParm1)\n{')
    end=source.index('\n}',start)+2
    factory=source[start:end]
    assert 'if(e021OwnsStream(psParm1))psParm1->m28.m0=-1;' in source
    (tmp/'factory.inc').write_text(factory)
    exe=tmp/'test'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g','-fsanitize=address,undefined','-no-pie','-I'+str(repo/'include'),'-I'+temp,str(repo/'tests/e021_actor_factory_test.cpp'),'-o',str(exe)],check=True)
    subprocess.run([str(exe),str(epk)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
