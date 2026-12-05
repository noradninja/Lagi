#include "lagi/garil_boss_growth_resources.h"
#include "lagi/garil_boss_growth_replacement.h"
#include "lagi/disc_image.h"

bool lagi::prepareNativeBossGrowthResources(BossGrowthResources& out,unsigned currentLevel) {
    if(currentLevel>=5 || currentLevel>=unsigned(DR_LEVEL_MAX) || out.stage()!=BossGrowthResources::Stage::Empty)return false;
    const auto next=bossGrowthNextFileLevel(currentLevel);
    const auto& source=dragonFilenameTable[currentLevel];
    const auto& replacement=dragonFilenameTable[next];
    const BossGrowthFilePlan plan{currentLevel,next,
        {source.m_base.MCB,source.m_base.CGB}, {source.m_C.MCB,source.m_C.CGB},
        {replacement.m_base.MCB,replacement.m_base.CGB}};
    BossGrowthResources staged;
    if(!staged.prepare(plan,[](const char* name,std::vector<std::uint8_t>& bytes) {
        std::uint32_t size=0;
        constexpr std::uint32_t maxResourceBytes=0x20000;
        return lagi::disc::file_size(name,size) && size && size<=maxResourceBytes &&
            lagi::disc::read_file(name,bytes) && bytes.size()==size;
    }))return false;
    // Use the same authored table keys as createDragon3DModel, not an
    // independent level-to-offset table. Reject unexpected noncontiguous
    // animation keys rather than silently validating the wrong records.
    const auto& base=gDragonMorphDataPerLevel[next].m_m8[0];
    const auto& animations=dragonAnimOffsets[next];
    if(!animations.m_data || animations.m_count!=18)return false;
    for(unsigned i=0;i<animations.m_count;++i)
        if(unsigned(animations.m_data[i])!=unsigned(animations.m_data[0])+4*i)return false;
    const BossGrowthReplacementKeys keys{base.m0_modelIndex,base.m2_shadowModelIndex,
        base.m4_poseModelIndex,animations.m_data[0],animations.m_count};
    BossGrowthReplacementInfo info;
    if(!preflightBossGrowthReplacement(staged.replacement().mcb,staged.replacement().cgb,keys,info))return false;
    out=std::move(staged);return true;
}
