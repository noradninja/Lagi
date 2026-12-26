import importlib.util
from pathlib import Path
path=Path(__file__).resolve().parent.parent/'tools'/'audit_native_effect_forwarding.py'
spec=importlib.util.spec_from_file_location('audit_native_effect_forwarding',path)
m=importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
submit="[NativeEffectSubmit] id=1 model=0x81234567 generation=2 accepted=1 polygons=8 mesh=4"
append="[NativeEffectAppend] id=1 model=0x81234567 generation=2 polygons=8 mesh=4"
no_mesh_submit=submit.replace("mesh=4","mesh=0")
no_mesh_append=append.replace("mesh=4","mesh=0")
r=m.audit([submit,submit,append,append,no_mesh_submit,no_mesh_append])
assert r["all"]["matched"]==3 and r["mesh"]["matched"]==2
assert r["all"]["status"]=="matched" and r["mesh"]["status"]=="matched"
r=m.audit([submit,submit,append,append.replace("id=1","id=2")])
assert r["mesh"]["status"]=="mismatch" and r["mesh"]["unmatched_submissions"]==1
assert r["mesh"]["unmatched_appends"]==1
r=m.audit([submit.replace("accepted=1","accepted=0"),"[NativeEffectSubmit] malformed"])
assert r["all"]["status"]=="not observed"
assert r["rejected_submissions"]==1 and r["malformed_rows"]==1
assert m.audit([no_mesh_submit,no_mesh_append])["mesh"]["status"]=="not observed"
assert m.audit([])["all"]["status"]=="not observed"
print("PASS: matched duplicates, count-preserving mismatch, rejection, missing evidence")
