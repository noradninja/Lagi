#include "lagi/e021_actor_admission.h"
#include "lagi/native_linked_task_lookup.h"
#include <cassert>
#include <array>
#include <string>
#include <vector>
#include <fstream>
#include <iterator>
#include <cstring>
#include <cstdlib>
#include <new>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;using s32=std::int32_t;
struct s_workArea;
struct s_task{ s_task* m0_pNextTask{},*m4_pSubTask{};s_workArea* area{};bool finished{};bool isFinished(){return finished;}void markFinished(){finished=true;}s_workArea* getWorkArea(){return area;} };
struct s_workArea{ s_task task; s_task* getTask(){return &task;} static void operator delete(void* p){::operator delete(p);} };
static s_workArea root,script;static s_workArea* townDebugTask2=&root,*currentResTask=&script;
static unsigned fail{},allocations{},publications{},initializations{},creates{};
static void(*disposer)(void*){};
namespace lagi::tasks{
s_task* find_linked_work_area_task(const void* a){return findLinkedWorkArea(&root.task,a);}
void register_work_area_disposer(void*,void(*d)(void*)){assert(!disposer);disposer=d;}
}
struct s_vdp1AllocationNode{ s_vdp1AllocationNode* m_0{};unsigned m4_vdp1Memory{},m6_size{}; };
struct Alloc{ s_vdp1AllocationNode* m4_nextNode{};s_vdp1AllocationNode m8_freeHead; };
static Alloc allocator;static Alloc* vdp1AllocatorHead=&allocator;static s_vdp1AllocationNode node{nullptr,0x4000,0x4000},spare;
static std::array<u8,0x80000> vram;
static u8* dramAllocate(unsigned n){if(fail==2)return nullptr;++allocations;return static_cast<u8*>(std::malloc(n));}
static void dramFree(u8* p){assert(p&&allocations);--allocations;std::free(p);}
static s_vdp1AllocationNode* vdp1Allocate(unsigned){return fail==3?nullptr:&node;}
struct sModelHierarchy{unsigned countNumberOfBones(){return 32;}} hierarchy;
struct sStaticPoseData{} pose;
struct s_fileBundle{u8* raw;explicit s_fileBundle(u8* p):raw(p){}u8* getRawBuffer(){return raw;}void setPatchFilePointers(unsigned n){assert(n==0x4000);}sModelHierarchy* getModelHierarchy(unsigned){return fail==5?nullptr:&hierarchy;}sStaticPoseData* getStaticPose(unsigned,unsigned){return fail==6?nullptr:&pose;}};
struct s_3dModel{void(*m18_drawFunction)(s_3dModel*){};};
struct sCutsceneCommandDefaultTask:s_workArea{s_fileBundle* m0{};s_vdp1AllocationNode* m4{};s_3dModel m8;};
static sCutsceneCommandDefaultTask* child{};
template<class T>T* createSubTask(s_workArea* p){assert(p==&script&&!child);if(fail==1)return nullptr;++creates;auto* t=::new T;child=t;t->task.area=t;script.task.m4_pSubTask=&t->task;return t;}
struct sStreamingFile{struct {u8* m34_pBufferRead{};} m28;struct Entity{unsigned m0_compressionType{};s_workArea* m4_pOwner{};s_3dModel* m8_p3dModel{};};std::array<Entity,16> mC8_cutsceneEntities{};} stream;
struct Overlay{std::string m_name="TWN_E021.PRG";} overlay;static Overlay* gCurrentTownOverlay=&overlay;
static bool e021OwnsStream(sStreamingFile* s){return s==&stream;}
static u16 READ_BE_U16(const u8* p){return unsigned(p[0])*256+p[1];}
static u32 READ_BE_U32(const u8* p){return (u32(READ_BE_U16(p))<<16)|READ_BE_U16(p+2);}
static void setupCutsceneDragonSub0(sStreamingFile* s,unsigned e,unsigned type,s_workArea* owner,s_3dModel* m){assert(!s->mC8_cutsceneEntities[e].m0_compressionType);s->mC8_cutsceneEntities[e]={type,owner,m};}
static void cutsceneCommandDefaultSub0(sCutsceneCommandDefaultTask*,u32,u32){assert(false);}
static void cutsceneCommandDefaultSub1(sStreamingFile*,u8* src,u8* dst,u32 size){std::memcpy(dst,src,size);}
static u8* getVdp1Pointer(unsigned a){assert(a>=0x25c00000&&a-0x25c00000<vram.size());return vram.data()+a-0x25c00000;}
static void addToMemoryLayout(u8*,unsigned){}
namespace lagi {struct Bytes{const u8* data;unsigned size,base;};static bool e021EpkModel(Bytes b,unsigned h,unsigned,unsigned t,unsigned& bones){assert(b.data&&b.size&&h==4&&t);bones=32;return fail!=4;}}
static bool init3DModelRawData(s_workArea*,s_3dModel* m,unsigned,s_fileBundle*,u16,int,sStaticPoseData*,int,int){++initializations;if(fail==7)return false;if(fail!=8)m->m18_drawFunction=[](s_3dModel*){};return true;}
static bool lagiPublishE021StreamActor(sStreamingFile* s,unsigned e,s_workArea* owner,s_3dModel* m,const u8* raw,unsigned model,unsigned texture,unsigned units){assert(e<2&&s->mC8_cutsceneEntities[e].m4_pOwner==owner&&m->m18_drawFunction&&raw&&model==15964&&texture>=13440&&units==0x4000);++publications;return fail!=9;}
#include "factory.inc"
static void retire(){if(!child)return;assert(disposer);if(child->m0){dramFree(child->m0->getRawBuffer());delete child->m0;}script.task.m4_pSubTask=nullptr;disposer(child);child=nullptr;disposer=nullptr;assert(!allocations);}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<u8> data(std::istreambuf_iterator<char>(f),{});assert(data.size()==5850808);
    root.task.area=&root;script.task.area=&script;root.task.m4_pSubTask=&script.task;allocator.m8_freeHead.m_0=&node;allocator.m4_nextNode=&spare;
    for(unsigned p=24;p<data.size();){auto n=READ_BE_U32(data.data()+p),op=READ_BE_U32(data.data()+p+4);assert(n>=16&&n<=data.size()-p);
        if(op>=16&&op<32){stream.m28.m34_pBufferRead=data.data()+p;assert(cutsceneCommandDefault(&stream)==0);auto& e=stream.mC8_cutsceneEntities[op-16];assert(e.m4_pOwner==child&&e.m8_p3dModel==&child->m8&&!child->task.finished);assert(cutsceneCommandDefault(&stream)==-1);e={};retire();}
        p+=n;
    }
    assert(creates==17&&publications==4&&initializations==17);
    stream.m28.m34_pBufferRead=data.data()+0x2bc;
    for(fail=1;fail<=9;++fail){assert(cutsceneCommandDefault(&stream)==-1);assert(!stream.mC8_cutsceneEntities[0].m4_pOwner);if(child)assert(child->task.finished);retire();}
    fail=0;script.task.finished=true;assert(cutsceneCommandDefault(&stream)==-1&&!child);script.task.finished=false;
    allocator.m4_nextNode=nullptr;assert(cutsceneCommandDefault(&stream)==-1&&!child);allocator.m4_nextNode=&spare;
    root.task.m4_pSubTask=nullptr;assert(cutsceneCommandDefault(&stream)==-1&&!child);
}
