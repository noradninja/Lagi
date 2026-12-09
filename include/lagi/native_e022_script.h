#pragma once
struct s_workArea;
struct sTownOverlay;
bool lagiBeginE022Script(s_workArea*,sTownOverlay*);
bool lagiE022ScriptAllows(const void*,unsigned pc);
void lagiE022ScriptResult(int result);
int lagiE022ScriptExit(const void*,unsigned pc);
void lagiE022ScriptFault();
bool lagiE022ScriptAccepted(s_workArea*);
bool lagiE022ScriptFailed(s_workArea*);
bool lagiE022ScriptRetired(s_workArea*,bool& fault);
