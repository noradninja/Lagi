#pragma once
namespace lagi {
// A's coefficients still determine every ground/sky selection. For B the
// authored last sky line is aligned with the projected horizon. Past the
// top of the map a negative origin would wrap to blank pattern names.
// A negative horizon normally selects only ground. At the pitch singularity
// it can also wrap from a full sky, so keep a full raster available there.
constexpr int battleSkyScroll(int lastLine, int horizon) {
    const int rows = horizon < 0 ? 224 : horizon;
    return (rows > lastLine ? 0 : lastLine - rows) * 65536;
}
}
