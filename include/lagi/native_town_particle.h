#pragma once
struct sTownObject;
struct s_workAreaCopy;
struct sSaturnPtr;
// Authored native 0x28 town particle task; Camp and Caravan share it.
sTownObject* createNativeTownParticle(s_workAreaCopy* parent, sSaturnPtr arg);
