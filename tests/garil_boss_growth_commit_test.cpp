#include "checked_dragon_factory_test_types.h"
#include "fileBundle.h"
#include <fstream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <limits>
#include <cstring>
#include "lagi/native_task_disposal.h"
struct s_task;
struct s_workArea{s_task* task{};s_task* getTask(){return task;}};
struct s_task{bool finished{};s_workArea* area{};s_task* parent{};s_task* m0_pNextTask{},*m4_pSubTask{};std::vector<u8> heap;bool isFinished(){return finished;}void markFinished(){finished=true;}};
static std::unordered_map<const void*,s_task*> linked;
static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks {
s_task* find_linked_work_area_task(const void* area){auto i=linked.find(area);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* area,WorkAreaDisposer dispose){assert(disposers.emplace(area,dispose).second);}
}
static s_task* attach(s_workArea* area,s_task* parent){auto* task=new s_task;task->area=area;task->parent=parent;area->task=task;linked[area]=task;if(parent){auto** slot=&parent->m4_pSubTask;while(*slot)slot=&(*slot)->m0_pNextTask;*slot=task;}return task;}
template<class T>T* createSubTaskFromFunction(s_workArea* p,std::nullptr_t){auto* state=new T;attach(state,p->getTask());return state;}
static void dispose(s_workArea* p){auto* t=p->task;assert(t->finished);if(t->parent){auto** slot=&t->parent->m4_pSubTask;while(*slot!=t)slot=&(*slot)->m0_pNextTask;*slot=t->m0_pNextTask;}linked.erase(p);auto d=disposers.at(p);disposers.erase(p);d(p);delete t;}
struct Base{u16 m0_modelIndex{},m2_shadowModelIndex{},m4_poseModelIndex{};void* m8_hotPoints{};};
struct Row{Base m_m8[7];};
static Row gDragonMorphDataPerLevel[9];
struct Offsets{const u16* m_data{};unsigned m_count{};};
static Offsets dragonAnimOffsets[9];
enum e_dragonLevel{TestLevel=0,TestMax=9};
struct AnimRow{s32 count{};void* m_data{};};
struct sDragonAnimData{AnimRow* m0{};std::array<std::vector<AnimRow>,3> m4;};
struct s_runtimeAnimData{unsigned value;};
struct s_3dModel{std::vector<int> m3C_boneMatrices; s_fileBundle* m4_pModelFile{}; std::vector<int>* m40{};};
struct Runtime{const sDragonAnimData* m0_animData{};u8 countAnims{},count0{},count1{},count2{};std::vector<int>* m4_boneMatrices{};s_runtimeAnimData* m8_runtimeAnimData{};};
struct s_dragonState:s_workArea{
    s_fileBundle* m0_pDragonModelBundle{};void* m4_vdp1Allocation{};s_workArea* m8_parentTask{};s32 mC_dragonType{};
    unsigned m14_modelIndex{},m18_shadowModelIndex{};const u16* m20_dragonAnimOffsets{};unsigned m24_dragonAnimCount{},m88{};
    int m10_cursorX{},m12_cursorY{},m1C_dragonArchetype{};
    s_3dModel m28_dragon3dModel;Runtime m78_animData;
    ~s_dragonState(){if(m0_pDragonModelBundle)assert(animations>0);}
};
static sDragonAnimData data;static s_dragonState* gDragonState{};static s_fileBundle* gDragonModel{};
static unsigned modelInits{},runtimeInits{};static bool rejectModel{},rejectHeap{};
static sDragonAnimData* getDragonDataByIndex(e_dragonLevel){return &data;}
static bool init3DModelRawData(s_dragonState*,s_3dModel* m,u32 flags,s_fileBundle* b,u16 model,sAnimationData* a,sStaticPoseData* pose,u8*,void*){
    ++modelInits;assert(flags==0x300&&b->getModelHierarchy(model)&&a->m2_numBones==pose->m0_bones.size());m->m4_pModelFile=b;m->m3C_boneMatrices.resize(a->m2_numBones);return !rejectModel;
}
static u32 countNumAnimData(Runtime* r,sDragonAnimData* d){u8* counts[]={&r->count0,&r->count1,&r->count2};unsigned sum=1;for(unsigned i=0;i<3;++i){*counts[i]=0;for(auto& a:d->m4[i]){if(a.count<0)break;++*counts[i];++sum;}}return sum;}
static void* allocateHeapForTask(s_dragonState* p,u32 bytes){if(rejectHeap)return nullptr;p->task->heap.resize(bytes);return p->task->heap.data();}
static void initRuntimeAnimData(sDragonAnimData* d,s_runtimeAnimData* p){assert(d==&data&&p);++runtimeInits;}
#include "../src/integration/lagi_checked_dragon_factory.inc"
static std::vector<u8> read(const std::string& file){std::ifstream f(file,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
constexpr unsigned DR_LEVEL_MAX=9;
struct FilePair{const char* MCB;const char* CGB;};
struct FileConfig{FilePair m_base;};
static FileConfig dragonFilenameTable[DR_LEVEL_MAX];
static std::unordered_map<std::string,std::vector<u8>> fileBytes;
static std::array<u8,0x18800> vram;
static std::vector<unsigned> invalidated;
static bool failMcb{},failCgb{};
static u32 getFileSize(const char* file){return static_cast<u32>(fileBytes.at(file).size());}
static int loadFile(const char* file,s_fileBundle** out,u32 units){
    if(failMcb)return -1;
    const auto& b=fileBytes.at(file);auto* raw=new u8[b.size()];std::copy(b.begin(),b.end(),raw);
    *out=new s_fileBundle(raw);(*out)->setPatchFilePointers(units);return 0;
}
static int loadFile(const char* file,u8* out,u32){if(failCgb)return -1;const auto& b=fileBytes.at(file);std::copy(b.begin(),b.end(),out);return 0;}
static u8* getVdp1Pointer(u32 addr){assert(addr==0x25c12000);return vram.data()+0x12000;}
static void invalidateVdp1TextureRange(u32 addr,u32 size){assert(addr==0x12000);invalidated.push_back(size);}
static void createDragon3DModel(s_workArea* parent,e_dragonLevel level){
    auto* state=createSubTaskFromFunction<s_dragonState>(parent,nullptr);state->m0_pDragonModelBundle=gDragonModel;
    state->m8_parentTask=parent;state->mC_dragonType=level;state->m28_dragon3dModel.m4_pModelFile=gDragonModel;assert(gDragonModel->getAnimation(0x114));gDragonState=state;
}
#include "../src/integration/lagi_canonical_dragon_loader.inc"
struct sBattleOverlayTask{s_workArea* m18_dragon{};};
struct Manager{unsigned m2_currentBattleOverlayId{0x11},m6_subBattleId{};} manager;
static Manager* gBattleManager=&manager;
static bool overlayLive=true;
static bool growthEngineLive(sBattleOverlayTask&){return overlayLive;}
static bool growthEngineLinked(const void* area){auto* t=lagi::tasks::find_linked_work_area_task(area);return t&&!t->isFinished();}
struct s_loadRiderWorkArea:s_workArea{s_fileBundle* m0_riderBundle{};};
static s_loadRiderWorkArea *pRider1State{},*pRider2State{};
struct s_gameStats{e_dragonLevel m1_dragonLevel{};int m1A_dragonCursorX{42},m1C_dragonCursorY{-33},mB6_dragonArchetype{2};int m10_currentHP{10},m14_currentBP{3},mB8_maxHP{700},mBA_maxBP{140};};
struct MainGameState{s_gameStats gameStats;} mainGameState;
static unsigned recalcs{},sounds{},ends{},preserved{};
static bool rejectPreserve{};
bool lagiPreserveBattleDragonTexture(const char* name,std::size_t size){
    assert(name&&fileBytes.at(name).size()==size);
    if(rejectPreserve)return false;
    ++preserved;return true;
}
void updateDragonStatsFromLevel(){++recalcs;auto& s=mainGameState.gameStats;assert(!s.m1A_dragonCursorX&&!s.m1C_dragonCursorY);s.mB6_dragonArchetype=0;s.mB8_maxHP=820;s.mBA_maxBP=150;}
void loadDragonSoundBank(e_dragonLevel){++sounds;}
struct LagiBossGrowthModelContext{
    struct Output{s_fileBundle* bundle{};s_fileBundle* get(){return bundle;}}output;
    bool bound{true};s_dragonState* dragon{};s_fileBundle* originalBundle{};std::vector<int> privatePoints;
};
void lagiEndBossGrowthModel(LagiBossGrowthModelContext*& m){assert(m&&m->dragon==gDragonState);++ends;m->dragon->m28_dragon3dModel.m4_pModelFile=m->originalBundle;m->dragon->m28_dragon3dModel.m40=nullptr;delete m;m=nullptr;}
struct LagiBossGrowthServices{bool(*commitDragon)(sBattleOverlayTask&,unsigned,const lagi::BossGrowthResources&,LagiBossGrowthModelContext*&){};};
#include "../src/integration/lagi_boss_growth_commit.inc"
int main(int argc,char** argv){
    assert(argc==2);std::string dir=std::string(argv[1])+"/";auto common=read(dir+"COMMON.DAT");
    s_workArea parent;auto* parentTask=attach(&parent,nullptr);s_workArea battleDragon;auto* battleTask=attach(&battleDragon,parentTask);sBattleOverlayTask overlay{&battleDragon};
    int payload=0;AnimRow root{0,&payload};data.m0=&root;data.m4[0]={{0,&payload},{-1,nullptr}};
    std::array<std::array<u16,18>,6> keys{};std::array<std::string,6> modelsNames,texturesNames;
    for(unsigned level=0;level<=5;++level){
        const auto row=0x65e8+92*level+8;auto& base=gDragonMorphDataPerLevel[level].m_m8[0];
        base={READ_BE_U16(common.data()+row),READ_BE_U16(common.data()+row+2),READ_BE_U16(common.data()+row+4),nullptr};
        for(unsigned i=0;i<18;++i)keys[level][i]=u16(base.m4_poseModelIndex+8+4*i);
        dragonAnimOffsets[level]={keys[level].data(),18};
        modelsNames[level]="DRAGON"+std::to_string(level)+".MCB";texturesNames[level]="DRAGON"+std::to_string(level)+".CGB";
        fileBytes[modelsNames[level]]=read(dir+modelsNames[level]);fileBytes[texturesNames[level]]=read(dir+texturesNames[level]);
        dragonFilenameTable[level]={{modelsNames[level].c_str(),texturesNames[level].c_str()}};
    }
    LagiBossGrowthServices services;lagiBindBossGrowthReplacementServices(services);assert(services.commitDragon);
    for(unsigned current=0;current<5;++current){
        const unsigned next=current+1;
        auto* source=lagiCreateCheckedCanonicalDragon(&parent,current,{fileBytes.at(modelsNames[current]),fileBytes.at(texturesNames[current])});
        assert(source);gDragonState=source;gDragonModel=source->m0_pDragonModelBundle;
        auto* oldBundle=gDragonModel;auto* model=new LagiBossGrowthModelContext;model->dragon=source;model->originalBundle=oldBundle;
        auto temp=fileBytes.at(modelsNames[current]);s_fileBundle output(temp.data());model->output.bundle=&output;
        source->m28_dragon3dModel.m4_pModelFile=&output;source->m28_dragon3dModel.m40=&model->privatePoints;
        mainGameState.gameStats={};mainGameState.gameStats.m1_dragonLevel=static_cast<e_dragonLevel>(current);
        const auto beforeStats=mainGameState.gameStats;vram.fill(0xa5);auto beforeVram=vram;
        lagi::BossGrowthResources resources;lagi::BossGrowthFilePlan plan{current,next,{modelsNames[current].c_str(),texturesNames[current].c_str()},{nullptr,nullptr},{modelsNames[next].c_str(),texturesNames[next].c_str()}};
        assert(resources.prepare(plan,[](const char* n,auto& b){b=fileBytes.at(n);return true;}));
        assert(!resources.sourceReady()&&resources.sourceReady()&&resources.beginReplacement()&&!resources.replacementReady()&&resources.replacementReady());
        auto originalEnds=ends,originalRecalcs=recalcs,originalSounds=sounds,originalPreserved=preserved;
        auto unchanged=[&]{auto& s=mainGameState.gameStats;assert(s.m1_dragonLevel==beforeStats.m1_dragonLevel&&s.m1A_dragonCursorX==42&&s.m1C_dragonCursorY==-33&&s.m10_currentHP==10&&s.m14_currentBP==3);assert(gDragonState==source&&gDragonModel==oldBundle&&model&&!source->getTask()->isFinished()&&vram==beforeVram&&ends==originalEnds&&recalcs==originalRecalcs&&sounds==originalSounds&&preserved==originalPreserved);};
        overlayLive=false;assert(!services.commitDragon(overlay,next,resources,model));overlayLive=true;unchanged();
        assert(!services.commitDragon(overlay,current,resources,model));unchanged();
        s_workArea menu;auto* menuTask=attach(&menu,nullptr);assert(lagiBeginDragonMenuBorrow(&menu));assert(!services.commitDragon(overlay,next,resources,model));unchanged();lagiEndDragonMenuBorrow(&menu);linked.erase(&menu);delete menuTask;
        s_loadRiderWorkArea rider;auto* riderTask=attach(&rider,nullptr);rider.m0_riderBundle=oldBundle;pRider1State=&rider;riderTask->markFinished();assert(!services.commitDragon(overlay,next,resources,model));unchanged();pRider1State=nullptr;linked.erase(&rider);delete riderTask;
        for(unsigned failure=0;failure<2;++failure){
            rejectModel=failure==0;rejectHeap=failure==1;auto calls=invalidated.size();assert(!services.commitDragon(overlay,next,resources,model));unchanged();assert(invalidated.size()==calls+2&&invalidated.back()==resources.replacement().cgb.size());
            s_workArea* cancelled=nullptr;for(const auto& d:disposers)if(d.first!=source){cancelled=static_cast<s_workArea*>(d.first);break;}
            assert(cancelled&&cancelled->getTask()->isFinished());dispose(cancelled);assert(canonicalOwners.size()==1);
        }
        rejectModel=rejectHeap=false;rejectPreserve=true;
        assert(!services.commitDragon(overlay,next,resources,model));unchanged();rejectPreserve=false;
        s_workArea* rejected=nullptr;for(const auto& d:disposers)if(d.first!=source){rejected=static_cast<s_workArea*>(d.first);break;}
        assert(rejected&&rejected->getTask()->isFinished());dispose(rejected);
        assert(services.commitDragon(overlay,next,resources,model));auto* candidate=gDragonState;
        assert(candidate!=source&&gDragonModel==candidate->m0_pDragonModelBundle&&lagiCanonicalDragonOwns(candidate)&&source->getTask()->isFinished()&&!model);
        assert(candidate->mC_dragonType==s32(next)&&candidate->m88==1&&!candidate->m10_cursorX&&!candidate->m12_cursorY&&!candidate->m1C_dragonArchetype);
        assert(mainGameState.gameStats.m10_currentHP==820&&mainGameState.gameStats.m14_currentBP==150&&unsigned(mainGameState.gameStats.m1_dragonLevel)==next);
        assert(ends==originalEnds+1&&recalcs==originalRecalcs+1&&sounds==originalSounds+1&&preserved==originalPreserved+1);
        auto expected=beforeVram;const auto& cgb=resources.replacement().cgb;std::copy(cgb.begin(),cgb.end(),expected.begin()+0x12000);assert(vram==expected);
        assert(!services.commitDragon(overlay,next,resources,model));dispose(source);assert(gDragonState==candidate&&gDragonModel==candidate->m0_pDragonModelBundle);
        candidate->getTask()->markFinished();dispose(candidate);assert(!gDragonState&&!gDragonModel&&canonicalOwners.empty()&&!animations&&!models&&!poses&&!nodes);
    }
    assert(ends==5&&sounds==5&&recalcs==5&&preserved==5);linked.clear();delete battleTask;delete parentTask;
}
