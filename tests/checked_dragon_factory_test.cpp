#include "checked_dragon_factory_test_types.h"
#include "fileBundle.h"
#include <fstream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <limits>
#include "lagi/native_task_disposal.h"
struct s_task;
struct s_workArea{s_task* task{};s_task* getTask(){return task;}};
struct s_task{bool finished{};s_workArea* area{};s_task* parent{};std::vector<u8> heap;bool isFinished(){return finished;}void markFinished(){finished=true;}};
static std::unordered_map<const void*,s_task*> linked;
static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks {
s_task* find_linked_work_area_task(const void* area){auto i=linked.find(area);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* area,WorkAreaDisposer dispose){assert(disposers.emplace(area,dispose).second);}
}
static s_task* attach(s_workArea* area,s_task* parent){auto* task=new s_task;task->area=area;task->parent=parent;area->task=task;linked[area]=task;return task;}
template<class T>T* createSubTaskFromFunction(s_workArea* p,std::nullptr_t){auto* state=new T;attach(state,p->getTask());return state;}
static void dispose(s_workArea* p){auto* t=p->task;assert(t->finished);linked.erase(p);auto d=disposers.at(p);disposers.erase(p);d(p);delete t;}
struct Base{u16 m0_modelIndex{},m2_shadowModelIndex{},m4_poseModelIndex{};void* m8_hotPoints{};};
struct Row{Base m_m8[7];};
static Row gDragonMorphDataPerLevel[9];
struct Offsets{const u16* m_data{};unsigned m_count{};};
static Offsets dragonAnimOffsets[9];
enum e_dragonLevel{TestLevel=0};
struct AnimRow{s32 count{};void* m_data{};};
struct sDragonAnimData{AnimRow* m0{};std::array<std::vector<AnimRow>,3> m4;};
struct s_runtimeAnimData{unsigned value;};
struct s_3dModel{std::vector<int> m3C_boneMatrices;};
struct Runtime{const sDragonAnimData* m0_animData{};u8 countAnims{},count0{},count1{},count2{};std::vector<int>* m4_boneMatrices{};s_runtimeAnimData* m8_runtimeAnimData{};};
struct s_dragonState:s_workArea{
    s_fileBundle* m0_pDragonModelBundle{};void* m4_vdp1Allocation{};s_workArea* m8_parentTask{};s32 mC_dragonType{};
    unsigned m14_modelIndex{},m18_shadowModelIndex{};const u16* m20_dragonAnimOffsets{};unsigned m24_dragonAnimCount{},m88{};
    s_3dModel m28_dragon3dModel;Runtime m78_animData;
    ~s_dragonState(){if(m0_pDragonModelBundle)assert(animations>0);}
};
static sDragonAnimData data;static s_dragonState* gDragonState{};static s_fileBundle* gDragonModel{};
static unsigned modelInits{},runtimeInits{};static bool rejectModel{},rejectHeap{};
static sDragonAnimData* getDragonDataByIndex(e_dragonLevel){return &data;}
static bool init3DModelRawData(s_dragonState*,s_3dModel* m,u32 flags,s_fileBundle* b,u16 model,sAnimationData* a,sStaticPoseData* pose,u8*,void*){
    ++modelInits;assert(flags==0x300&&b->getModelHierarchy(model)&&a->m2_numBones==pose->m0_bones.size());m->m3C_boneMatrices.resize(a->m2_numBones);return !rejectModel;
}
static u32 countNumAnimData(Runtime* r,sDragonAnimData* d){u8* counts[]={&r->count0,&r->count1,&r->count2};unsigned sum=1;for(unsigned i=0;i<3;++i){*counts[i]=0;for(auto& a:d->m4[i]){if(a.count<0)break;++*counts[i];++sum;}}return sum;}
static void* allocateHeapForTask(s_dragonState* p,u32 bytes){if(rejectHeap)return nullptr;p->task->heap.resize(bytes);return p->task->heap.data();}
static void initRuntimeAnimData(sDragonAnimData* d,s_runtimeAnimData* p){assert(d==&data&&p);++runtimeInits;}
#include "../src/integration/lagi_checked_dragon_factory.inc"
static std::vector<u8> read(const std::string& file){std::ifstream f(file,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==2);std::string dir=std::string(argv[1])+"/";auto common=read(dir+"COMMON.DAT");
    s_workArea parent;auto* parentTask=attach(&parent,nullptr);s_dragonState old;gDragonState=&old;
    auto dummy=read(dir+"DRAGON1.MCB");s_fileBundle oldBundle(dummy.data());gDragonModel=&oldBundle;
    int payload=0;AnimRow root{0,&payload};data.m0=&root;data.m4[0]={{0,&payload},{-1,nullptr}};
    for(unsigned level=1;level<=5;++level){
        auto row=0x65e8+92*level+8;auto& base=gDragonMorphDataPerLevel[level].m_m8[0];
        base={READ_BE_U16(common.data()+row),READ_BE_U16(common.data()+row+2),READ_BE_U16(common.data()+row+4),nullptr};
        std::array<u16,18> keys{};for(unsigned i=0;i<18;++i)keys[i]=u16(base.m4_poseModelIndex+8+4*i);dragonAnimOffsets[level]={keys.data(),18};
        lagi::BossGrowthResourcePair pair{read(dir+"DRAGON"+std::to_string(level)+".MCB"),read(dir+"DRAGON"+std::to_string(level)+".CGB")};
        auto verifyOld=[&]{assert(gDragonState==&old&&gDragonModel==&oldBundle);};
        auto noCandidate=[&]{assert(linked.size()==1&&disposers.empty()&&!models&&!nodes&&!poses&&!animations);verifyOld();};
        assert(!lagiCreateCheckedCanonicalDragon(nullptr,level,pair));parentTask->markFinished();assert(!lagiCreateCheckedCanonicalDragon(&parent,level,pair));parentTask->finished=false;
        auto bad=pair;bad.cgb.pop_back();assert(!lagiCreateCheckedCanonicalDragon(&parent,level,bad));noCandidate();
        data.m4[1]={{1,&payload}};assert(!lagiCreateCheckedCanonicalDragon(&parent,level,pair));data.m4[1].clear();noCandidate();
        auto* candidate=lagiCreateCheckedCanonicalDragon(&parent,level,pair);assert(candidate&&candidate->mC_dragonType==s32(level)&&candidate->m8_parentTask==&parent);
        assert(candidate->m78_animData.countAnims==2&&candidate->m78_animData.m4_boneMatrices==&candidate->m28_dragon3dModel.m3C_boneMatrices);
        assert(animations==18&&poses==1&&nodes>0&&candidate->m0_pDragonModelBundle!=&oldBundle);verifyOld();
        candidate->getTask()->markFinished();dispose(candidate);noCandidate();
        for(unsigned failure=0;failure<2;++failure){
            rejectModel=failure==0;rejectHeap=failure==1;const auto before=runtimeInits;
            assert(!lagiCreateCheckedCanonicalDragon(&parent,level,pair));verifyOld();
            assert(runtimeInits==before&&disposers.size()==1&&animations==18&&nodes>0);
            auto* cancelled=static_cast<s_workArea*>(disposers.begin()->first);assert(cancelled->task->finished);
            dispose(cancelled);noCandidate();
        }
        rejectModel=rejectHeap=false;
    }
    assert(modelInits==15&&runtimeInits==5);linked.clear();delete parentTask;
}
