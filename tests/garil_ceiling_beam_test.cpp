#include "lagi/garil_ceiling_beams.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <vector>
using s32=std::int32_t;using s16=std::int16_t;using u16=std::uint16_t;using u32=std::uint32_t;
struct FP {s32 v{};FP()=default;FP(s32 n):v(n){}s32 asS32()const{return v;}};
struct sVec3_FP:std::array<FP,3>{sVec3_FP()=default;sVec3_FP(s32 x,s32 y,s32 z){(*this)[0]=x;(*this)[1]=y;(*this)[2]=z;}};
struct Task {bool finished{},paused{};void markFinished(){finished=true;}void markPaused(){paused=true;}void clearPaused(){paused=false;}};
struct Allocation{u16 m4_vdp1Memory=0x1800;}allocation;
struct Area {virtual ~Area()=default;Task task;Task* getTask(){return &task;}Allocation* m4_vd1Allocation{};};
using p_workArea=Area*;
template<class T>struct s_workAreaTemplate:Area{struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};};
template<class T>using s_workAreaTemplateWithCopy=s_workAreaTemplate<T>;
struct npcFileDeleter:Area{} bundle;
static std::vector<std::unique_ptr<Area>> objects;
static unsigned allocations{},releases{},rng{},matrixDepth{},depthRecords{},matrixCalls{};
static std::vector<Area*> children;
template<class T>T* createSubTask(p_workArea,const typename T::TypedTaskDefinition* def){auto p=std::make_unique<T>();auto* ptr=p.get();objects.push_back(std::move(p));if(def->init)def->init(ptr);return ptr;}
template<class T>T* createSubTaskWithCopy(Area* parent,const typename T::TypedTaskDefinition* def){assert(parent==&bundle);auto* p=createSubTask<T>(parent,def);p->m4_vd1Allocation=parent->m4_vd1Allocation;children.push_back(p);return p;}
static npcFileDeleter* allocateNPC(Area*,int slot){assert(slot==6);++allocations;bundle.m4_vd1Allocation=&allocation;return &bundle;}
static void decreaseNPCRefCount(int slot){assert(slot==6);++releases;}
static unsigned randomNumber(){return rng++;}
struct Dragon{sVec3_FP m8_position;};struct Grid{u32 m1C8_flags{};};
struct Overlay{Dragon* m18_dragon;Grid* m8_gridTask;};struct Manager{Overlay* m10_battleOverlay;};
static Dragon dragon;static Grid grid;static Overlay overlay{&dragon,&grid};static Manager manager{&overlay};static auto* gBattleManager=&manager;
static std::vector<unsigned char> prg,common,mainPrg,texture;
struct File{u32 getSaturnPtr(u32 ea){return ea;}}file;static auto* g_BTL_A5_2=&file;
static u32 lng(const std::vector<unsigned char>& data,unsigned i){return (u32(data.at(i))<<24)|(u32(data.at(i+1))<<16)|(u32(data.at(i+2))<<8)|data.at(i+3);}
static u16 word(const std::vector<unsigned char>& data,unsigned i){return u16(data.at(i)*256+data.at(i+1));}
static s32 readSaturnS32(u32 ea){return lagi::formationSignedBits(lng(prg,ea-0x6054000));}
static FP getSin(unsigned a){return lagi::formationSignedBits(lng(common,0x16e80+4*(a&0xfff)));}
static FP getCos(unsigned a){return lagi::formationSignedBits(lng(common,0x16e80+4*((a&0xfff)+1024)));}
static s32 atan2(s32 y,s32 x){return s32(std::lround(std::atan2(double(y),double(x))*2048/3.14159265358979323846))&0xfff;}
struct Matrix{};static struct{Matrix m28[2];}cameraProperties2;
static sVec3_FP translation;static s32 rotation;
static void pushCurrentMatrix(){assert(!matrixDepth);++matrixDepth;translation={};rotation=0;}
static void popMatrix(){assert(matrixDepth==1);--matrixDepth;}
static void translateCurrentMatrix(const sVec3_FP* v){assert(matrixDepth==1);translation=*v;}
static void rotateCurrentMatrixShiftedZ(s32 v){assert(matrixDepth==1);rotation=v;}
static void transformAndAddVecByCurrentMatrix(const sVec3_FP* in,sVec3_FP* out){++matrixCalls;if(!matrixDepth){*out=*in;return;}auto s=getSin(unsigned(rotation)>>16).asS32(),c=getCos(unsigned(rotation)>>16).asS32();(*out)[0]=lagi::formationAdd(translation[0].asS32(),lagi::formationSubtract(lagi::formationMultiply((*in)[0].asS32(),c),lagi::formationMultiply((*in)[1].asS32(),s)));(*out)[1]=lagi::formationAdd(translation[1].asS32(),lagi::formationAdd(lagi::formationMultiply((*in)[0].asS32(),s),lagi::formationMultiply((*in)[1].asS32(),c)));(*out)[2]=lagi::formationAdd(translation[2].asS32(),(*in)[2].asS32());}
static void transformAndAddVec(const sVec3_FP& in,sVec3_FP& out,const Matrix& matrix){assert(&matrix==&cameraProperties2.m28[0]&&matrixDepth==1);++matrixCalls;out=in;}
struct Command{u16 m0_CMDCTRL{},m4_CMDPMOD{},m6_CMDCOLR{},m8_CMDSRCA{},mA_CMDSIZE{};s16 mC_CMDXA{},mE_CMDYA{},m10_CMDXB{},m12_CMDYB{},m14_CMDXC{},m16_CMDYC{},m18_CMDXD{},m1A_CMDYD{};};
struct Packet{u16 m4_bucketTypes{};Command* m6_vdp1EA{};};
static std::array<std::array<Command,1024>,1> mainContextVdp1;
static Packet packets[1024];
struct Context{Command* m0_currentVdp1WriteEA=mainContextVdp1[0].begin();Packet* m20_pCurrentVdp1Packet=packets;Packet* m24_vdp1Packets=packets;unsigned m1C{},mC{};};
struct Clip{s16 mC=-176,mE=175,mA=-112,m8=111,m4=-512,m6=511,m2=-512,m0=511;FP m10_nearClipDistance=0x10000,m14_farClipDistance=0x200000,m18_widthScale=176,m1C_heightScale=112,m38_oneOverFarClip=0x800;};
static struct{Clip m405C;Context m14_vdp1Context[1];}graphicEngineStatus;
static void lagiRecordVdp1WorldDepth(const void* cmd,const float depths[4]){assert(cmd==&mainContextVdp1[0][depthRecords]);assert(depths[0]>0&&depths[0]==depths[1]&&depths[2]>0&&depths[2]==depths[3]);++depthRecords;}
namespace lagi::platform::logging{template<class... A>void writef(const char*,A...) {}}
#include "ceiling.inc"
int main(int argc,char** argv){
    assert(argc==5);auto load=[](const char* p){std::ifstream f(p,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};prg=load(argv[1]);common=load(argv[2]);mainPrg=load(argv[3]);texture=load(argv[4]);
    assert(lng(prg,0x60b1818-0x6054000)==0x6062b00);
    assert(word(prg,0x6062bb0-0x6054000)==0x100&&word(prg,0x6062bb2-0x6054000)==lagi::garilBeamColor&&word(prg,0x6062bb4-0x6054000)==lagi::garilBeamSize);
    assert(word(mainPrg,0x602f55c-0x6006000)==lagi::garilBeamControl&&((word(mainPrg,0x602f55e - 0x6006000)|0x100)==lagi::garilBeamMode));
    for(unsigned i=0;i<4;++i)assert(lng(prg,0x6062ae8-0x6054000+4*i)==u32(lagi::garilBeamAngles[i]));
    assert(texture.size()==1344&&lagi::garilBeamSource*8+16*80/2<=texture.size());
    unsigned nonzero=0;for(unsigned i=0x2a0;i<0x520;++i)nonzero+=texture[i]!=0;assert(nonzero>300);
    Area parent;dragon.m8_position={0x20000,0x33333,0x500000};lagiCreateGarilCeilingBeams(&parent);
    auto* spawner=static_cast<LagiGarilCeilingSpawner*>(objects.front().get());
    assert(allocations==1&&children.size()==9&&rng==9&&spawner->row==7);
    for(unsigned i=0;i<9;++i){auto* b=static_cast<LagiGarilCeilingBeam*>(children[i]);auto row=i<8?7-i:7;auto address=0x60b1820+row*12;assert(b->position[0].asS32()==0x20000+readSaturnS32(address));assert(b->position[1].asS32()==0x64000);assert(b->position[2].asS32()==0x500000+(i==8?-0x280000:readSaturnS32(address+8)));assert(b->angle==lagi::garilBeamAngles[i&3]&&b->m4_vd1Allocation==&allocation);}
    dragon.m8_position[2]=0x480000;LagiGarilCeilingSpawner::Update(spawner);assert(children.size()==9);
    grid.m1C8_flags=0x40;dragon.m8_position[2]=0x47ffff;LagiGarilCeilingSpawner::Update(spawner);assert(bundle.task.paused&&children.size()==9);
    grid.m1C8_flags=0;LagiGarilCeilingSpawner::Update(spawner);assert(!bundle.task.paused&&spawner->row==6&&children.size()==10&&rng==10);
    for(unsigned i=0;i<7;++i){dragon.m8_position[2]=dragon.m8_position[2].asS32()-0x80001;LagiGarilCeilingSpawner::Update(spawner);}assert(spawner->row==7&&children.size()==17&&rng==17);
    auto* first=static_cast<LagiGarilCeilingBeam*>(children[0]);dragon.m8_position[2]=first->position[2].asS32()-0x200000;LagiGarilCeilingBeam::Update(first);assert(!first->task.finished);dragon.m8_position[2]=dragon.m8_position[2].asS32()-1;LagiGarilCeilingBeam::Update(first);assert(first->task.finished);
    // Controlled view: vertical beam, exact cardinal native trig table,
    // first endpoint width 3/16, second 5/8, independent X/Y scales.
    first->position={0,0,0x40000};first->angle=0;LagiGarilCeilingBeam::Draw(first);
    auto& ctx=graphicEngineStatus.m14_vdp1Context[0];const auto& cmd=mainContextVdp1[0][0];
    assert(ctx.mC==1&&ctx.m1C==1&&matrixCalls==4&&matrixDepth==0&&depthRecords==1);
    assert(cmd.m0_CMDCTRL==0x1002&&cmd.m4_CMDPMOD==0x580&&cmd.m6_CMDCOLR==0x2220&&cmd.m8_CMDSRCA==0x1854&&cmd.mA_CMDSIZE==0x250);
    assert(cmd.mC_CMDXA==-9&&cmd.mE_CMDYA==-5&&cmd.m10_CMDXB==8&&cmd.m12_CMDYB==-5);
    assert(cmd.m14_CMDXC==27&&cmd.m16_CMDYC==70&&cmd.m18_CMDXD==-28&&cmd.m1A_CMDYD==70);
    assert(packets[0].m4_bucketTypes==0x2000&&packets[0].m6_vdp1EA==&cmd);
    first->position[2]=0;LagiGarilCeilingBeam::Draw(first);assert(ctx.mC==1&&depthRecords==1);
    first->position[2]=0x40000;ctx.mC=1018;LagiGarilCeilingBeam::Draw(first);assert(ctx.mC==1018&&depthRecords==1);
    LagiGarilCeilingSpawner::Delete(spawner);LagiGarilCeilingSpawner::Delete(spawner);assert(releases==1);
    // Native near AND far clipping, inclusive edges and both endpoint orders.
    using L=lagi::GarilBeamLine;
    L line{{{0,0,0},{0x40000,0x80000,0x40000}}};assert(lagi::clipGarilBeamPlane(line,0x10000,true));assert((line[0]==lagi::GarilBeamVec{0x10000,0x20000,0x10000}));
    assert(lagi::clipGarilBeamPlane(line,0x30000,false));assert((line[1]==lagi::GarilBeamVec{0x30000,0x60000,0x30000}));
    std::swap(line[0],line[1]);assert(lagi::clipGarilBeamPlane(line,0x10000,true)&&lagi::clipGarilBeamPlane(line,0x30000,false));
    assert(!lagi::clipGarilBeamPlane(line,0x40000,true)&&!lagi::clipGarilBeamPlane(line,0,false));
    lagi::GarilBeamBounds visible{-176,175,-112,111},guard{-512,511,-512,511};
    lagi::GarilBeamQuad q{{{-600,5},{5,5},{600,5},{0,-600}}};assert(lagi::clipGarilBeamScreen(q,visible,guard));assert(q[0][0]==-512&&q[2][0]==511&&q[3][1]==-512);
    q={{{-600,5},{5,600},{600,5},{0,-600}}};assert(!lagi::clipGarilBeamScreen(q,visible,guard));
    std::puts("PASS: original asset and descriptors, nine-beam sweep, cycle/pause/retire, projected mesh packet and clip boundaries");
}
