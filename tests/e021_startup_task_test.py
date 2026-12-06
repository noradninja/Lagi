"""Execute the E021 startup task with controlled audio/scheduler services."""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="lagi-e021-startup-") as temp:
    p = Path(temp)
    (p / "audio").mkdir()
    (p / "audio/soundDriver.h").touch()
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + ["-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-g", "-fsanitize=address,undefined", "-no-pie", "-I"+str(repo / "include"), "-I"+temp, str(repo / "tests/e021_startup_task_test.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
