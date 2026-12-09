#pragma once
struct s_workArea;
struct sTownOverlay;
struct sStreamingFile;
namespace lagi {struct E022ScriptServices;}
// Staged engine-thread controls. The stream factory/close adapter must supply
// the actual live handle and acknowledge closure BEFORE disposing its storage.
bool lagiBeginE022Controls(s_workArea*,sTownOverlay*);
bool lagiAttachE022ControlStream(s_workArea*,sStreamingFile*);
bool lagiRecordE022ControlClose(s_workArea*,sStreamingFile*);
bool lagiE022ControlFault(s_workArea*);
bool lagiE022ControlComplete(s_workArea*);
// Installs six implemented services; leaves open and close to the native
// stream owner. No dummy function or overlay activation.
void lagiBindE022Controls(lagi::E022ScriptServices&);

bool lagiE022ControlAcquired(s_workArea*);

bool lagiE022ControlRetired(s_workArea*,bool& fault);
