// =============================================================================
// test_coord_sys_zero — P2-28 (bug hunt 2026-12-10, segundo lote):
// posToLatLon (namespace DEPRECATED CoordSys, sin usos en produccion)
// dividia por cero con pos == 0: normalize(0) = NaN => asinf(NaN) = NaN.
// Guard: vector nulo => (0, 0) sin NaN.
// =============================================================================
#include "Utils/CoordinateSystem.h"

#include <cmath>
#include <cstdio>

static int g_failures = 0;
static int g_checks = 0;

static void expectTrue(const char* what, bool cond) {
    ++g_checks;
    if (!cond) ++g_failures;
    std::printf("  %-58s [%s]\n", what, cond ? "OK" : "FAIL");
}

int main() {
    std::printf("== test_coord_sys_zero (P2-28)\n");
    // pos nula: sin NaN
    const glm::vec2 zero = CoordSys::posToLatLon(glm::vec3(0.0f));
    expectTrue("pos nula: sin NaN (lat finita)", std::isfinite(zero.x));
    expectTrue("pos nula: sin NaN (lon finita)", std::isfinite(zero.y));
    expectTrue("pos nula: (0,0) documentado", zero.x == 0.0f && zero.y == 0.0f);
    // casos nominales sin regresion
    const glm::vec2 eq = CoordSys::posToLatLon(CoordSys::latLonToUnit(0.0f, 0.0f));
    expectTrue("nominal: (0,0) -> lat ~0", std::fabs(eq.x) < 1e-4f);
    const glm::vec2 np = CoordSys::posToLatLon(CoordSys::latLonToUnit(45.0f, 90.0f));
    expectTrue("nominal: (45,90) ida y vuelta ~45", std::fabs(np.x - 45.0f) < 1e-3f);
    std::printf("%d checks, %d fallos\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
