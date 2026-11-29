// DW.54-S2: oro del eje dipolar IGRF-14 grado 1 (marco Tierra del motor).
#include "Utils/IgrfDipole.h"

#include <cmath>
#include <cstdio>

static int g_ok = 0, g_fail = 0;
static void check(const char* w, bool c) {
    (c ? g_ok : g_fail)++;
    std::printf("  %-62s [%s]\n", w, c ? "OK" : "FAIL");
}
static void near(const char* w, double v, double want, double tol) {
    const bool c = std::isfinite(v) && std::fabs(v - want) <= tol;
    (c ? g_ok : g_fail)++;
    std::printf("  %-62s got %.6f want %.6f [%s]\n", w, v, want, c ? "OK" : "FAIL");
}

int main() {
    const glm::vec3 a = igrfdip::dipoleAxisEngine2025();
    std::printf("axis = (%.5f, %.5f, %.5f)\n", a.x, a.y, a.z);
    near("x = -0.04743", a.x, -0.04743, 0.002);
    near("y =  0.98711", a.y,  0.98711, 0.002);
    near("z = -0.15288", a.z, -0.15288, 0.002);
    near("norma = 1", glm::length(a), 1.0, 1.0e-5);

    const double tilt = std::acos((double)a.y) * 180.0 / 3.14159265358979323846;
    near("tilt = 9.2106 grados", tilt, 9.2106, 0.05);
    near("lat polo = 80.7894 N", 90.0 - tilt, 80.7894, 0.05);
    const double lon = std::atan2((double)a.z, (double)-a.x) * 180.0 /
                       3.14159265358979323846;
    near("lon polo = -72.7628 (convencion motor)", lon, -72.7628, 0.05);

    // Norte geografico queda claramente inclinado: no puede confundirse
    // con el eje +Y geografico que usaban los cinturones.
    check("no es +Y geografico", std::fabs(a.y - 1.0) > 0.01);
    check("no es el viejo plano +-X", std::fabs(a.z) > 0.05);

    std::printf("\n%d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail == 0 ? 0 : 1;
}
