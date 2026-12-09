#pragma once
struct s_workArea;
struct sMainLogic;
// Authored noninteractive cinematic path only. No walk/interactive fallback.
s_workArea* lagiCreateE022MainLogic(s_workArea* owner);
bool lagiE022MainLogicAllows(sMainLogic* task);
bool lagiE022MainLogicFault(s_workArea* owner);
bool lagiStopE022MainLogic(s_workArea* owner);
bool lagiE022MainLogicRetired(s_workArea* owner,bool& fault);

bool lagiE022MainLogicAcquired(s_workArea*);

bool lagiFreezeE022MainLogic(s_workArea*);
