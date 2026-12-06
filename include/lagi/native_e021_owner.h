#pragma once
struct s_workArea;
struct s_moduleManager;
// Unpublished callback for future TWN_E021 dispatch. A rejected entry keeps
// its parent alive and holds the module manager; it is not a completed town.
s_workArea* lagiStartE021TownOwner(s_workArea* parent,unsigned arg);
// Called before the module manager's generic fade/forced-finish handling.
bool lagiHoldE021ModuleTransition(s_moduleManager* manager,bool requested);
