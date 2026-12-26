# Host-only instruction diagnostics

This bounded SH-2 diagnostic is a development tool, not a Lagi runtime backend.
The device build must not compile, link, include or invoke it. No runtime
flag enables it. It has no knowledge of native game tasks, real object layouts,
or device services. Use the synthetic tests for checking instruction semantics.

Run from the MSVC developer environment:
```powershell
powershell -ExecutionPolicy Bypass -File tests/guest_runtime_test.ps1
```

The test driver compiles against this directory's private include tree and
source files; no Vita SDK or runtime linkage is required. No disc or game data
is bundled. Historical diagnostic limitations and findings are recorded in
docs/E6H_GUEST_RUNTIME_FOUNDATION.md.
