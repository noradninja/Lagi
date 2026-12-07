"""Exercise actual E021 packet publication and Neptune sprite filter selection.
Controlled native command slots and GPU policy inputs, not a hardware draw.
"""
import os
from pathlib import Path
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[1]
producer = (repo / 'src/integration/lagi_e021_sprite_task.inc').read_text()
renderer = (repo / 'src/platform/vita/neptune_renderer.cpp').read_text()
header = (repo / 'include/lagi/e021_effect_sprite.h').read_text()
start = producer.index('        auto& ctx=graphicEngineStatus.m14_vdp1Context[0];')
end = producer.index('\n    static TypedTaskDefinition', start)
emit = producer[start:end]
start = renderer.index('        const bool sceneSprite = !nativeCanvas &&')
end = renderer.index(';', renderer.index('        const bool pointSampleSprite =', start))+1
policy = renderer[start:end]
bucket = next(line for line in header.splitlines() if line.startswith('inline std::uint16_t e021SpriteBucket('))
with tempfile.TemporaryDirectory(prefix='lagi-e021-sprite-present-') as tmp:
    root = Path(tmp)
    cpp = root / 'test.cpp'
    cpp.write_text('''#include <array>
#include <cassert>
#include <cstdint>
#include <vector>
using s16=std::int16_t;
struct FP{int asS32()const{return 0x200;}};
struct Command{unsigned m0_CMDCTRL{},m4_CMDPMOD{},m6_CMDCOLR{},m8_CMDSRCA{},mA_CMDSIZE{};s16 mC_CMDXA{},mE_CMDYA{},m14_CMDXC{},m16_CMDYC{};bool hasWorldDepth{};std::array<float,4> depth{};};
struct Packet{unsigned m4_bucketTypes{};Command* m6_vdp1EA{};};
static std::vector<Command> mainContextVdp1[2];
struct Context{unsigned mC{},m1C{};std::vector<Command>::iterator m0_currentVdp1WriteEA;Packet* m20_pCurrentVdp1Packet{};Packet m24_vdp1Packets[1024];};
static struct{Context m14_vdp1Context[2];} graphicEngineStatus;
static unsigned tags{};
static void lagiRecordVdp1WorldDepth(Command* cmd,const float* z){++tags;cmd->hasWorldDepth=true;for(unsigned i=0;i<4;++i)cmd->depth[i]=z[i];}
struct Frame{unsigned ctrl=0x1001,pmod=8,color=4,src=8,size=0x108;};
struct Allocation{unsigned m4_vdp1Memory=0x200;};
struct Task{Allocation* m4_vd1Allocation;};
struct Projection{FP m38_oneOverFarClip;};
namespace lagi{''' + bucket + '''}
static void emit(Task* self,const Frame& f,int z,const Projection& c,const std::array<int,4>& xy){
''' + emit + '''
enum class Vdp1UiPass{All,Background,WorldEffects,Foreground};
static std::array<bool,2> filter(bool nativeCanvas,bool background,const Command& command,Vdp1UiPass pass,bool kStochastic,bool mesh){
''' + policy + '''
    return {stochasticSprite,pointSampleSprite};
}
int main(){
    mainContextVdp1[0].resize(2);auto& ctx=graphicEngineStatus.m14_vdp1Context[0];
    ctx.m0_currentVdp1WriteEA=mainContextVdp1[0].begin();ctx.m20_pCurrentVdp1Packet=ctx.m24_vdp1Packets;
    Allocation allocation;Task task{&allocation};Frame frame;Projection projection;
    emit(&task,frame,0x28000,projection,{1,2,3,4});
    const auto& cmd=mainContextVdp1[0][0];assert(tags==1&&cmd.hasWorldDepth&&ctx.mC==1&&ctx.m1C==1);
    assert((cmd.depth==std::array<float,4>{2.5f,2.5f,2.5f,2.5f}));
    assert(cmd.m0_CMDCTRL==0x1001&&cmd.m4_CMDPMOD==0x408&&cmd.m6_CMDCOLR==0x204&&cmd.m8_CMDSRCA==0x208&&cmd.mA_CMDSIZE==0x108);
    assert(ctx.m24_vdp1Packets[0].m6_vdp1EA==&cmd&&ctx.m24_vdp1Packets[0].m4_bucketTypes==lagi::e021SpriteBucket(0x28000,0x200));
    using P=Vdp1UiPass;using F=std::array<bool,2>;
    assert((filter(false,false,cmd,P::WorldEffects,true,false)==F{false,true}));
    assert((filter(false,false,cmd,P::Foreground,true,false)==F{false,true}));
    assert((filter(false,false,Command{},P::Foreground,true,false)==F{true,false}));
    assert((filter(false,false,Command{},P::Foreground,true,true)==F{false,true}));
    assert((filter(false,true,Command{},P::Background,true,false)==F{false,true}));
    assert((filter(false,false,cmd,P::WorldEffects,false,false)==F{false,true}));
    allocation.m4_vd1Memory=0xffff;emit(&task,frame,0x10000,projection,{1,2,3,4});assert(tags==1&&ctx.mC==1);
    allocation.m4_vd1Memory=0x200;ctx.mC=1018;emit(&task,frame,0x10000,projection,{1,2,3,4});assert(tags==1);
    ctx.mC=1;ctx.m20_pCurrentVdp1Packet=nullptr;emit(&task,frame,0x10000,projection,{1,2,3,4});assert(tags==1);
}
''')
    exe = root / 'test'
    subprocess.run([os.environ.get('CXX','g++'), '-std=c++17', '-Wall', '-Wextra', '-Werror', '-O1', '-g', '-fsanitize=address,undefined', '-no-pie', str(cpp), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True, env=dict(os.environ, ASAN_OPTIONS='halt_on_error=1', UBSAN_OPTIONS='halt_on_error=1'))
print('PASS E021 packet depth publication and shared point/UI/mesh filter policy')
