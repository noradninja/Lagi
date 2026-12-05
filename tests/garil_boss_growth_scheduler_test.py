"""Compile the growth lifetime fixture against the actual Vita task-host body.
Requires a GCC-compatible host C++ compiler; override CXX if necessary.
The fixture stubs work-area records and leaves native heap cleanup disabled.
"""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[1]
source = (repo / "src/integration/lagi_task_vita.cpp").read_text()
begin = source.index("s_task* taskListHead = nullptr;")
end = source.index("s_task* getTaskFromWorkArea(", begin)
with tempfile.TemporaryDirectory(prefix="lagi-growth-scheduler-") as scratch:
    path = Path(scratch)
    (path / "scheduler.inc").write_text(source[begin:end])
    exe = path / ("test.exe" if os.name == "nt" else "test")
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + [
        "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g",
        "-fsanitize=address,undefined", "-no-pie",
        "-I" + str(repo / "include"), "-I" + scratch,
        str(repo / "tests/garil_boss_growth_scheduler_test.cpp"), "-o", str(exe)
    ], check=True)
    subprocess.run([str(exe)], check=True)
