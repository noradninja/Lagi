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
print('PASS: generic callback image audit synthetic cases')
