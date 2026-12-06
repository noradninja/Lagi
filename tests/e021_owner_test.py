"""Execute exact E021 owner callbacks with the native scheduler processTasks.
Controlled task/entry/teardown services; not a complete Vita runtime.
"""
from pathlib import Path
import os
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[1]
source = (repo / 'src/integration/lagi_task_vita.cpp').read_text()
start = source.index('void processTasks(s_task** ppTask)')
end = source.index('void runTasks()', start)
with tempfile.TemporaryDirectory() as temp:
    tmp = Path(temp)
    (tmp / 'scheduler.inc').write_text(source[start:end])
    (tmp / 'kernel').mkdir()
    (tmp / 'kernel/moduleManager.h').touch()
    exe = tmp / 'test'
    for activation in (0, 1):
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g',
                        '-fsanitize=address,undefined','-no-pie','-DLAGI_E021_ACTIVATE='+str(activation),
                        '-I'+str(repo/'include'),'-I'+temp,str(repo/'tests/e021_owner_test.cpp'),'-o',str(exe)],check=True)
        for scenario in range(9):
            subprocess.run([str(exe),str(scenario)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
