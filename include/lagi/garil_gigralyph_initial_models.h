#pragma once

#include "lagi/garil_gigralyph_initial_rig.h"
#include <vector>

struct s_workAreaCopy;
struct npcFileDeleter;
struct s_3dModel;

// These are construction services, not scheduled actors or factory dispatch.
// A caller owns the controller and its resource child until all actors retire.
bool lagiAcquireGigralyphResources(s_workAreaCopy* controller,
                                   lagi::GigralyphInitialRig& rig,
                                   npcFileDeleter*& resource);
// Large model order: core, then the four authored groups. Do not resize or
// copy the models once initialized: each model borrows its hotpoint cache.
bool lagiInitGigralyphLargeModels(s_workAreaCopy* actor, npcFileDeleter* resource,
                                 const lagi::GigralyphInitialRig& rig,
                                 std::vector<s_3dModel>& models);
bool lagiInitGigraInitialModel(s_workAreaCopy* actor, npcFileDeleter* resource,
                              const lagi::GigralyphInitialRig& rig,
                              s_3dModel& model);
