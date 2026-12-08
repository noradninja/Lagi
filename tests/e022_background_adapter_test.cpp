#include <cassert>
#include <array>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
#include <string>
#include <cstring>
#include <iostream>
struct fixedPoint {std::int32_t n{};fixedPoint(std::int32_t x=0):n(x){} std::int32_t asS32()const{return n;}static fixedPoint fromInteger(int x){return x*65536;}};
using u32=std::uint32_t;
struct sTownOverlay{const std::uint8_t* m_data;std::size_t m_dataSize;u32 m_base;const std::uint8_t* getSaturnPtr(u32 x){return m_data+(x-m_base);}};
struct Regs{unsigned mE_RAMCTL{},m10_CYCA0{},mA8_LCTA{},mAC_BKTA{},mE0_SPCTL{},mF0_PRISA{},mF2_PRISB{},mF4_PRISC{},mF6_PRISD{},mF8_PRINA{},mFA_PRINB{},mFC_PRIR{},mB8_OVPNRA{},mC0_WPSX0{},mC2_WPSY0{},mC4_WPEX0{},mC6_WPEY0{};} regs;
struct Controls{Regs* m4_pendingVdp2Regs=&regs;unsigned m0_doubleBufferIndex{};bool m_isDirty{};}vdp2Controls;
struct Table{int m34{},m36{},m38{},m3C{},m3E{},m40{};}gCoefficientTables[2][2];
std::vector<fixedPoint> coefficientA0(512),coefficientA1(512);std::vector<fixedPoint>* gVdp2CoefficientTables[2][2]{};
struct Matrix{fixedPoint m[3][3],Mx,My,Mz;}gVdp2RotationMatrix;
std::array<std::uint8_t,0x80000> vram;std::array<std::uint8_t,0x1000> cram;
std::vector<int> calls;std::string dir,fail;int pass=-1;
namespace lagi::disc{bool read_file(const char* name,std::vector<std::uint8_t>& out){if(fail==name)return false;std::ifstream in(dir+"/"+name,std::ios::binary);if(!in)return false;out.assign(std::istreambuf_iterator<char>(in),{});return true;}}
namespace lagi::resident_video{void record_load(const char*,std::uint8_t*,std::size_t){calls.push_back(7);}}
void reinitVdp2(){calls.push_back(1);}void initNBG1Layer(){calls.push_back(2);}
auto* getVdp2Vram(unsigned x){return vram.data()+x;}auto* getVdp2Cram(unsigned x){return cram.data()+x;}
void asyncDmaCopy(const void* s,void* d,unsigned n,int mode){assert(n==512&&!mode);std::memcpy(d,s,n);calls.push_back(3);}
enum {m0_END,m2_CHCN,m5_CHSZ,m6_PNB,m7_CNSM,m27_RPMD,m11_SCN,m34_W0E,m37_W0A,m31_RxKTE};struct sLayerConfig{int type,value;};
void setupRGB0(const sLayerConfig* p){assert(p[4].type==m27_RPMD&&p[4].value==2&&p[8].type==m0_END);calls.push_back(4);}void setupRotationParams(const sLayerConfig* p){assert(p[0].type==m31_RxKTE);calls.push_back(5);}void setupRotationParams2(const sLayerConfig* p){assert(p[0].type==m0_END);calls.push_back(6);}
void setupRotationMapPlanes(int i,const std::array<u32,16>& p){for(auto x:p)assert(x==0x25e60000u+0x800u*i);calls.push_back(8+i);}
void setupVdp2Table(int i,std::vector<fixedPoint>& a,std::vector<fixedPoint>& b,void* v,int n){assert(i==6&&v==getVdp2Vram(0x20000)&&n==128);gVdp2CoefficientTables[0][0]=&a;gVdp2CoefficientTables[0][1]=&b;calls.push_back(10);}
void initRotationCoefficientTables(int i,void* p){assert(i==5&&p==getVdp2Vram(0x24000));calls.push_back(11);}void setVdp2VramU16(unsigned p,unsigned v){assert(!v);vram[p]=vram[p+1]=0;calls.push_back(12);}
fixedPoint intDivide(fixedPoint a,fixedPoint b){return b.n/a.n;}
void beginRotationPass(int i,fixedPoint f){assert(f.n==65536);pass=i;calls.push_back(20+i);}
void buildRotationMatrixPitchYaw(fixedPoint p,fixedPoint y){assert(pass==0&&p.n==-0x4000000&&y.n==4097);calls.push_back(22);}
void scaleRotationMatrix(fixedPoint x,fixedPoint y){assert(x.n==y.n&&x.n==(pass==0?0x40000:0x10000));calls.push_back(23);}
void writeRotationParams(fixedPoint r){assert(pass==0&&!r.n);gVdp2RotationMatrix.m[2][2]=65536;calls.push_back(24);}
void drawCinematicBar(int n){assert(pass==0&&n==6);calls.push_back(25);}void commitRotationPass(){calls.push_back(26+pass);}
int computeRotationScrollOffset(){assert(pass==0);calls.push_back(28);return 500;}
void buildRotationMatrixRoll(fixedPoint r){assert(pass==1&&!r.n);calls.push_back(29);}
void setRotationScrollOffset(int x,int y){assert(pass==1&&x==2048&&y==11*65536);calls.push_back(30);}
#include "../src/integration/lagi_e022_background.inc"
int main(int argc,char** argv){assert(argc==2);dir=argv[1];std::vector<std::uint8_t> prg;assert(lagi::disc::read_file("TWN_E022.PRG",prg));sTownOverlay o{prg.data(),prg.size(),0x6054000};
 fail="CAMPSCR2.PNB";assert(!lagiInitializeE022Background(o)&&calls.empty());fail.clear();assert(lagiInitializeE022Background(o));assert((calls==std::vector<int>{1,2,3,3,4,5,6,7,7,8,9,10,11,12,12}));assert(!std::memcmp(cram.data()+0xa00,prg.data()+0xa05c,512));assert(!std::memcmp(cram.data(),prg.data()+0xa25c,512));
 std::vector<std::uint8_t> asset;assert(lagi::disc::read_file("CAMPSCR2.SCB",asset)&&!std::memcmp(vram.data()+0x40000,asset.data(),asset.size()));assert(lagi::disc::read_file("CAMPSCR2.PNB",asset)&&!std::memcmp(vram.data()+0x60000,asset.data(),asset.size()));
 calls.clear();lagi::E022BackgroundFrame f;f.ground=5;lagiUpdateE022Background(f);assert(!f.ground);f.rotation={0,-4097,0};f.clipping={0,0,352,224};f.projection={251,251};assert(lagiDrawE022Background(f));assert((calls==std::vector<int>{20,22,23,24,25,26,28,21,29,23,30,27}));assert(regs.mC4_WPEX0==704&&regs.mC6_WPEY0==224);assert(gCoefficientTables[0][0].m34==176&&gCoefficientTables[1][0].m36==112);calls.clear();gVdp2CoefficientTables[0][0]=nullptr;assert(!lagiDrawE022Background(f)&&calls.empty());std::cout<<"E022 native background adapter fixture: PASS\n";
}
