#pragma once
#include "lagi/e021_background_plan.h"
#include "lagi/e021_epk_preflight.h"
#include "lagi/e021_town_grid.h"
namespace lagi {
struct E021MountedAdmission {
    E021TownGrid grid;
    E021EpkSummary stream;
};
}
// Read-only; does not load a town overlay, create tasks or publish state.
bool lagiPreflightE021MountedScene(lagi::E021MountedAdmission& out,std::vector<std::uint8_t>* validatedPrg=nullptr);
