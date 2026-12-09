#pragma once
struct s_workArea;
struct sTownOverlay;
// Staged native task factories. The dispatcher remains disabled until the
// owning scene has a complete entry/exit and stream lifecycle.
bool lagiBeginE022DisplayTasks(s_workArea* parent,sTownOverlay* overlay);
s_workArea* lagiCreateE022Background(s_workArea* parent,sTownOverlay* overlay);
s_workArea* lagiCreateE022Camera(s_workArea* parent,sTownOverlay* overlay);
bool lagiE022DisplayFault(s_workArea* parent);
bool lagiStopE022DisplayTasks(s_workArea* parent);
bool lagiE022DisplayTasksRetired(s_workArea* parent,bool& fault);

bool lagiE022DisplayAcquired(s_workArea*);
