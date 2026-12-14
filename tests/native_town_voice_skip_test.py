"""Verify original VM skip stores and generated native speech skip branch."""
import struct
import sys
import zipfile
from pathlib import Path
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[1]
with zipfile.ZipFile(sys.argv[1]) as disc:
    main = disc.read("1ST_READ.PRG")
base = 0x06006000
def code(ea, n):
    return main[ea-base:ea-base+n]
# Configured B/C masks, branch on mF4, delay/F8 zero, F0 one.
assert code(0x0600CEE4,0x12) == bytes.fromhex("854263038541230b2238890a902101ee2118")
assert code(0x0600CEF6,0x10) == bytes.fromhex("8b06901ee3010ed670f80ed670f80e36")
assert code(0x0600CED8,2) == bytes.fromhex("ed00")
assert code(0x0600CF38,2) == bytes.fromhex("0100")
assert code(0x0600CF36,2) == bytes.fromhex("00f4")
# The two literal loads at CEF8 and CEF0 select 100/F4 respectively.
for pc, expected in ((0x0600CEF8,0x100),(0x0600CEF0,0xf4)):
    op=struct.unpack(">H",code(pc,2))[0]
    assert op>>12==9
    assert struct.unpack(">H",code(pc+4+2*(op&255),2))[0]==expected
upstream = Path(sys.argv[2]) / "town/townScript.cpp"
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    output=root/"generated.cpp"
    cmake=root/"test.cmake"
    cmake.write_text('include([=['+str(repo/"cmake/native_town_voice.cmake")+']=])\n'
        +'file(READ [=['+str(upstream)+']=] text)\n'
        +'lagi_adapt_native_town_voice_script("${text}" result)\n'
        +'file(WRITE [=['+str(output)+']=] "${result}")\n')
    subprocess.run(["cmake","-P",str(cmake)],check=True)
    before=upstream.read_text()
    after=output.read_text()
    expected=before.replace("npcData0.m100 = 0;\n            npcData0.mF8 = 0;\n            npcData0.mF0 = 0;",
        "npcData0.m100 = 0;\n            npcData0.mF8 = 0;\n            npcData0.mF0 = 1; // Native MAIN0600CF04; mF4 gate remains unchanged.\n")
    assert before!=after and after==expected
print("PASS native MAIN speech-skip stores and pinned interpreter source adaptation")
