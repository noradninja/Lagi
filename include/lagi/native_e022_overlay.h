#pragma once
#include <cstdint>
struct sTownOverlay;
struct sKernelScriptFunctions;
namespace lagi {
// Only the remaining native scene services are supplied by the caller.
// No default handlers or synthetic script success values.
struct E022ScriptServices {
    std::int32_t (*openStream)(std::int32_t){};
    std::int32_t (*configureStream)(std::int32_t){};
    std::int32_t (*startStream)(){};
    std::int32_t (*suspendMainLogic)(){};
    std::int32_t (*streamDone)(){};
    std::int32_t (*streamRemaining)(){};
    std::int32_t (*closeStream)(){};
    std::int32_t (*restoreMainLogic)(){};
};
}
bool lagiAssembleE022ScriptFunctions(sTownOverlay&,const lagi::E022ScriptServices&);
sTownOverlay* lagiPrepareE022TownOverlay(const lagi::E022ScriptServices&);
