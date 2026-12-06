#pragma once
struct s_workArea;
struct sTownOverlay;
struct sKernelScriptFunctions;
// Internal E021 entry services. Call in authored entry order only after scene
// admission. No town dispatcher is enabled by this interface.
s_workArea* lagiCreateE021Background(s_workArea* parent,sTownOverlay* overlay);
s_workArea* lagiCreateE021Camera(s_workArea* parent,sTownOverlay* overlay);
void lagiBindE021SharedScriptFunctions(sKernelScriptFunctions& functions);
void lagiBindE021CameraScriptFunctions(sKernelScriptFunctions& functions);
void lagiBindE021PaletteScriptFunctions(sKernelScriptFunctions& functions);
void lagiBindE021TimedEffectScriptFunctions(sKernelScriptFunctions& functions);
void lagiBindE021MorphScriptFunctions(sKernelScriptFunctions& functions);
void lagiBindE021AudioScriptFunctions(sKernelScriptFunctions& functions);
bool lagiPrepareE021StartupAudio(s_workArea* parent,sTownOverlay* overlay);
bool lagiAssembleE021ScriptFunctions(sTownOverlay& overlay);
sTownOverlay* lagiPrepareE021TownOverlay();
