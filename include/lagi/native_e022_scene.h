#pragma once
#include "lagi/native_e022_entry.h"
// Called only by the authenticated scene owner. Builds the complete native
// overlay callback table and supplies the concrete entry service hooks.
bool lagiAssembleE022NativeEntry(townDebugTask2Function*,unsigned,lagi::E022TownEntry&);
