#include <array>
#include <cstdint>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
#include <unordered_map>
#include "lagi/e022_packet_view.h"
using u8=std::uint8_t;using s32=std::int32_t;
struct Task{Task* m4_pSubTask{},*m0_pNextTask{};bool finished{};bool isFinished(){return finished;}};
struct Area{Task task;};struct Model{unsigned m12_numBones{};std::vector<int> m2C_poseData;};
struct Dragon:Area{Model m28_dragon3dModel;};struct sCutsceneCommandDefaultTask:Area{Model m8;};
struct sStreamingFile{u8* m0_buffer{};unsigned m4_bufferSize=0x20000;struct{int m0=4,m14{},m1C{};unsigned m88{},m84_frameIndex{},m24_currentPositionInFile{},m28{};u8* m3C{},*m38{},*m34_pBufferRead{};}m28;struct{unsigned m18_fileSize=3500208;}m198;struct Slot{unsigned m0_compressionType{};Area* m4_pOwner{};Model* m8_p3dModel{};};std::array<Slot,16> mC8_cutsceneEntities;};
static Dragon dragon;static Dragon* gDragonState=&dragon;static Area resource,dragonActor;static Area* currentResTask=&resource;static std::array<sCutsceneCommandDefaultTask,3> actors;static struct{struct{Area* workArea{};}m70_npcPointerArray[16];}npcData0;
static std::unordered_map<const void*,Task*> linked;
namespace lagi::tasks{Task* find_linked_work_area_task(const void* a){auto it=linked.find(a);return it==linked.end()?nullptr:it->second;}}
static unsigned cameras{},poses{},texts{},clears{},starts{};static std::array<unsigned,4> counts{};
static void cutsceneCommand0Sub0(sStreamingFile*){++starts;}static void cutsceneCommand0Sub1(sStreamingFile*){}
static void cutsceneCommand0Sub2_updateCamera(u8*){++cameras;}
static void cutsceneCommand0Sub3_updateAnimation(sStreamingFile*,unsigned slot,u8*){++poses;++counts.at(slot);}
static void setupVDP2StringRendering(int,int,int,int){}
static void VDP2DrawString(char* s){assert(std::strlen(s)<=44);++texts;}
static void clearVdp2TextArea(){++clears;}
#include "../src/integration/lagi_e022_frame_decode.inc"
static void attach(Area* a){linked[a]=&a->task;a->task.m0_pNextTask=resource.task.m4_pSubTask;resource.task.m4_pSubTask=&a->task;}
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<u8> data{std::istreambuf_iterator<char>(f),{}};std::vector<u8> ring(0x20000);sStreamingFile s;s.m0_buffer=ring.data();s.m28.m3C=ring.data()+24;s.m28.m38=ring.data()+0x1e800;
    linked[&resource]=&resource.task;linked[&dragon]=&dragon.task;attach(&dragonActor);npcData0.m70_npcPointerArray[8].workArea=&dragonActor;dragon.m28_dragon3dModel={32,std::vector<int>(32)};s.mC8_cutsceneEntities[0]={3,&dragonActor,&dragon.m28_dragon3dModel};
    for(unsigned i=0;i<3;++i){attach(&actors[i]);auto n=i==2?1:17;actors[i].m8={unsigned(n),std::vector<int>(n)};s.mC8_cutsceneEntities[i+1]={1,&actors[i],&actors[i].m8};assert(lagi::e022Actors.publish(&s,i+1,&actors[i],&actors[i].m8));}
    for(std::size_t p=24;p<data.size();){lagi::E022PacketView h{data.data(),data.size(),p,16};auto n=h.u32(0);assert(n>=16&&n<=data.size()-p);if(h.u32(4)==0){
        auto cap=std::size_t(s.m28.m38-s.m28.m3C);auto cur=cap-7;for(unsigned i=0;i<n;++i)s.m28.m3C[(cur+i)%cap]=data[p+i];s.m28.m34_pBufferRead=s.m28.m3C+cur;s.m28.m28=p;s.m28.m24_currentPositionInFile=p+n;s.m28.m84_frameIndex=s.m28.m88;
        assert(e022DecodeNativeFrame(&s)==0);assert(e022DecodeNativeFrame(&s)==-1&&s.m28.m0==4);
    }p+=n;}
    assert(cameras==1944&&poses==7776&&starts==1&&texts==16&&clears==16&&s.m28.m88==3888);for(auto n:counts)assert(n==1944);
    s.m28.m88=0;s.m28.m84_frameIndex=0;s.m28.m28=85648;s.m28.m24_currentPositionInFile=85648+872;
    auto cap=std::size_t(s.m28.m38-s.m28.m3C);auto cur=cap-7;for(unsigned i=0;i<872;++i)s.m28.m3C[(cur+i)%cap]=data[85648+i];s.m28.m34_pBufferRead=s.m28.m3C+cur;
    actors[0].m8.m2C_poseData.clear();assert(e022DecodeNativeFrame(&s)==-1&&s.m28.m0==-1&&cameras==1944&&s.m28.m88==0);
    assert(!lagi::e022Actors.empty());assert(!lagi::e022Actors.publish(&s,1,&dragonActor,&dragon.m28_dragon3dModel));
    assert(!lagi::e022Actors.owns(&s,1,&actors[1],&actors[0].m8));
    for(auto& a:actors){assert(lagi::e022Actors.forget(&a));}assert(lagi::e022Actors.empty());
    std::cout<<"E022 native frame dispatch fixture: PASS\n";
}
