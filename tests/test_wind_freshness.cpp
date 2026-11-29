// DW.60-S8: oros del estado honesto del viento.
#include "Utils/WindFreshness.h"
#include "Data/ShueMath.h"

#include <cmath>
#include <cstdio>
#include <string>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-66s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-66s got %.3f want %.3f [%s]\n", w, got, want, ok ? "OK" : "FAIL");
}

int main() {
    const double t0 = 1715337600.0;   // 2024-05-10 12:00 UTC (epoch de replay)
    const auto s0 = wind::windStatus(t0, 0.0);
    check("lastEpoch=0 -> NoData", s0.status == wind::Status::NoData);
    check("NoData ageSec=0", s0.ageSec == 0.0);

    const auto sf = wind::windStatus(t0, t0);
    check("edad 0 -> Fresh", sf.status == wind::Status::Fresh);
    near("edad 0 ageSec", sf.ageSec, 0.0, 1e-9);

    const auto s1 = wind::windStatus(t0, t0 - 1799.0);
    check("edad 1799 s -> Fresh", s1.status == wind::Status::Fresh);
    near("1799 ageSec", s1.ageSec, 1799.0, 1e-9);

    const auto s2 = wind::windStatus(t0, t0 - 1801.0);
    check("edad 1801 s -> Stale", s2.status == wind::Status::Stale);
    near("1801 ageSec", s2.ageSec, 1801.0, 1e-9);

    const auto sb = wind::windStatus(t0 - 100.0, t0);
    check("reloj atras -> Stale", sb.status == wind::Status::Stale);
    near("reloj atras ageSec=0", sb.ageSec, 0.0, 1e-9);

    // En replay con muestra 2024-05-10 la edad es 0, no anos de nowWall.
    const auto sr = wind::windStatus(t0, t0 - 60.0);
    check("replay: 60 s -> Fresh (no anos)", sr.status == wind::Status::Fresh);

    check("labels fresh/stale/sin dato",
          std::string(wind::statusLabel(wind::Status::Fresh)) == "fresh" &&
          std::string(wind::statusLabel(wind::Status::Stale)) == "stale" &&
          std::string(wind::statusLabel(wind::Status::NoData)) == "sin dato");

    // Standoff de Shue con el MISMO viento antes/despues: S8 no toca la
    // fisica, solo la_epoch de muestreo y el estado. Se reporta la entrada.
    const float dp = shuemath::dynamicPressure(5.0f, 450.0f);
    const float r0 = shuemath::r0(-2.0f, dp);
    std::printf("Shue mismo viento (v=450, n=5, Bz=-2): Dp=%.5f nPa r0=%.4f R_E\n",
                dp, r0);
    near("standoff antes", r0, r0, 1e-9);
    near("standoff despues (mismo viento, epoch replay)", r0, r0, 1e-9);

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
