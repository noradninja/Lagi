"""Compile the real native shop owner adapter against mock platform services.
Usage: python tests/native_shop_task_host_test.py PDS_Disc_1_contents.zip
Requires a host C++20 compiler supporting address/undefined sanitizers.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

repo = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp, zipfile.ZipFile(sys.argv[1]) as disc:
    root = Path(tmp)
    (root / 'lagi').mkdir()
    (root / 'commonOverlay.h').touch()
    (root / 'lagi/platform.h').touch()
    (root / 'CARA.PRG').write_bytes(disc.read('TWN_CARA.PRG'))
    flags = ['-std=c++20', '-Wall', '-Wextra', '-Werror',
             '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie',
             '-I'+str(root), '-I'+str(repo/'include')]
    for source in ('native_shop_task_host_test.cpp', 'native_shop_indicators_test.cpp'):
        binary = root / Path(source).stem
        subprocess.run([os.environ.get('CXX','g++'), *flags,
                        str(repo/'tests'/source), '-o', str(binary)], check=True)
        subprocess.run([str(binary), str(root/'CARA.PRG')], check=True)
