#include "lagi/e021_rotation_frame.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using u16=std::uint16_t;using s16=std::int16_t;using u32=std::uint32_t;
struct FP{std::int32_t v{};std::int32_t asS32()const{return v;}};
struct Extended{float depth{};unsigned frameIndex{};};
struct Command {u16 m0_CMDCTRL{},m4_CMDPMOD{},m6_CMDCOLR{},m8_CMDSRCA{},mA_CMDSIZE{};s16 mC_CMDXA{},mE_CMDYA{},m10_CMDXB{},m12_CMDYB{},m14_CMDXC{},m16_CMDYC{},m18_CMDXD{},m1A_CMDYD{};Extended extended{};};
static unsigned frameIndex=1,tags{};
static Extended* createVdp1ExtendedCommand(Command& cmd){assert(!cmd.extended.frameIndex);++tags;cmd.extended.frameIndex=frameIndex;return &cmd.extended;}
struct Packet{u16 m4_bucketTypes{};Command* m6_vdp1EA{};};
static std::vector<Command> mainContextVdp1[2];
struct Context{std::vector<Command>::iterator m0_currentVdp1WriteEA;unsigned mC{},m1C{};Packet* m20_pCurrentVdp1Packet{};Packet m24_vdp1Packets[1024];};
struct {Context m14_vdp1Context[2];struct{FP m38_oneOverFarClip;}m405C;}graphicEngineStatus;
#include "../src/integration/lagi_e021_horizon_packet.inc"
int main(int argc,char** argv){
    assert(argc==3);std::ifstream f(argv[1],std::ios::binary),g(argv[2],std::ios::binary);
    std::vector<std::uint8_t> main(std::istreambuf_iterator<char>(f),{}),prg(std::istreambuf_iterator<char>(g),{});
    auto word=[](const auto& bytes,unsigned base,unsigned a){return unsigned(bytes.at(a-base))*256+bytes.at(a-base+1);};
    auto lng=[&](const auto& bytes,unsigned base,unsigned a){return (word(bytes,base,a)<<16)|word(bytes,base,a+2);};
    assert(lng(main,0x06006000,0x0602cc28)==0x0604bcb8&&lng(main,0x06006000,0x0602cc2c)==0x0604fd38);
    assert(lng(prg,0x06054000,0x06054110)==0x0604bca4&&word(prg,0x06054000,0x060540fa)==0x4094);
    assert(word(main,0x06006000,0x0602cb36)==0x0707&&word(main,0x06006000,0x0602cb3a)==0x4029);
    auto& c=graphicEngineStatus.m14_vdp1Context[0];mainContextVdp1[0].resize(1018);
    for(auto reciprocal:{0,1,2,0x200,0x201,0x400,0x7fffffff,INT32_MIN}){
        ++frameIndex;const auto before=tags;
        graphicEngineStatus.m405C.m38_oneOverFarClip.v=reciprocal;
        c.mC=c.m1C=0;c.m0_currentVdp1WriteEA=mainContextVdp1[0].begin();c.m20_pCurrentVdp1Packet=c.m24_vdp1Packets;
        for(unsigned i=0;i<1018;++i){auto strip=lagi::e021HorizonStrip(int(i)-500);assert(lagiSubmitE021HorizonStrip(strip));auto& cmd=mainContextVdp1[0][i];auto& pkt=c.m24_vdp1Packets[i];
            assert(cmd.m0_CMDCTRL==0x1004&&cmd.m4_CMDPMOD==0x400&&cmd.m6_CMDCOLR==0x8000&&!cmd.m8_CMDSRCA&&!cmd.mA_CMDSIZE);
            assert(cmd.extended.frameIndex==frameIndex&&cmd.extended.depth==1.0f&&tags==before+i+1);
            assert((strip.coordinates==std::array<s16,8>{cmd.mC_CMDXA,cmd.mE_CMDYA,cmd.m10_CMDXB,cmd.m12_CMDYB,cmd.m14_CMDXC,cmd.m16_CMDYC,cmd.m18_CMDXD,cmd.m1A_CMDYD}));
            const auto expected=std::uint16_t((std::uint64_t(strip.sortDepth)*std::uint32_t(reciprocal))>>16);
            assert(pkt.m4_bucketTypes==expected&&pkt.m6_vdp1EA==&cmd&&c.mC==i+1&&c.m1C==i+1);
        }
        auto strip=lagi::e021HorizonStrip(0);assert(!lagiSubmitE021HorizonStrip(strip)&&c.mC==1018&&c.m1C==1018&&tags==before+1018);
    }
    auto strip=lagi::e021HorizonStrip(0);c.mC=c.m1C=0;c.m0_currentVdp1WriteEA=mainContextVdp1[0].begin();c.m20_pCurrentVdp1Packet=c.m24_vdp1Packets+1024;assert(!lagiSubmitE021HorizonStrip(strip));
    c.m20_pCurrentVdp1Packet=nullptr;assert(!lagiSubmitE021HorizonStrip(strip));c.m20_pCurrentVdp1Packet=c.m24_vdp1Packets;
    c.m1C=1024;assert(!lagiSubmitE021HorizonStrip(strip));c.m1C=0;c.m0_currentVdp1WriteEA=mainContextVdp1[0].end();assert(!lagiSubmitE021HorizonStrip(strip));
    assert(tags==8*1018);
}
