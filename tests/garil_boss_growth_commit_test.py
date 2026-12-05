"""Exercise the checked factory with original Disc 1 assets and the generated
file-bundle cache hooks. Scheduler, model/animation initialization and decoder
allocation types are controlled host substitutes, not a Vita execution.
Usage: python tests/checked_dragon_factory_test.py PATH_TO_AZEL_LIB DISC_DIR
"""
from pathlib import Path
import os
import shlex
import shutil
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
source = Path(sys.argv[1]).resolve() / "kernel"
disc = Path(sys.argv[2]).resolve()
with tempfile.TemporaryDirectory(prefix="lagi-checked-dragon-") as temp:
    p = Path(temp)
    shutil.copyfile(source / "fileBundle.h", p / "fileBundle.h")
    (p / "lagi").mkdir()
    for name in ("PDS.h", "animation.h", "processModel.h", "lagi/lagi_render_bridge.h", "mainMenuDebugTasks.h", "3dEngine_textureCache.h"):
        (p / name).write_text('#include "checked_dragon_factory_test_types.h"\n')
    script = p / "generate.cmake"
    script.write_text(f'''include("{(repo / 'cmake/native_canonical_dragon_cache.cmake').as_posix()}")
file(READ "{(source / 'fileBundle.cpp').as_posix()}" input)
lagi_adapt_canonical_dragon_cache("${{input}}" output)
file(WRITE "{(p / 'fileBundle.cpp').as_posix()}" "${{output}}")
''')
    subprocess.run(["cmake", "-P", str(script)], check=True)
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + [
        "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g",
        "-fsanitize=address,undefined", "-no-pie", "-I" + temp,
        "-I" + str(repo / "tests"), "-I" + str(repo / "include"),
        str(p / "fileBundle.cpp"), str(repo / "tests/garil_boss_growth_commit_test.cpp"),
        "-o", str(exe)
    ], check=True)
    subprocess.run([str(exe), str(disc)], check=True)
