#pragma once
#include <cstddef>
struct s_workArea;
struct sStreamingFile;
struct sKernelScriptFunctions;
// Engine-thread only. The stream owner must call detach before closing or
// clearing the entity table, and guard type-3 decoding with CanDecode.
void lagiBindE022DragonScriptFunctions(sKernelScriptFunctions& functions);
bool lagiE022DragonCanDecode(sStreamingFile* stream,std::size_t payload);
bool lagiDetachE022Dragon(sStreamingFile* stream);
bool lagiE022DragonRetired(s_workArea* owner,bool& fault);
bool lagiE022DragonFault(s_workArea* owner);

bool lagiE022DragonAcquired(s_workArea*);
