#include "lagi/e021_rotation_frame.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using namespace lagi;
struct fixedPoint {std::int32_t v{};fixedPoint()=default;fixedPoint(std::int32_t n):v(n){}std::int32_t asS32()const{return v;}};
struct Coeff{std::int16_t m34{},m36{},m38{},m3C{},m3E{},m40{};};
struct Matrix{fixedPoint m[3][3],Mx,My,Mz;}gVdp2RotationMatrix;
struct Registers{std::uint16_t mC0_WPSX0{},mC2_WPSY0{},mC4_WPEX0{},mC6_WPEY0{};};
static Registers regs[2];
struct {unsigned m0_doubleBufferIndex{};Registers* m4_pendingVdp2Regs{};bool m_isDirty{};}vdp2Controls;
static Coeff gCoefficientTables[2][2];
static std::vector<fixedPoint> banks[2][2];
static std::vector<fixedPoint>* gVdp2CoefficientTables[2][2];
static std::vector<unsigned> events;
static unsigned plane;
static std::int32_t horizon;
static bool allowStrip=true;
static E021RotationFrame frame;
static std::array<std::array<std::int32_t,3>,2> translations;
void beginRotationPass(unsigned p,fixedPoint focal){plane=p;events.push_back(10+p);assert(focal.v==0x10000);}
void buildRotationMatrixPitchYaw(fixedPoint pitch,fixedPoint yaw){events.push_back(20+plane);assert(pitch.v==-0x4000000-std::int32_t(frame.rotation[0])*65536);assert(yaw.v==-std::int32_t(frame.rotation[1])*65536);}
void scaleRotationMatrix(fixedPoint x,fixedPoint y){events.push_back(30+plane);assert(x.v==frame.scale&&y.v==frame.scale);}
void writeRotationParams(fixedPoint roll){events.push_back(40+plane);assert(roll.v==-std::int32_t(frame.rotation[2])*65536);gVdp2RotationMatrix.m[0][2]=12345;gVdp2RotationMatrix.m[1][2]=-4321;gVdp2RotationMatrix.m[2][2]=60000;}
void drawCinematicBar(unsigned slot){assert(slot==6+plane);events.push_back(50+plane);}
void commitRotationPass(){events.push_back(60+plane);translations[plane]={gVdp2RotationMatrix.Mx.v,gVdp2RotationMatrix.My.v,gVdp2RotationMatrix.Mz.v};}
std::int32_t computeRotationScrollOffset(){assert(plane==0);events.push_back(70);return horizon;}
bool strip(const E021HorizonStrip& s){events.push_back(80);assert(s.ctrl==0x1004&&s.pmod==0x400&&s.color==0x8000&&s.sortDepth==0x7fffffff);assert((s.coordinates==std::array<std::int16_t,8>{-176,std::int16_t(horizon-114),176,std::int16_t(horizon-114),176,std::int16_t(horizon-110),-176,std::int16_t(horizon-110)}));return allowStrip;}
#include "../src/integration/lagi_e021_background_draw.inc"
static std::vector<std::uint8_t> read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);const auto prg=read(argv[1]),main=read(argv[2]);
    auto word=[](const auto& b,unsigned base,unsigned a){return unsigned(b.at(a-base))*256+b.at(a-base+1);};
    auto lng=[&](const auto& b,unsigned base,unsigned a){return (word(b,base,a)<<16)|word(b,base,a+2);};
    constexpr unsigned p=0x06054000,m=0x06006000;
    assert(lng(prg,p,0x06054eb8)==0x8e14&&lng(prg,p,0x0605503c)==0xfff40b34);
    assert(lng(prg,p,0x06055020)==0x06029028&&lng(prg,p,0x06055028)==0x0602905e);
    assert(lng(prg,p,0x06055034)==0x0602caf4&&lng(prg,p,0x0605502c)==0x7fffffff&&lng(prg,p,0x06055030)==0x8000);
    assert(word(prg,p,0x06055004)==0xff50&&word(prg,p,0x06055006)==0xb0);
    assert(word(prg,p,0x06054f4e)==0x7072&&word(prg,p,0x06054f6c)==0x706e);
    assert(lng(prg,p,0x060551d4)==0xfc000000&&lng(prg,p,0x060551dc)==0x06028fda);
    assert(word(main,m,0x0602cc1e)==0x1004&&word(main,m,0x0602cc20)==0x400);
    for(unsigned p=0;p<2;++p)for(unsigned b=0;b<2;++b){banks[p][b].resize(512);gVdp2CoefficientTables[p][b]=&banks[p][b];}
    frame.scale=0x8e14;frame.projection={251,251};
    for(unsigned b=0;b<2;++b){vdp2Controls.m0_doubleBufferIndex=b;vdp2Controls.m4_pendingVdp2Regs=&regs[b];
        for(int i=-200;i<=200;++i){
            frame.position={i*1234,i*2345,-i*3456};frame.rotation={std::int16_t(i*3),std::int16_t(i*7),std::int16_t(-i*9)};
            frame.clipping={-175,-111,172,108};frame.groundOffset=i*17;horizon=i;
            events.clear();vdp2Controls.m_isDirty=false;assert(lagiDrawE021Background(frame,strip));
            assert((events==std::vector<unsigned>{10,20,30,40,50,60,70,80,11,21,31,41,51,61}));
            for(unsigned p=0;p<2;++p){const auto& t=gCoefficientTables[p][b];assert(t.m34==-1&&t.m36==-1&&t.m38==251&&t.m3C==-1&&t.m3E==-1&&t.m40==0);
                auto mul=[](std::int64_t n){return n>=0?n/65536:-((-n+65535)/65536);};
                assert(translations[p][0]==mul(std::int64_t(frame.scale)*frame.position[0]*16)-12345*251+65536);
                assert(translations[p][1]==mul(std::int64_t(frame.scale)*frame.position[2]*16)+4321*251+65536);
                assert(translations[p][2]==(frame.position[1]-frame.groundOffset-(p?0xbf4cc:0))*16-60000*251);
            }
            assert(regs[b].mC0_WPSX0==std::uint16_t(-350)&&regs[b].mC2_WPSY0==std::uint16_t(-111)&&regs[b].mC4_WPEX0==344&&regs[b].mC6_WPEY0==108&&vdp2Controls.m_isDirty);
        }
    }
    events.clear();banks[1][1].resize(423);assert(!lagiDrawE021Background(frame,strip)&&events.empty());banks[1][1].resize(512);
    assert(!lagiDrawE021Background(frame,nullptr)&&events.empty());frame.projection[0]=0;assert(!lagiDrawE021Background(frame,strip)&&events.empty());frame.projection[0]=251;
    allowStrip=false;assert(!lagiDrawE021Background(frame,strip)&&events.back()==61);
    // Exercise low-word arithmetic at both signed extremes under UBSan.
    frame.position={INT32_MIN,INT32_MAX,INT32_MIN};frame.rotation={INT16_MIN,INT16_MIN,INT16_MIN};frame.groundOffset=INT32_MIN;
    E021RotationPass pass;assert(makeE021RotationPass(frame,1,pass));(void)e021RotationTranslation(pass,{INT32_MIN,INT32_MAX,INT32_MIN});
}
