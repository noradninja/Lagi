"""Verify native forwarding, not gameplay behavior, in the generated owner sites."""
import re
import sys
from pathlib import Path

generated = Path(sys.argv[1])
upstream = Path(sys.argv[2]) / "field" / "field_a7"
expectations = {
    "a7_skyTransporter.cpp": ("s_workArea", "skyTransporter_RenderCallback"),
    "a7_skyTransporterSegment.cpp": ("s_skyTransporterSegment",
                                     "skyTransporterSegment_contextCallback_0605c9b4"),
}
for name, (owner, handler) in expectations.items():
    path = generated / ("field_field_a7_" + name)
    text = path.read_text(encoding="utf-8")
    trace = "--trace" in sys.argv[3:]
    suffix = ", LagiNativeModelTrace>::callback()" if trace else ">::callback()"
    assert text.count("NativeModelThunk<s_workArea, sLCSTarget, " + owner +
                      ", sFieldModelRenderContext, &" + handler + suffix) == 1, name
    assert ("BoundedNativeModelTrace<LagiNativeModelTraceSite" in text) == trace, name
    if trace:
        site = Path(name).stem.removeprefix("a7_")
        assert f'name = "{site}"' in text, name
    assert re.search(r"initFieldModelRenderContext\(&pTask->\w+, static_cast<p_workArea>\(pTask\),"
                     r"\s*reinterpret_cast<void\*>\(lagi::field_callback::NativeModelThunk", text), name
    assert "(void*)&" + handler not in text, name

# No new positive bindings or substitutions for raw guest registrations.
# Compare the actual pinned and generated call sites, not an inferred list of
# program behaviors.
def raw_model_registrations(text):
    calls = re.findall(r"\binitFieldModelRenderContext\s*\([^;]*?\);", text, re.S)
    return sorted(re.sub(r"\s+", "", call) for call in calls
                  if re.search(r"\(void\s*\*\)\s*0x[0-9a-fA-F]+", call))

raw = 0
for path in sorted(upstream.glob("*.cpp")):
    pinned = raw_model_registrations(path.read_text(encoding="utf-8"))
    if not pinned:
        continue
    generated_path = generated / ("field_field_a7_" + path.name)
    actual = raw_model_registrations(generated_path.read_text(encoding="utf-8"))
    assert pinned == actual, path.name
    raw += len(pinned)
assert raw == 5, "review source inventory if registrations change"
print(f"PASS: two typed native forwarders, {raw} unresolved registrations unchanged")
