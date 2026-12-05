"""Exercise generated result route/dismissal with the native adapter and original assets.
Usage: python tests/garil_boss_result_dispatch_test.py AZEL_LIB DISC_DIR
"""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile
repo = Path(__file__).resolve().parents[1]
azel, disc = [Path(p).resolve() for p in sys.argv[1:]]
with tempfile.TemporaryDirectory(prefix="lagi-result-dispatch-") as temp:
    p = Path(temp)
    (p / "items.h").touch()
    script = p / "generate.cmake"
    script.write_text(f'''include("{repo / 'cmake/native_boss_result_dispatch.cmake'}")
file(READ "{azel / 'battle/battleResultScreen.cpp'}" source)
lagi_adapt_boss_result_dispatch("${{source}}" result)
file(WRITE "{p / 'generated.cpp'}" "${{result}}")
''')
    subprocess.run(["cmake", "-P", str(script)], check=True)
    source = (p / "generated.cpp").read_text()
    start = source.index("bool battleResultScreen_updateSub17(")
    end = source.index("void battleResultScreen_update(", start)
    route = source[start:end]
    # Mirror the existing CMake input/timeout consolidation before extracting.
    old = '''        if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m6_buttonDown & 6)
        {
            if (battleResultScreen_updateSub17(pThis))
                pThis->m72++;
            else {
                PDS_Log("[GarilGrowth] result handoff rejected; retaining result task\\n");
                pThis->m4 = 0x5A;
            }
        }
        if (--pThis->m4 < 0)'''
    new = '''        const bool dismiss = (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m6_buttonDown & 6) != 0;
        if (dismiss || --pThis->m4 < 0)'''
    assert source.count(old)==1
    source=source.replace(old,new)
    start=source.index("    case 6:\n",source.index("void battleResultScreen_update("))
    end=source.index("    case 7:",start)
    (p / "result_dispatch.inc").write_text(route+"void tickResult(sBattleResultScreen* pThis){switch(pThis->m72){\n"+source[start:end].replace("case 6:","case 6: {")+"}\ndefault:break;}}\n")
    exe=p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX","g++"))+["-std=c++17","-Wall","-Wextra","-Werror","-O1","-g","-fsanitize=address,undefined","-no-pie","-I"+str(repo / "include"),"-I"+temp,str(repo / "tests/garil_boss_result_dispatch_test.cpp"),"-o",str(exe)],check=True)
    subprocess.run([str(exe),str(disc / "BTL_A3.PRG"),str(disc / "COMMON.DAT")],check=True)
