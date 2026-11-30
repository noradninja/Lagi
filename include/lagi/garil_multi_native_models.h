#pragma once
#include "lagi/garil_multi_damage.h"
#include <array>
#include <vector>
struct s_workAreaCopy;
struct s_3dModel;
struct sVec3_FP;
struct sEnemyLifeMeterTask;

struct LagiGarilMultiModelImpact {
    std::uint16_t marker{};
    std::array<std::int32_t,3> position{};
};
// Target registration is provided by the existing shared model loader.
// These operations implement the distinct A5 060714B0/0607172C/060717E8
// model-group behavior without changing the Nanyd/Hopper damage service.
bool lagiGarilMultiRefreshTargets(std::vector<s_3dModel>& models);
void lagiGarilMultiSetDamageWeight(std::vector<s_3dModel>& models,
    unsigned modelCount,std::uint8_t weight);
bool lagiGarilMultiApplyDamage(s_workAreaCopy* owner,std::vector<s_3dModel>& models,
    lagi::GarilMultiDamageState& damage,std::uint32_t& flags,sEnemyLifeMeterTask& meter,
    sVec3_FP& world,std::array<LagiGarilMultiModelImpact,3>& impacts);
void lagiGarilMultiRetireTargets(std::vector<s_3dModel>& models,bool& retired);
