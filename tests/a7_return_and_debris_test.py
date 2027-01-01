"""Run generated battle-return and death callback code with isolated task services."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

root = Path(sys.argv[1]) / "azel_upstream"
loading = (root / "field_battleStart.cpp").read_text(encoding="utf8")
enemy = (root / "center/BTL_A7_2_enemy.cpp").read_text(encoding="utf8")
start = loading.index("case 2:", loading.index("void battleLoading_Draw"))
resume = loading[start:loading.index("case 3:", start)]
start = enemy.index("static void BTL_A7_2_punisher_onDeath")
death = enemy[start:enemy.index("\n}", start)+2]
code = """
#include <cassert>
using s8 = signed char;
struct Field { int m2C_currentFieldIndex, m2E_currentSubFieldIndex; } field;
struct Data { unsigned m278; } data;
struct Task { int m8_status = 2; };
struct Bank { int getSaturnPtr(int addr){return addr;} } bank;
auto* gFLD_A3 = &bank;
Field* getFieldTaskPtr(){ return &field; }
Data* getFieldSpecificData_A7(){ return &data; }
bool loaded;
int requests, pcm;
bool isSoundLoadingFinished(){ return loaded; }
int readSaturnS8(int){ return 108; }
void playPCM(Task*, int){ ++pcm; }
void playSystemSoundEffect(int sound){ if(sound==112){assert(pcm==1); ++requests;} }
namespace lagi::platform::logging { void writef(const char*, unsigned){} }
void tick(Task* pThis){switch(pThis->m8_status){
""" + resume + """
}}
struct Meter { int m31=0; };
void draw(){}
struct sBattleGenericEnemy {
    void (*m_DrawMethod)()=nullptr;
    Meter* mAC_lifeMeter;
    int m2C_models[1];
    struct { int m0_position, mC_rotation; } m30_motion;
};
struct sBTL_A7_2_Punisher : sBattleGenericEnemy { void (*m_DrawMethod)()=draw; };
struct Bundle { int mC_fileBundle; } dramAllocatorEnd[9];
int debris, kills;
void BTL_A7_2_countEnemyKilled(){++kills;}
void createBoneDebris(sBattleGenericEnemy* base,...){
    assert(!static_cast<sBTL_A7_2_Punisher*>(base)->m_DrawMethod);
    ++debris;
}
""" + death + """
int main(){
    for(int region=0;region<=5;region++) for(int sub=0;sub<=2;sub++)
    for(unsigned owners=0;owners<=8;owners++){
        field={region,sub}; data={owners}; Task task; pcm=requests=0;
        loaded=false; tick(&task); assert(!pcm && !requests);
        loaded=true; tick(&task); tick(&task);
        assert(requests==(region==4 && sub==0 && owners>0));
        assert(data.m278==owners && pcm==1 && task.m8_status==3);
    }
    Meter meter;
    sBTL_A7_2_Punisher ship{};
    ship.mAC_lifeMeter=&meter;
    assert(ship.m_DrawMethod);
    BTL_A7_2_punisher_onDeath(&ship);
    assert(!ship.m_DrawMethod && debris==1 && kills==1 && meter.m31==9);
}
"""
with tempfile.TemporaryDirectory() as d:
    Path(d, "check.cpp").write_text(code, encoding="utf8")
    cmd = ["cl", "/nologo", "/std:c++17", "/EHsc", "check.cpp"] if shutil.which("cl") else [
        "c++", "-std=c++17", "check.cpp", "-o", "check.exe"]
    subprocess.run(cmd, cwd=d, check=True)
    subprocess.run([str(Path(d) / "check.exe")], check=True)
print("PASS: 162 audio return cases and concrete draw cleared before debris")
