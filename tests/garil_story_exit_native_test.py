"""Generate actual story module adapter, exercise exit gate and authored case.
Usage: python tests/garil_story_exit_native_test.py PATH_TO_AZEL_LIB
"""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile
repo = Path(__file__).resolve().parents[1]
source = Path(sys.argv[1]).resolve() / "kernel/moduleManager.cpp"
with tempfile.TemporaryDirectory(prefix="lagi-story-exit-") as temp:
    p = Path(temp)
    script = p / "generate.cmake"
    script.write_text(f'''include("{repo / 'cmake/native_garil_story_exit.cmake'}")
file(READ "{source}" input)
file(READ "{repo / 'src/integration/lagi_garil_story_exit.inc'}" adapter)
lagi_adapt_garil_story_exit("${{input}}" "${{adapter}}" output)
file(WRITE "{p / 'generated.cpp'}" "${{output}}")
''')
    subprocess.run(["cmake", "-P", str(script)], check=True)
    generated = (p / "generated.cpp").read_text()
    start = generated.index("    case 0x0B: // MAIN 06027CAA")
    end = generated.index("    case 0x4A:", start)
    (p / "story_case.inc").write_text(generated[start:end])
    assert generated.count("if (lagiHoldGarilStoryExit(pWorkArea)) return;") == 1
    assert generated.count("!lagiModuleOverlayFinished(pWorkArea)") == 2
    assert generated.count("if (gGameStatus.m4_gameStatus == 0x0B && gBattleManager->mE == 2)") == 1
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + ["-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g", "-fsanitize=address,undefined", "-no-pie", "-I"+str(repo / "include"), "-I"+temp, str(repo / "tests/garil_story_exit_native_test.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
