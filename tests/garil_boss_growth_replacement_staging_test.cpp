// Controlled file/table services, executing the actual native staging adapter.
#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>
constexpr unsigned DR_LEVEL_MAX=9;
struct Pair{const char* MCB{};const char* CGB{};};
struct Config{Pair m_base,m_C;};
static Config dragonFilenameTable[DR_LEVEL_MAX];
struct Base{unsigned m0_modelIndex{},m2_shadowModelIndex{},m4_poseModelIndex{};};
struct Row{Base m_m8[7];};
static Row gDragonMorphDataPerLevel[DR_LEVEL_MAX];
struct Anim{const std::uint16_t* m_data{};unsigned m_count{};};
static Anim dragonAnimOffsets[DR_LEVEL_MAX];
using Bytes=std::vector<std::uint8_t>;
static std::unordered_map<std::string,Bytes> discBytes;
namespace lagi::disc{
bool file_size(const char* name,std::uint32_t& size){auto i=discBytes.find(name);if(i==discBytes.end())return false;size=static_cast<std::uint32_t>(i->second.size());return true;}
bool read_file(const char* name,Bytes& out){auto i=discBytes.find(name);if(i==discBytes.end())return false;out=i->second;return true;}
}
#include "../src/integration/lagi_boss_growth_resources.inc"
static Bytes read(const std::string& name){std::ifstream f(name,std::ios::binary);return Bytes(std::istreambuf_iterator<char>(f),{});}
int main(int argc,char** argv){
    assert(argc==2);const std::string dir=std::string(argv[1])+"/";
    const auto common=read(dir+"COMMON.DAT");
    auto word=[&](unsigned o){return unsigned(common.at(o))*256+common.at(o+1);};
    std::array<std::array<std::string,4>,6> names;
    std::array<std::array<std::uint16_t,18>,6> keys{};
    for(unsigned l=0;l<6;++l){
        names[l]={"DRAGON"+std::to_string(l)+".MCB","DRAGON"+std::to_string(l)+".CGB","DRAGONC"+std::to_string(l)+".MCB","DRAGONC"+std::to_string(l)+".CGB"};
        for(unsigned i=0;i<(l<5?4u:2u);++i){auto bytes=read(dir+names[l][i]);assert(!bytes.empty());discBytes.emplace(names[l][i],std::move(bytes));}
        dragonFilenameTable[l]={{names[l][0].c_str(),names[l][1].c_str()},{names[l][2].c_str(),names[l][3].c_str()}};
        const unsigned row=0x65e8+92*l+8;
        gDragonMorphDataPerLevel[l].m_m8[0]={word(row),word(row+2),word(row+4)};
        for(unsigned i=0;i<18;++i)keys[l][i]=std::uint16_t(word(row+4)+8+4*i);
        dragonAnimOffsets[l]={keys[l].data(),18};
    }
    using R=lagi::BossGrowthResources;
    for(unsigned current=0;current<5;++current){
        R out;assert(lagi::prepareNativeBossGrowthResources(out,current));
        assert(out.stage()==R::Stage::Prepared && out.nextFileLevel()==current+1);
        assert(out.replacement().mcb==discBytes.at(names[current+1][0]));
        assert(!lagi::prepareNativeBossGrowthResources(out,current));assert(out.stage()==R::Stage::Prepared);
        auto& model=discBytes.at(names[current+1][0]);auto original=model;model[4]=0xff;
        R bad;assert(!lagi::prepareNativeBossGrowthResources(bad,current));assert(bad.stage()==R::Stage::Empty);model=std::move(original);
        ++keys[current+1][17];assert(!lagi::prepareNativeBossGrowthResources(bad,current));assert(bad.stage()==R::Stage::Empty);--keys[current+1][17];
        auto& texture=discBytes.at(names[current+1][1]);auto last=texture.back();texture.pop_back();
        assert(!lagi::prepareNativeBossGrowthResources(bad,current));assert(bad.stage()==R::Stage::Empty);texture.push_back(last);
        assert(lagi::prepareNativeBossGrowthResources(bad,current));
    }
    R out;for(unsigned l=5;l<10;++l)assert(!lagi::prepareNativeBossGrowthResources(out,l));
}
