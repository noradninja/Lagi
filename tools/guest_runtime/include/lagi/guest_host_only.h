#pragma once
// Prevent an accidental device source-list/include-path regression, even if
// someone bypasses the separate host-tool directory structure.
#if defined(__vita__) || defined(__VITA__) || defined(__psp2__) || defined(__PSP2__)
#error "SH-2 instruction diagnostics are host-only; never link them into Lagi"
#endif
