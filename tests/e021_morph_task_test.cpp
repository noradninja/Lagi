#include "lagi/e021_morph.h"
#include "lagi/native_e021_stream_actor.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
#include <unordered_map>
#include <memory>
using u8=std::uint8_t;using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct s_task{bool finished{};s_task* m4_pSubTask{},*m0_pNextTask{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task task;s_task* getTask(){return &task;}};
template<class T>struct s_workAreaTemplate:s_workArea{struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};};
static std::unordered_map<const void*,s_task*> linked;
static std::unordered_map<void*,void(*)(void*)> disposers;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}void register_work_area_disposer(void* p,void(*d)(void*)){assert(disposers.emplace(p,d).second);}}
template<class T>T* createSubTask(s_workArea* p){auto* t=new T;linked[t]=&t->task;auto** link=&p->task.m4_pSubTask;while(*link)link=&(*link)->m0_pNextTask;*link=&t->task;return t;}
struct FP{s32 v{};s32 asS32()const{return v;}FP& operator=(s32 n){v=n;return *this;}};
using sVec3_FP=std::array<FP,3>;
struct Pose{sVec3_FP m0_translation,mC_rotation;};
struct Bundle{std::vector<u8> bytes;u8* getRawBuffer(){return bytes.data();}};
struct s_3dModel{s_workArea* m0_pOwnerTask{};unsigned m12_numBones=32,mC_modelIndexOffset=4;std::vector<Pose> m2C_poseData=std::vector<Pose>(32);Bundle* m4_pModelFile{};};
struct sStreamingFile{struct Entry{unsigned m0_compressionType{};s_workArea* m4_pOwner{};s_3dModel* m8_p3dModel{};};std::array<Entry,16> mC8_cutsceneEntities;};
struct Cutscene:s_workArea{sStreamingFile* m0{};};static Cutscene stream;static sStreamingFile data;static Cutscene* gCutsceneTask=&stream;
struct sTownOverlay{std::string m_name="TWN_E021.PRG";u8* m_data{};std::size_t m_dataSize{};u32 m_base=0x06054000;};static sTownOverlay overlay;static sTownOverlay* gCurrentTownOverlay=&overlay;
struct npcFileDeleter:s_workArea{int m8=-1,mA=-1;Bundle* m0_fileBundle{};void* m4_vd1Allocation{};};static npcFileDeleter resource;
struct FileEntry{std::string mFileName;unsigned m4_fileSize{};npcFileDeleter* mC_fileBundle{};};static std::array<FileEntry,5> dramAllocatorEnd;
struct NPCProxy{s_workArea* workArea{};void* pNPC{};};static struct{std::array<NPCProxy,16> m70_npcPointerArray;}npcData0;
static bool e021Linked(const void* p){auto* t=lagi::tasks::find_linked_work_area_task(p);return t&&!t->finished;}
static bool e021SceneLive(s_workArea* p,sTownOverlay* o){return e021Linked(p)&&o==gCurrentTownOverlay&&o->m_name=="TWN_E021.PRG";}
static unsigned half=3450;static bool done{};static s32 townIsCutsceneDone(){return done;}static s32 townGetCutsceneHalfPosition(){return half;}
static unsigned sounds{},logs{},draws{},retires{},allocated{};static int depth{};static bool scope{};
static int playSystemSoundEffect(s32 n){assert(n==11);++sounds;return 0;}
namespace lagi::platform::logging{void writef(const char*,...){++logs;}}
struct sProcessed3dModel{
    FP m0_radius;std::vector<std::array<s16,3>> m8_vertices;
    struct Extra{std::array<s16,3> m0_normals;};struct Quad{std::vector<Extra> m14_extraData;unsigned color,src;};
    std::vector<Quad> mC_Quads;bool m_vertexBuffersDirty{};unsigned patches{};
    sProcessed3dModel(u8* raw,unsigned off){++allocated;lagi::E021Bytes b{raw,15964,0};m0_radius=lagi::e021MorphSigned(b.longword(off));const auto v=b.longword(off+8);m8_vertices.resize(b.longword(off+4));for(unsigned i=0;i<m8_vertices.size();++i)for(unsigned j=0;j<3;++j)m8_vertices[i][j]=lagi::e021MorphWord(b.word(v+i*6+j*2));
        for(unsigned q=off+12;b.word(q)|b.word(q+2)|b.word(q+4)|b.word(q+6);q+=44){auto& x=mC_Quads.emplace_back();x.color=b.word(q+14);x.src=b.word(q+16);x.m14_extraData.resize(4);for(unsigned i=0;i<4;++i)for(unsigned j=0;j<3;++j)x.m14_extraData[i].m0_normals[j]=lagi::e021MorphWord(b.word(q+20+i*6+j*2));}}
    ~sProcessed3dModel(){--allocated;}
    void patchFilePointers(unsigned units){assert(!patches++);for(auto& q:mC_Quads){q.color+=units;q.src+=units;}}
};
namespace lagi::azel_bridge{void retire_native_model(sProcessed3dModel* p){assert(p);++retires;}void begin_view_relative_submission_scope(){assert(!scope);scope=true;}void end_view_relative_submission_scope(){assert(scope&&!depth);scope=false;}}
static std::vector<std::array<s32,3>> translations,rotations;
void pushCurrentMatrix(){assert(scope);++depth;}void popMatrix(){assert(depth>0);--depth;}
void translateCurrentMatrix(const sVec3_FP* v){assert(depth>0);translations.push_back({(*v)[0].v,(*v)[1].v,(*v)[2].v});}
void rotateCurrentMatrixZYX(const sVec3_FP* v){rotations.push_back({(*v)[0].v,(*v)[1].v,(*v)[2].v});}
void addObjectToDrawList(sProcessed3dModel* p){assert(depth>0&&p->patches==1);++draws;}
struct sKernelScriptFunctions{struct Named{s32(*func)(s32);const char* name;};std::map<u32,Named> m_oneArg;};
#include "../src/integration/lagi_e021_stream_actor.inc"
#include "../src/integration/lagi_e021_morph_task.inc"
static std::vector<u8> read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static void retire(s_workArea* actor,E021MorphTask* child){child->task.markFinished();E021MorphTask::Delete(child);auto d=disposers.at(child);disposers.erase(child);linked.erase(child);actor->task.m4_pSubTask=nullptr;d(child);}
int main(int argc,char** argv){
    assert(argc==4);auto prg=read(argv[1]),epk=read(argv[3]);Bundle templates{read(argv[2])};overlay.m_data=prg.data();overlay.m_dataSize=prg.size();stream.m0=&data;linked[&stream]=&stream.task;linked[&resource]=&resource.task;resource.m0_fileBundle=&templates;dramAllocatorEnd[4]={"DRAGONM1.MCB",101388,&resource};
    sKernelScriptFunctions functions;lagiBindE021MorphScriptFunctions(functions);auto start=functions.m_oneArg.at(0x06059258).func;
    constexpr unsigned offsets[]={0x2bc,0x2323bc,0x3557d8,0x4182f8};lagi::E021Bytes e{epk.data(),epk.size(),0};
    int sceneOwner;
    for(unsigned i=0;i<4;++i){
        auto token=lagi::e021NativePlayback.begin(&sceneOwner);assert(token.owner);
        unsigned off=offsets[i],split=e.longword(off+8),size=e.longword(off);Bundle actorBytes{{epk.begin()+off+16,epk.begin()+off+split}};const auto original=actorBytes.bytes;
        s_workArea owner;s_3dModel model;model.m0_pOwnerTask=&owner;model.m4_pModelFile=&actorBytes;linked[&owner]=&owner.task;data.mC8_cutsceneEntities[i%2]={1,&owner,&model};
        assert(lagiPublishE021StreamActor(&data,i%2,&owner,&model,actorBytes.bytes.data(),actorBytes.bytes.size(),size-split,0x4000));
        unsigned addr=0x06060d40+24*i;
        lagi::E021MorphDescriptor desc;assert(lagi::decodeE021MorphDescriptor({prg.data(),prg.size(),overlay.m_base},addr,desc));half=i==3?730:desc.threshold+1;
        assert(start(addr+1)==-1&&!allocated);assert(start(addr)==0);auto* child=static_cast<E021MorphTask*>(npcData0.m70_npcPointerArray[8].workArea);assert(child&&allocated==32&&lagiE021StreamDrawClaimed(&owner)&&start(addr)==-1);
        for(unsigned j=0;j<32;++j)for(unsigned k=0;k<3;++k){model.m2C_poseData[j].m0_translation[k]=s32(1000+j*10+k);model.m2C_poseData[j].mC_rotation[k]=s32(2000+j*10+k);}
        auto draw=[&]{draws=0;translations.clear();rotations.clear();E021MorphTask::Draw(child);assert(draws==32&&translations.size()==32&&rotations.size()==32&&!scope&&!depth);for(unsigned n=0;n<32;++n)for(unsigned k=0;k<3;++k){assert(rotations[n][k]==model.m2C_poseData[n].mC_rotation[k].v);assert(translations[n][k]==(n?child->translation[n][k]:model.m2C_poseData[0].m0_translation[k].v));}};
        draw();E021MorphTask::Update(child);--half;E021MorphTask::Update(child);assert(child->clock.phase==(i==3?0:1));
        if(i!=3){for(unsigned j=0;j<=unsigned(desc.duration/65536);++j){--half;E021MorphTask::Update(child);assert(!child->task.finished);}
            assert(child->clock.phase==2);lagi::E021MorphFrame expected;assert(lagi::blendE021Morph(child->source(),size-split,child->targets(),desc,65536,expected));assert(child->translation==expected.localTranslation);
            lagi::E021Bytes result{expected.mesh.data(),expected.mesh.size(),0};for(unsigned n=0;n<32;++n){auto& m=*child->meshes[n];const auto& l=child->layout.meshes[n];assert(m.m0_radius.asS32()==lagi::e021MorphSigned(result.longword(l.radius)));for(unsigned v=0;v<l.vertexCount;++v)for(unsigned k=0;k<3;++k)assert(m.m8_vertices[v][k]==lagi::e021MorphWord(result.word(l.vertexOffset+v*6+k*2)));for(unsigned q=0;q<l.quads.size();++q){assert(m.mC_Quads[q].src==0x4000+result.word(l.quads[q]+16)&&m.mC_Quads[q].color==0x4000+result.word(l.quads[q]+14));for(unsigned v=0;v<4;++v)for(unsigned k=0;k<3;++k)assert(m.mC_Quads[q].m14_extraData[v].m0_normals[k]==lagi::e021MorphWord(result.word(l.quads[q]+20+v*6+k*2)));}}
        }
        draw();assert(actorBytes.bytes==original&&!logs&&!lagi::e021NativePlayback.hasChildFault(token));
        assert(child->token.generation==token.generation);
        if(i==3){half+=2;E021MorphTask::Update(child);assert(child->task.finished&&logs==1&&lagi::e021NativePlayback.hasChildFault(token));}
        owner.task.finished=true;E021MorphTask::Update(child);assert(child->task.finished&&!lagiE021StreamDrawClaimed(&owner));retire(&owner,child);lagiForgetE021StreamActor(&owner);linked.erase(&owner);assert(!allocated&&!npcData0.m70_npcPointerArray[8].workArea);
        if(i!=3){assert(!lagi::e021NativePlayback.hasChildFault(token));assert(lagi::e021NativePlayback.cancel(token));}
        assert(lagi::e021NativePlayback.retire(token));
    }
    assert(disposers.empty()&&retires>=128);
}
