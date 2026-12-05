#include "lagi/e021_background_plan.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;
struct sTownOverlay{u8* m_data{};std::size_t m_dataSize{};u32 m_base{};u8* getSaturnPtr(u32 a){return m_data+a-m_base;}};
struct Regs{u16 m3A_PLSZ{},mE_RAMCTL{},mEC_CCCTL{},mE0_SPCTL{},mB8_OVPNRA{},mB4_KTCTL{};u32 m10_CYCA0{},mA8_LCTA{},mAC_BKTA{};u16 mF0_PRISA{},mF2_PRISB{},mF4_PRISC{},mF6_PRISD{},mF8_PRINA{},mFA_PRINB{},mFC_PRIR{};};
static Regs regs;
struct {Regs* m4_pendingVdp2Regs{};bool m_isDirty{};} vdp2Controls;
static std::array<u8,0x80000> vram;static std::array<u8,0x1000> cram;
static std::vector<int> coefficientA0(512),coefficientA1(512),coefficientB0(512),coefficientB1(512);
static std::map<std::string,std::vector<u8>> files;
static std::string failRead;
static unsigned reads{},reinitializations{},dma{},loads{},maps{},tables{},params{},rgb{},nbg{};
namespace lagi::disc {bool read_file(const char* name,std::vector<u8>& out){++reads;if(failRead==name)return false;out=files.at(name);return true;}}
namespace lagi::resident_video {void record_load(const char* name,u8* dest,std::size_t size){++loads;assert(size==files.at(name).size()&&std::equal(files.at(name).begin(),files.at(name).end(),dest));}}
void reinitVdp2(){++reinitializations;assert(reads>=3);regs={};regs.m3A_PLSZ=0x3333;regs.mEC_CCCTL=0xaaaa;regs.mE0_SPCTL=0xffff;regs.mE_RAMCTL=0x5678;regs.mA8_LCTA=regs.mAC_BKTA=0xffffffff;vdp2Controls.m4_pendingVdp2Regs=&regs;}
void initNBG1Layer(){++nbg;}
u8* getVdp2Cram(u32 a){return cram.data()+a;}
u8* getVdp2Vram(u32 a){return vram.data()+a;}
void asyncDmaCopy(u8* src,u8* dst,u32 size,u32 arg){assert(!arg);++dma;std::copy_n(src,size,dst);}
void setVdp2VramU16(u32 a,u16 v){vram[a]=v>>8;vram[a+1]=v;}
enum eVdp2LayerConfig{m0_END=0,m13=13,m31_RxKTE=31,m46_MAX=46};
struct sLayerConfig{eVdp2LayerConfig m_configType;u32 m_value;};
void setupRGB0(const sLayerConfig* p){++rgb;const unsigned types[]={2,5,6,7,27,11,34,37,0};for(unsigned i=0;i<9;++i)assert(unsigned(p[i].m_configType)==types[i]);}
void setupRotationParams(const sLayerConfig* p){++params;assert(p[0].m_configType==31&&p[1].m_configType==13&&p[2].m_configType==0);regs.m3A_PLSZ=(regs.m3A_PLSZ&0xf3ff)|0x400;regs.mB4_KTCTL|=1;}
void setupRotationParams2(const sLayerConfig* p){++params;assert(p[0].m_configType==31&&p[1].m_configType==0);regs.mB4_KTCTL|=0x100;}
void setupRotationMapPlanes(unsigned plane,const std::array<u32,16>& map){++maps;assert(map[0]==0x25e60000+plane*0x800);for(unsigned i=1;i<16;++i)assert(map[i]==0x25e64000);}
void setupVdp2Table(unsigned slot,std::vector<int>& a,std::vector<int>& b,u8* dest,unsigned count){++tables;assert(count==0x80);assert(slot==6?(&a==&coefficientA0&& &b==&coefficientA1&&dest==vram.data()+0x20000): (slot==7&& &a==&coefficientB0&& &b==&coefficientB1&&dest==vram.data()+0x24000));}
void initRotationCoefficientTables(unsigned slot,u8* dest){++tables;assert(slot==5&&dest==vram.data()+0x2a000);}
#include "../src/integration/lagi_e021_background_init.inc"
static std::vector<u8> read(const std::string& name){std::ifstream f(name,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==2);std::string dir=std::string(argv[1])+"/";auto prg=read(dir+"TWN_E021.PRG"),main=read(dir+"1ST_READ.PRG");
    auto word=[&](u32 a){auto off=a-0x06006000;return unsigned(main.at(off))*256+main.at(off+1);};
    assert(word(0x060344ba)==0x3fff&&word(0x060343f2)==0x4d18&&word(0x06034400)==0x4d08);
    assert(word(0x0603452e)==0x0106&&word(0x06034690)==0xec&&word(0x060346ba)==0xffbf);
    for(const auto* name:{"EVT021.SCB","EVT021.PNB","SPACE.PNB"})files[name]=read(dir+name);
    sTownOverlay overlay{prg.data(),prg.size(),0x06054000};std::int32_t scale=-1;
    vram.fill(0xa5);cram.fill(0x5a);const auto before=vram;const auto beforeCram=cram;
    for(const auto* name:{"EVT021.SCB","EVT021.PNB","SPACE.PNB"}){failRead=name;assert(!lagiInitializeE021Background(overlay,scale)&&scale==-1&&!reinitializations&&vram==before&&cram==beforeCram);}
    failRead.clear();files["SPACE.PNB"].push_back(0);assert(!lagiInitializeE021Background(overlay,scale)&&!reinitializations);files["SPACE.PNB"].pop_back();
    auto& kind=prg.at(0x06062c53-0x06054000);auto old=kind;kind=1;assert(!lagiInitializeE021Background(overlay,scale)&&!reinitializations);kind=old;
    coefficientB1.resize(511);assert(!lagiInitializeE021Background(overlay,scale)&&!reinitializations);coefficientB1.resize(512);
    assert(lagiInitializeE021Background(overlay,scale)&&scale==0x8e14);
    assert(reinitializations==1&&nbg==1&&dma==3&&loads==3&&maps==2&&tables==3&&params==2&&rgb==1);
    assert(regs.m3A_PLSZ==0x7733&&regs.mB4_KTCTL==0x101&&regs.mEC_CCCTL==0xabea&&regs.mE0_SPCTL==0xdbf3);
    assert(regs.mE_RAMCTL==0x56b4&&regs.m10_CYCA0==0x310f754f&&regs.mB8_OVPNRA==0x5000&&vdp2Controls.m_isDirty);
    assert(regs.mA8_LCTA==0xfff95200&&regs.mAC_BKTA==0xfff95300);
    assert(regs.mF0_PRISA==0x304&&regs.mF2_PRISB==0x407&&regs.mF4_PRISC==0x404&&regs.mF6_PRISD==0x404&&regs.mF8_PRINA==0x600&&regs.mFA_PRINB==0x700&&regs.mFC_PRIR==3);
    auto expected=before;for(const auto& p:std::array<std::pair<const char*,unsigned>,3>{{{"EVT021.SCB",0x40000},{"EVT021.PNB",0x60000},{"SPACE.PNB",0x64000}}})std::copy(files.at(p.first).begin(),files.at(p.first).end(),expected.begin()+p.second);
    expected[0x2a400]=expected[0x2a401]=expected[0x2a600]=expected[0x2a601]=0;assert(vram==expected);
    auto expectedC=beforeCram;for(const auto& p:std::array<std::array<unsigned,3>,3>{{{{0x06061db0,0xa00,0x200}},{{0x06061bb0,0xc00,0x200}},{{0x06062bb0,0x80,0x20}}}})std::copy_n(prg.begin()+(p[0]-0x06054000),p[2],expectedC.begin()+p[1]);assert(cram==expectedC);
}
