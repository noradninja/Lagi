"""Extract the actual generated selection arm into a host-only service mock.

No game data, model, or enemy logic is included. The surrounding mock
records existing camera/cancel/commit calls and controls registry readiness.
Run with generated-source dir and an output .cpp path, then compile that
file against include/ with assertions enabled.
"""
from pathlib import Path
import sys

source = (Path(sys.argv[1]) / "battle_battleEngine.cpp").read_text(encoding="utf-8")
start = source.index("void battleEngine_updateBattleMode_0_shootEnemyWithGun(")
end = source.index("case 3: // consume energy bar", start)
arm = source[source.index("case 1: // select enemy phase", start):end]
assert arm.count("m20A_numSelectableEnemies <= 0 || !lagi::nativeActiveTargetAt") == 1
assert arm.count("battleEngine_resetBattleCameraPreset();") == 1
assert arm.count("battleEngine_SetBattleMode16();") == 1
assert arm.count("m38D_battleSubMode = 3;") == 1

prelude = r"""
#include "lagi/native_target_snapshot.h"
#include <array>
#include <cassert>
struct Target { unsigned m50_flags{}; int pos=7; };
struct Entry { Target* m4_targetable{}; int m0_isActive=1; };
struct TargetSystem {
    int m20A_numSelectableEnemies=0;
    std::array<Entry*,4> m0_enemyTargetables{};
};
struct Engine {
    int m38D_battleSubMode=1, m39C_maxSelectableEnemies=0, m398_currentSelectedEnemy=0;
    int m40C_gunTarget=0, m1A0_battleAutoScrollDelta=0, m384_battleModeDelay=77;
    int m388=0, current=0, desired=0;
    int* m3D4_pCurrentCameraPosition=&current;
    int* m3D8_pDesiredCameraPosition=&desired;
    struct { int m4000000=0, m4000=0; } m188_flags;
};
struct Grid { int m140_desiredCameraTarget[3]{}; };
struct Overlay { TargetSystem* mC_targetSystem; Engine* m4_battleEngine; Grid* m8_gridTask; };
struct Manager { Overlay* m10_battleOverlay; };
struct Input { unsigned mC_newButtonDown2=0, m8_newButtonDown=0; };
struct Graphics { struct { struct { Input m0_current; } m0_inputDevices[1]; } m4514; };
static Engine engine;
static TargetSystem targets;
static Grid grid;
static Overlay overlay{&targets,&engine,&grid};
static Manager manager{&overlay};
static auto* gBattleManager=&manager;
static Graphics graphicEngineStatus;
static int resetCalls=0, cancelCalls=0, sound=0, unexpectedCommit=0;
static void playSystemSoundEffect(int id) { sound=id; }
static int* getBattleTargetablePosition(Target& t) { return &t.pos; }
static int vecDistance(int a,int b) { return a-b; }
static void battleEngine_resetBattleCameraPreset() { ++resetCalls; }
static void battleEngine_SetBattleMode16() { ++cancelCalls; }
static void update(Engine* pThis) {
    switch(pThis->m38D_battleSubMode) {
"""
postlude = r"""
    case 3: ++unexpectedCommit; break;
    default: assert(false);
    }
}
int main() {
    auto& input=graphicEngineStatus.m4514.m0_inputDevices[0].m0_current;
    Target target{};
    Entry entry{&target};
    targets.m0_enemyTargetables[0]=&entry; // Stale positive slot while count is zero.
    // An empty published list cannot commit even with confirm held.
    for(int i=0;i<20;++i) {
        input.m8_newButtonDown=2;
        update(&engine);
        assert(engine.m38D_battleSubMode==1 && engine.m384_battleModeDelay==77);
    }
    assert(unexpectedCommit==0 && resetCalls==0 && cancelCalls==0);
    // Existing cancellation is still available with no targets.
    input.m8_newButtonDown=1;
    update(&engine);
    assert(resetCalls==1 && cancelCalls==1 && sound==1);
    assert(engine.m188_flags.m4000==1 && engine.m188_flags.m4000000==1);
    // Existing cancellation lock remains authoritative.
    engine.m388=0x100;
    update(&engine);
    assert(cancelCalls==1);
    engine.m388=0;
    // Publication of a live target resumes the normal selection arm.
    input.m8_newButtonDown=0;
    targets.m20A_numSelectableEnemies=1;
    update(&engine);
    assert(engine.m38D_battleSubMode==1 && engine.m40C_gunTarget==7);
    assert(target.m50_flags&0x200000);
    // An inactive slot cannot commit.
    entry.m0_isActive=0;
    input.m8_newButtonDown=2;
    update(&engine);
    assert(engine.m38D_battleSubMode==1);
    entry.m0_isActive=1;
    engine.m388=0x80;
    update(&engine);
    assert(engine.m38D_battleSubMode==1);
    engine.m388=0;
    update(&engine);
    assert(engine.m38D_battleSubMode==3 && engine.m384_battleModeDelay==0);
    assert(unexpectedCommit==0); // No same-tick fall-through.
}
"""
Path(sys.argv[2]).write_text(prelude + arm + postlude, encoding="utf-8")
print("PASS: generated selection arm extracted with existing cancellation and explicit readiness gate")
