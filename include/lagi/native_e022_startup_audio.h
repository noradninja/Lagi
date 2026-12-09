#pragma once
struct s_workArea;
struct sTownOverlay;
bool lagiPrepareE022StartupAudio(s_workArea*,sTownOverlay*);
bool lagiE022StartupAudioReady(s_workArea*);
bool lagiE022StartupAudioFault(s_workArea*);
// Call only after other scene audio producers and stream PCM are quiesced.
// Return true only once the worker has retired this generation and the
// startup child has unlinked. A sticky fault is returned separately.
bool lagiRetireE022StartupAudio(s_workArea*,bool completed,bool& fault);

bool lagiE022StartupAudioAcquired(s_workArea*);

bool lagiFreezeE022StartupAudio(s_workArea*,bool completed);
