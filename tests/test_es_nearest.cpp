#include "Ionosphere/HFTraceLayer.h"
#include "Utils/HfP533.h"

#include <cmath>
#include <cstdio>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-64s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-64s got %.4f want %.4f [%s]\n", w, got, want, ok ? "OK" : "FAIL");
}

int main() {
    // G1: un punto de reflexion desplazado medio paso recibe el foEs completo.
    std::vector<hfc::EsPoint> st{
        {40.0, 0.0, 5.0, "A"}, {20.0, -60.0, 6.0, "B"}};
    near("G1 distancia estacion-40,0 a 41.25,2.5 = 252.64km",
         hfc::greatCircleKm(41.25, 2.5, 40.0, 0.0), 252.64, 1.0);
    near("G1 foEs completo a 252km", hfc::foEsNear(st, 41.25, 2.5), 5.0, 1e-9);
    near("G1 sin dato a 350km", hfc::foEsNear(st, 41.25, 9.0), 0.0, 1e-9);

    // Desempate determinista por codigo.
    std::vector<hfc::EsPoint> tie{{40.0, 0.0, 5.0, "Z"}, {40.0, 0.0, 7.0, "A"}};
    near("G1 desempate por codigo (A gana)", hfc::foEsNear(tie, 40.0, 0.0), 7.0, 1e-9);

    // G2: dos saltos, uno sin dato -> pathLimit = MUF F2 de ese salto.
    const double pathLimit = hfc::pathLimitWithEs({26.9105, 20.0}, {26.9105, 0.0});
    near("G2 pathLimit = min(max(MUF,Es)) = 20", pathLimit, 20.0, 1e-6);
    // Un salto sin Es aporta su MUF F2: 21 MHz queda MARGINAL por F2,
    // NO CLOSED (Es solo anade, nunca resta). Oro corregido.
    check("G2 banda 21MHz MARGINAL por F2 del salto debil",
          hfc::bandStateWithEs(21.0, 5.0, 20.0, 26.9105, pathLimit) == hfc::BAND_MARGINAL);
    const double single = hfc::pathLimitWithEs({20.0}, {26.9105});
    near("G2 un salto -> max(MUF,Es)=26.9105", single, 26.9105, 1e-6);
    check("G2 un salto 21MHz MARGINAL con Es",
          hfc::bandStateWithEs(21.0, 5.0, 20.0, 20.0, single) == hfc::BAND_MARGINAL);
    check("G2 LUF gata antes que F2/Es",
          hfc::bandStateWithEs(4.0, 5.0, 20.0, 30.0, 26.9105) == hfc::BAND_CLOSED);
    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
