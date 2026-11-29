#pragma once
// =============================================================================
// GridCoords: registro UNICO de la rejilla 2D (centros de celda).
// DW.57-S5: antes había esquinas en IdwInterp/HFTraceLayer y centros en
// DensityVolume/IdwResidual (desfase 1,25° lat / 2,5° lon).
// Header puro, sin GL. Mismo layout: fila 0 = lat -90, col 0 = lon -180.
// =============================================================================
#include <algorithm>

namespace gridcoords {

inline double gridLat(int i, int n) {
    return -90.0 + 180.0 * ((double)i + 0.5) / (double)n;
}
inline double gridLon(int j, int n) {
    return -180.0 + 360.0 * ((double)j + 0.5) / (double)n;
}
inline int latToGridIndex(double lat, int n) {
    const double f = (lat + 90.0) * (double)n / 180.0 - 0.5;
    return (int)std::max(0.0, std::min((double)(n - 1), f));
}
inline int lonToGridIndex(double lon, int n) {
    const double f = (lon + 180.0) * (double)n / 360.0 - 0.5;
    return (int)std::max(0.0, std::min((double)(n - 1), f));
}

}  // namespace gridcoords
