#pragma once
#include "lagi/native_e021_entry.h"
#include "lagi/e021_teardown.h"
namespace lagi {
struct E021TownExit {
    E021Teardown sequence;
    E021TeardownResult result{E021TeardownResult::Waiting};
};
}
// Unpublished owner-update service. Call only from the live town parent,
// keep it linked until the sequence finishes. No module status is changed.
lagi::E021TeardownResult lagiServiceE021TownTeardown(townDebugTask2Function* parent,const lagi::E021TownEntry& entry,lagi::E021TownExit& exit,bool abort);
