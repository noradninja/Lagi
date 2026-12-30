"""Check generated field counter observers preserve the pinned calls and bound ownership mutations."""
from pathlib import Path
from collections import Counter
import re
import sys

root = Path(sys.argv[1])
source = (root / "field_field_a7_a7_skyTransporterSegment.cpp").read_text(encoding="utf-8")
events = Counter(re.findall(r'lagiTraceFieldSoundOwner\("([^"]+)"', source))
assert events == {"gate": 1, "increment": 1, "decrement": 2, "start": 4, "stop": 2}, events
assert source.count("lagi::nativeSoundOwnerAcquire(pFieldData->m278);") == 1
assert source.count("lagi::nativeSoundOwnerRelease(pFieldData->m278);") == 2
assert "pFieldData->m278++;" not in source
assert "pFieldData->m278--;" not in source
assert source.count("if (pFieldData->m278 == 0)") == 3
assert "if ((s8)pFieldData->m278 <= 0)" not in source
for call in ("playSystemSoundEffect(0x70);", "playBattleSoundEffect(0x70);",
             "playSystemSoundEffect(0x75);"):
    assert source.count(call) == 2, call
assert re.search(r'lagiTraceFieldSoundOwner\("gate"[^;]+;\s+if \(pFieldData->m278 == 0\)', source)
for m in re.finditer(r'\{ const unsigned lagiSoundBefore[^;]+; (lagi::nativeSoundOwner(?:Acquire|Release)\(pFieldData->m278\);) (lagiTraceFieldSoundOwner[^;]+;) \}', source):
    assert "lagiSoundBefore, unsigned(pFieldData->m278)" in m[2]
assert len(re.findall(r'\{ const unsigned lagiSoundBefore[^;]+;', source)) == 3
print("PASS: bounded owner mutations, exact existing request sites, zero-owner gates")
