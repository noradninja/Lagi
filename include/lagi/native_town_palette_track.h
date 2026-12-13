#pragma once
// Native overlay descriptor; the owner is townVar0. A cutscene track
// advances on EPK remaining-half-position deltas, others on native draws.
s32 lagiStartTownPaletteTrack(s32 address,bool cutsceneClock);
