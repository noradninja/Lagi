#include "lagi/garil_boss_growth_resources.h"
#include "lagi/disc_image.h"

bool lagi::prepareNativeBossGrowthResources(BossGrowthResources& out,unsigned currentLevel) {
    if(currentLevel>=unsigned(DR_LEVEL_MAX))return false;
    const auto next=bossGrowthNextFileLevel(currentLevel);
    const auto& source=dragonFilenameTable[currentLevel];
    const auto& replacement=dragonFilenameTable[next];
    const BossGrowthFilePlan plan{currentLevel,next,
        {source.m_base.MCB,source.m_base.CGB}, {source.m_C.MCB,source.m_C.CGB},
        {replacement.m_base.MCB,replacement.m_base.CGB}};
    return out.prepare(plan,[](const char* name,std::vector<std::uint8_t>& bytes) {
        std::uint32_t size=0;
        // Bound raw staging, not the eventual VDP1 allocation. The latter
        // must be validated separately before publishing any live model.
        constexpr std::uint32_t maxResourceBytes=0x20000;
        return lagi::disc::file_size(name,size) && size && size<=maxResourceBytes &&
            lagi::disc::read_file(name,bytes) && bytes.size()==size;
    });
}
