#pragma once
#include "lagi/e022_startup_preflight.h"
#include "lagi/e022_background.h"
#include "lagi/e022_grid_preflight.h"
#include "lagi/e022_script_contract.h"
#include "lagi/e022_epk_preflight.h"
namespace lagi {
struct E022MountedAdmission {
    E022StartupPlan startup;
    E022GridSummary grid;
    E022EpkSummary stream;
};
}
// Read-only preflight; no tasks or global scene state are published.
bool lagiPreflightE022MountedScene(lagi::E022MountedAdmission&,std::vector<std::uint8_t>* validatedPrg=nullptr);
