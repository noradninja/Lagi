# P1.4B.6H - corner parity and input transport

## H.1. Receipt for 84b1028

Device log 2026-12-19 221713. Point case 0 returned a blank pixel.
Triangle coverage passed startup and served all 83 live samples. Three
idle samples had no eligible geometry. 66212 of 66224 tested quads
matched. CPU results protected 12 quads (12 corners, 24 channels,
peak difference two codes). 53847 of 53884 visibly point-lit corners
were on accepted quads. There were no missing pixels on the triangle
path, skips, unsupported quads or overflows. The supplied HTML was the
checker itself. No manual visual result was recorded.

Among 36 samples above 4400 primary requests, medians in microseconds
were 7478 CPU reference, 13535.5 pack, 357 submit, 2073 wait and 2387
compare. Median input was 1900032 bytes. The 11 samples at 800-1400
requests used 450048 bytes and 3469 us packing. Pack exceeded the CPU
reference on every active sample. Keep synchronous readback diagnostic.

GpuLightDelta reported one input per failing publication, six in total.
The Camp example had floored squared distance 225. The five Caravan
examples had 900. Reducing the root from 15 to 14 or 30 to 29 reproduces
all six observed RGB555 differences. The log did not expose intermediate
shader results or the second mismatching corner on each publication.
Treat the root explanation as a testable hypothesis. See
native_gpu_lighting_cases.h and native_gpu_lighting_roots_test.cpp.
