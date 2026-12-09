#pragma once
struct s_workArea;
struct sStreamingFile;
namespace lagi {struct E022ScriptServices;}
void lagiBindE022Stream(lagi::E022ScriptServices&);
// Parser terminal path, before stop can alter the observed counters.
bool lagiE022StreamNaturalEnd(sStreamingFile*);
// Native stop hook: true means E022 owns this stream (including failures).
// Never fall through to legacy stop for an owned E022 stream.
bool lagiE022StopOwnedStream(sStreamingFile*);
// Record the actual font node/payload from the E022 font admission path.
bool lagiE022RecordFont(sStreamingFile*,unsigned short*,int);
// Cancellation is not script acceptance; retire only after closure.
bool lagiQuiesceE022Stream(s_workArea*);
bool lagiE022StreamFault(s_workArea*);
bool lagiE022StreamAccepted(s_workArea*);
bool lagiE022StreamRetired(s_workArea*,bool& fault);

bool lagiE022StreamAcquired(s_workArea*);
