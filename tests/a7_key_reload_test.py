"""Exercise generated segment writes, classification and recount with Disc 1 data."""
from pathlib import Path
from zipfile import ZipFile
import subprocess
import sys
import tempfile
import shutil

root = Path(sys.argv[1]) / "azel_upstream"
common = (root / "field_field_a7_o_fld_a7_common.cpp").read_text(encoding="utf8")
segment = (root / "field_field_a7_a7_skyTransporterSegment.cpp").read_text(encoding="utf8")
with ZipFile(sys.argv[2]) as disc:
    a7 = disc.read("FLD_A7.PRG")
    main = disc.read("1ST_READ.PRG")
masks = main[0x42F14-0x6000:0x42F24-0x6000]
assert masks.hex() == "80402010080402017fbfdfeff7fbfdfe"
for offset, table in [(0x132c, 0x60843d0), (0x874c, 0x6086260)]:
    assert int.from_bytes(a7[offset:offset+4], "big") == table
    assert a7[offset+8:offset+12].hex() == "06042f14"


def function(src, name):
    start = src.index(name)
    return src[start:src.index("\n}", start)+2] + "\n"


def values(b):
    return ",".join(map(str, b))


code = """
#include <cassert>
#include <cstring>
using s8=signed char; using s16=short; using s32=int; using u32=unsigned;
struct { unsigned char bitField[512]; } mainGameState;
struct s_fieldSpecificData_A7 { int m276, m277_segmentsReturned, m278; } data;
struct Field { void* mC; } field{&data};
Field* getFieldTaskPtr(){return &field;}
struct Overlay { int getSaturnPtr(int ea){ return ea; } } overlay;
auto* gFLD_A7=&overlay;
"""
code += f"""
const unsigned char bitMasks[] = {{{values(masks[:8])}}};
const unsigned char reverseBitMasks[] = {{{values(masks[8:])}}};
const unsigned char keys[] = {{{values(a7[0x32260:0x32270])}}};
const unsigned char objects[] = {{{values(a7[0x303d0:0x303e0])}}};
"""
code += """
s16 readSaturnS16(int ea){
    auto* p = ea >= 0x6086260 ? keys+(ea-0x6086260) : objects+(ea-0x60843d0);
    return (p[0]<<8)|p[1];
}
"""
code += function(common, "static void setGameStateBitFromTable")
code += function(common, "static s32 readGameStateBitFromTable")
code += function(common, "void countActiveObjectsA7")
code += function(segment, "static s32 skyTransporterSegment_classify_0605c650")
code += function(segment, "static void skyTransporterSegment_stateAction_0605c686")
code += """
int main(){
    for(int fill : {0,255}) for(int bits=0;bits<256;++bits){
        std::memset(mainGameState.bitField,fill,sizeof mainGameState.bitField);
        int count=0;
        for(int i=0;i<8;++i){
            int set=(bits>>i)&1;
            skyTransporterSegment_stateAction_0605c686(i,set);
            setGameStateBitFromTable(i,set);
            count+=set;
        }
        data={9,9,9};
        countActiveObjectsA7();
        assert(data.m276==count && data.m277_segmentsReturned==count && data.m278==0);
        for(int i=0;i<8;++i){
            assert(bool(skyTransporterSegment_classify_0605c650(i))==bool(bits&(1<<i)));
            int bit=readSaturnS16(0x60843d0+2*i)-0x236;
            assert(bool(mainGameState.bitField[bit/8] & bitMasks[bit%8])==bool(bits&(1<<i)));
        }
    }
}
"""
with tempfile.TemporaryDirectory() as d:
    src = Path(d) / "reload.cpp"
    src.write_text("#include <initializer_list>\n"+code, encoding="utf8")
    cmd = ["cl", "/nologo", "/EHsc", "reload.cpp"] if shutil.which("cl") else [
        "c++", "-std=c++17", "reload.cpp", "-o", "reload.exe"]
    subprocess.run(cmd, cwd=d, check=True)
    subprocess.run([str(Path(d) / "reload.exe")], check=True)
print("PASS: all 256 key combinations with adjacent bits both clear and set")
