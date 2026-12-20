"""Compile-only dependency probe. No renderer bindings or device execution."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / "shaders/native_corner_light_v.cg").read_text()
prefix = src.split("void main(")[0]
body = src[src.index("    float3 rgb ="):src.index("    // Eight byte levels")]
args = ",\n".join(f"    float3 delta{i}, float3 normal{i}, float3 base{i}" for i in range(4))
calls = "\n".join(f"    float3 c{i} = original(delta{i},normal{i},base{i},lightData);" for i in range(4))
shader = prefix + """
float3 original(float3 aDelta, float3 aNormal, float3 aBase, float4 lightData[5]){
""" + body + """
    return (code - 16.0f) / 31.0f;
}
float3 pick3(float3 a, float3 b, float t){
    return t==0.0f ? a : (t==1.0f ? b : (a+b)*0.5f);
}
void main(float3 aPosition, float2 aTexcoord, float2 grid,
""" + args + """,
    uniform float4x4 wvp, uniform float4 lightData[5],
    float4 out vPosition : POSITION, float2 out vTexcoord : TEXCOORD0,
    float3 out vShade : TEXCOORD1){
""" + calls + """
    vPosition = mul(float4(aPosition,1.0f),wvp);
    vTexcoord = aTexcoord;
    vShade = pick3(pick3(c0,c1,grid.x),pick3(c3,c2,grid.x),grid.y);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / "direct.cg"
    path.write_text(shader)
    out = path.with_suffix(".gxp")
    subprocess.run([os.environ["PSP2CGC"], "-profile", "sce_vp_psp2", str(path),
                    "-Wperf", "-O3", "-o", str(out)], check=True)
    data = out.read_bytes()
    assert data.startswith(b"GXP")
    for name in ["aPosition", "aTexcoord", "grid", "lightData", "wvp"] + [
            f"{field}{i}" for i in range(4) for field in ("delta", "normal", "base")]:
        assert name.encode() + b"\0" in data, name
    print("Direct four-corner compiler probe PASS", len(data), "bytes")
