#include "Utils/HfP533.h"
#include "Ionosphere/HFTraceLayer.h"

#include <cmath>
#include <cstdio>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-60s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-60s got %.4f want %.4f [%s]\n", w, got, want, ok ? "OK" : "FAIL");
}

int main() {
    const double limit = hfp533::mufEs(5.0, 2000.0);
    near("F1 esLimit(foEs=5, 2000km) = 26.9105", limit, 26.9105, 0.001);
    check("F1 15m (21 MHz) abierta por Es", 21.0 <= limit);
    check("F1 10m (28 MHz) cerrada por Es", 28.0 > limit);
    check("F1 6m (~50 MHz) cerrada por Es", 50.0 > limit);
    const double hmax = 2.0 * 6371.0 * std::acos(6371.0 / (6371.0 + 110.0));
    near("F1 horizonte = 2350.9539 km", hmax, 2350.9539, 1e-4);
    check("F1 en el horizonte mufEs > 0", hfp533::mufEs(5.0, hmax) > 0.0);
    check("F1 mas alla del horizonte mufEs = 0", hfp533::mufEs(5.0, 2351.0) == 0.0);
    check("F1 foEs=0 -> 0", hfp533::mufEs(0.0, 2000.0) == 0.0);
    // pathOpen con Es y LUF antes que MUF
    const auto p = hfp533::pathOpen(21.0, 5.0, 20.0, 30.0, 5.0, 2000.0);
    check("F1 pathOpen Es abre 21MHz", p.esSupported);
    const auto q = hfp533::pathOpen(28.0, 5.0, 20.0, 30.0, 5.0, 2000.0);
    check("F1 pathOpen Es cierra 28MHz", !q.esSupported);
    const auto l = hfp533::pathOpen(4.0, 5.0, 20.0, 30.0, 5.0, 2000.0);
    check("F1 LUF antes que MUF/Es", l.lufGate && !l.esSupported);
    // F1 en produccion: bandStateWithEs abre por Es cuando F2 ya no llega.
    check("F1 banda 21MHz abierta por Es (F2 no llega)", hfc::bandStateWithEs(21.0, 5.0, 20.0, 22.0, 26.9105) == hfc::BAND_MARGINAL);

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
