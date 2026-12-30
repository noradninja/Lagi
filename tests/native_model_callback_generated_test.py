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

# A5's existing handlers now use the same typed dispatch contract. The
# remaining registration arguments must be byte-for-byte equivalent modulo
# whitespace, and no new field task/handler is selected by this adaptation.
garil = {
    "a5_exitTriggerEntity.cpp": ("sA5ExitTriggerEntity", "pThis", "m34_modelCtx",
                                 "a5ExitTrigger_contextCallback", "(void*)&"),
    "a5_sandfallEntity.cpp": ("sA5SandfallEntity", "p", "m14_modelCtx",
                             "a5SandfallEntity_discoveryCallback", "(void*)&"),
    "a5_sandWorm.cpp": ("sA5SandWorm", "pThis", "m10C_modelCtx",
                       "a5_sandWorm_renderContextHook", "reinterpret_cast<void*>(&"),
    "a5_sceneryEntity.cpp": ("sA5SceneryEntity", "pThis", "m24_modelCtx",
                            "a5SceneryEntity_contextCallback", "(void*)&"),
}
def compact(value):
    return re.sub(r"\s+", "", value)

for name, (owner, task, context, handler, cast) in garil.items():
    pinned = (upstream.parent / "field_a5" / name).read_text(encoding="utf-8")
    actual = (generated / ("field_field_a5_" + name)).read_text(encoding="utf-8")
    old_first = f"initFieldModelRenderContext(&{task}->{context},{task},{cast}{handler}"
    if cast.startswith("reinterpret"):
        old_first += ")"
    old_first += ","
    new_first = (f"initFieldModelRenderContext(&{task}->{context},static_cast<p_workArea>({task}),"
                 f"reinterpret_cast<void*>(lagi::field_callback::NativeModelThunk<s_workArea,"
                 f"sLCSTarget,{owner},sFieldModelRenderContext,&{handler}>::callback()),")
    old_compact, new_compact = compact(pinned), compact(actual)
    assert old_compact.count(old_first) == 1, name
    assert new_compact.count(new_first) == 1, name
    assert old_first not in new_compact, name
    # Preserve all other initializer arguments, rather than checking only the
    # presence of a thunk somewhere in the generated translation unit.
    tail = old_compact.split(old_first, 1)[1].split(");", 1)[0]
    assert new_compact.split(new_first, 1)[1].split(");", 1)[0] == tail, name
print("PASS: all four existing A5 model registrations use the native dispatcher signature")
