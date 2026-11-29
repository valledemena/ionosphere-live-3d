// DW.57-S5: oro del registro de rejilla (centros) y sus cuatro consumidores.
#include "Utils/GridCoords.h"
#include "Utils/IdwInterp.h"
#include "Utils/IdwResidual.h"
#include "Ionosphere/HFTraceLayer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-64s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::isfinite(got) && std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-64s got %.6f want %.6f [%s]\n", w, got, want, ok ? "OK" : "FAIL");
}

// Replica del muestreo VIEJO (esquinas), solo para reportar el "antes".
static double oldSampleGrid(const float* v, int w, int h, double lat, double lon) {
    double fy = (lat + 90.0) * (double)h / 180.0;
    double fx = (lon + 180.0) * (double)w / 360.0;
    if (fy < 0) fy = 0; if (fx < 0) fx = 0;
    if (fy > h - 1) fy = h - 1; if (fx > w - 1) fx = w - 1;
    const int y0 = (int)fy, x0 = (int)fx;
    const int y1 = std::min(y0 + 1, h - 1), x1 = std::min(x0 + 1, w - 1);
    const double ty = fy - y0, tx = fx - x0;
    const double a = v[y0 * w + x0] * (1 - tx) + v[y0 * w + x1] * tx;
    const double b = v[y1 * w + x0] * (1 - tx) + v[y1 * w + x1] * tx;
    return a * (1 - ty) + b * ty;
}

int main() {
    const int N = 72;
    const double lat = gridcoords::gridLat(36, N);
    const double lon = gridcoords::gridLon(36, N);
    std::printf("centro (36,36) = (%.3f, %.3f)\n", lat, lon);
    near("gridLat(36,72)=1.25", lat, 1.25, 1e-9);
    near("gridLon(36,72)=2.5", lon, 2.5, 1e-9);
    check("latToGridIndex(-90)=0", gridcoords::latToGridIndex(-90.0, N) == 0);
    check("latToGridIndex(+90)=n-1", gridcoords::latToGridIndex(90.0, N) == N - 1);
    check("lonToGridIndex(-180)=0", gridcoords::lonToGridIndex(-180.0, N) == 0);
    check("lonToGridIndex(+180)=n-1", gridcoords::lonToGridIndex(180.0, N) == N - 1);
    check("inversa exacta centro", gridcoords::latToGridIndex(lat, N) == 36 &&
          gridcoords::lonToGridIndex(lon, N) == 36);

    // Oro de celda en sampleGrid: pico aislado en (36,36).
    std::vector<float> spike((size_t)N * N, 0.0f);
    spike[36 * N + 36] = 100.0f;
    const double before = oldSampleGrid(spike.data(), N, N, lat, lon);
    const double after = hfc::sampleGrid(spike.data(), N, N, lat, lon);
    std::printf("sampleGrid centro: antes=%.3f despues=%.3f\n", before, after);
    near("antes mezcla cuatro celdas (=25)", before, 25.0, 1e-3);
    near("despues pico exacto en la celda (=100)", after, 100.0, 1e-3);

    // Los otros tres consumidores: estacion en el centro -> pico en esa celda.
    StationSample s;
    s.latDeg = (float)lat; s.lonDeg = (float)lon;
    s.foF2 = 12.0f; s.hmF2 = 260.0f; s.valid = true;
    std::vector<StationSample> one{s};
    const double utc = 1767268800.0;
    const auto g0 = giroInterpGrid(one, 0, N, N);
    const auto g1 = idwres::giroResidualGridVar(one, utc, 100.0f, N, N, 0);
    const auto g2 = idwres::giroResidualGridVar(one, utc, 100.0f, N, N, 2);
    const size_t cell = 36 * (size_t)N + 36;
    std::printf("celda (36,36): giro=%.4f resid0=%.4f resid2=%.4f\n",
                g0.values[cell], g1.values[cell], g2.values[cell]);
    near("giroInterpGrid recupera foF2 en la celda", g0.values[cell], 12.0, 0.1);
    near("giroResidualGridVar var0 recupera foF2 en la celda", g1.values[cell], 12.0, 0.5);
    near("giroResidualGridVar var2 recupera hmF2 en la celda", g2.values[cell], 260.0, 1.0);
    // muestreo del grid resultante en el centro de la celda
    near("sampleGrid(giroInterpGrid) centered == valor de celda",
         hfc::sampleGrid(g0.values.data(), N, N, lat, lon), g0.values[cell], 1e-3);

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
