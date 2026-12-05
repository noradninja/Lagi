#pragma once
struct s_dragonState;
struct s_workArea;
struct s_fileBundle;
// Only the ordinary fresh MCB loader and checked factory register ownership.
bool lagiCanonicalDragonOwns(const s_dragonState* state);
bool lagiCanonicalDragonHasBorrower(const s_dragonState* state);
// Morph preview stores a raw animation pointer; pin its original bundle until
// actual work-area disposal and never restore that pointer into a successor.
bool lagiBeginDragonMenuBorrow(s_workArea* menu);
bool lagiDragonMenuBorrowCurrent(s_workArea* menu);
void lagiEndDragonMenuBorrow(s_workArea* menu);
