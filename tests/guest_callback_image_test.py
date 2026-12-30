import importlib.util
from pathlib import Path
import struct

path=Path(__file__).resolve().parent.parent/'tools'/'audit_guest_callback_image.py'
spec=importlib.util.spec_from_file_location('audit_guest_callback_image',path)
m=importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)

base=0x06010000
image=bytearray(64)
# Synthetic test: MOV.L literal at +0x00, aligned PC+4 plus 3*4 = +0x10.
struct.pack_into('>H', image, 0, 0xd403)
struct.pack_into('>I', image, 16, base+32)
struct.pack_into('>I', image, 24, base+32) # unused data literal
assert m.scan(image,base,base+32)==dict(in_image=True,aligned=True,literal_count=2,load_candidates=1)
assert m.scan(image,base,base+33)==dict(in_image=True,aligned=False,literal_count=0,load_candidates=0)
assert not m.scan(image,base,base+64)['in_image']
try:
    m.scan(image,0xfffffff0,base)
except ValueError:
    pass
else:
    raise AssertionError('image overflow was accepted')
# Synthetic exact-prefix matching (not an instruction or actual game fixture).
source = bytes(range(96))
comparison = bytearray(b"\xff" * 100)
comparison[4:68] = source[0:64]
comparison[70:78] = source[0:8]
# Odd-offset hit must not be counted.
comparison[81:89] = source[0:8]
assert m.exact_prefix_matches(source, base, base, comparison, base+0x200) == {
    8:(base+0x204,base+0x246),16:(base+0x204,),32:(base+0x204,),64:(base+0x204,)}
assert m.exact_prefix_matches(source, base, base, source, base, exclude_source_entry=True) == {
    8:(),16:(),32:(),64:()}
repeated = source[:64]+source[:64]
assert m.exact_prefix_matches(repeated, base, base, repeated, base,
                              exclude_source_entry=True)[64] == (base+64,)
# Source/target bases may differ; target alignment follows its address, not offset.
assert m.exact_prefix_matches(source, base, base, comparison, base+0x201)[8] == (base+0x252,)
for kwargs in [dict(address=base+1),dict(address=base+90),dict(widths=()),
               dict(widths=(3,)),dict(comparison_base=0xfffffff0),
               dict(exclude_source_entry=True)]:
    args=dict(source=source,source_base=base,address=base,comparison=comparison,comparison_base=base)
    args.update(kwargs)
    try:
        m.exact_prefix_matches(**args)
    except ValueError:
        pass
    else:
        raise AssertionError(f"invalid comparison was accepted: {kwargs}")
print('PASS: generic callback image audit and exact-prefix synthetic cases')
