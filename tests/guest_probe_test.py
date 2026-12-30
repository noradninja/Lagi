from pathlib import Path
import struct
import subprocess
import sys
import tempfile

exe=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as dir:
    image=Path(dir)/"synthetic.bin"
    def run(words,*other):
        image.write_bytes(struct.pack(">"+"H"*len(words),*words))
        args=other or ("0x1000","0x1000","0x2000","0x100","16")
        return subprocess.run([str(exe),str(image),*args],capture_output=True,text=True)
    r=run([0xe02a,0x000b,0x0009])
    assert r.returncode==0 and "status=completed" in r.stdout and "retired=3" in r.stdout,r
    r=run([0xffff])
    assert r.returncode==2 and "stop=unsupported-instruction" in r.stdout,r
    r=run([0x6122])
    assert r.returncode==2 and "access=unmapped" in r.stdout,r
    r=run([0xaffe,0x0009])
    assert r.returncode==2 and "status=budget-exhausted" in r.stdout,r
    extra=Path(dir)/"additional.bin"
    extra.write_bytes(struct.pack(">HH",0x000b,0x0009))
    # BSR from 0x1002 reaches a separate executable image at 0x1100.
    r=run([0x4f22,0xb07d,0x0009,0x4f26,0x000b,0x0009],
          "0x1000","0x1000","0x2000","0x100","16",str(extra),"0x1100")
    assert r.returncode==0 and "status=completed" in r.stdout,r
    r=run([0x000b,0x0009],"0x1000","0x1000","0x2000","0x100","16",str(extra),"0x1000")
    assert r.returncode==1 and "overlapping" in r.stderr,r
    r=run([0x000b,0x0009],"0x1000","0x1000","0x1000","0x100","16")
    assert r.returncode==1 and "overlapping" in r.stderr,r
print("PASS: offline probe synthetic return, fault, budget and mapping validation")
