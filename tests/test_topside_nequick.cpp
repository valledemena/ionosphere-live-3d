// DW.36 F5: test determinista del perfil topside y del mapa bias/RMSE.
#include "Utils/TopsideNeQuick.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
static void check(bool ok, const char* what) {
    if (!ok) { std::printf("FAIL: %s\n", what); ++failures; }
}

int main(int argc, char** argv) {
    const double foF2 = 9.0, hmF2 = 250.0;
    if (argc > 1 && std::strcmp(argv[1], "--bench") == 0) {
        std::vector<double> t;
        t.reserve(1000);
        for (int k = 0; k < 1000; ++k) {
            const auto a = std::chrono::high_resolution_clock::now();
            const double tec = topside::topsideTec(foF2, hmF2);
            const auto b = std::chrono::high_resolution_clock::now();
            (void)tec;
            t.push_back(std::chrono::duration<double, std::milli>(b - a).count());
        }
        std::sort(t.begin(), t.end());
        std::printf("F5 CPU bench n=1000 p50=%.4fms p95=%.4fms min=%.4f max=%.4f\n",
                    t[500], t[950], t[0], t[999]);
        return 0;
    }

    check(std::fabs(topside::topsideNe(hmF2, foF2, hmF2) - topside::nmF2(foF2)) < 1.0,
          "Ne(hmF2)=NmF2");
    check(topside::topsideNe(hmF2 + 100.0, foF2, hmF2) < topside::nmF2(foF2),
          "perfil decreciente a +100 km");
    check(topside::topsideNe(hmF2 + 300.0, foF2, hmF2) <
          topside::topsideNe(hmF2 + 100.0, foF2, hmF2), "perfil decreciente a +300 km");
    const double tec = topside::topsideTec(foF2, hmF2);
    check(std::isfinite(tec) && tec > 0.0 && tec < 100.0, "TEC finito y positivo");

    GridData m, o;
    m.width = o.width = 4;
    m.height = o.height = 4;
    m.values.assign(16, 10.0);
    o.values.assign(16, 10.0);
    m.valid = o.valid = true;
    auto b0 = topside::biasRmseMap(m, o);
    check(b0.n == 16 && std::fabs(b0.bias) < 1e-9 && std::fabs(b0.rmse) < 1e-9,
          "bias/RMSE cero con grids iguales");
    check(b0.nLow + b0.nMid + b0.nHigh == 16, "bandas cubren todas las celdas");

    for (int i = 0; i < 16; ++i) m.values[i] += 2.0;
    auto b2 = topside::biasRmseMap(m, o);
    check(std::fabs(b2.bias - 2.0) < 1e-9 && std::fabs(b2.rmse - 2.0) < 1e-9,
          "bias/RMSE=2 con offset conocido");

    o.valid = false;
    auto bn = topside::biasRmseMap(m, o);
    check(bn.n == 0 && std::isnan(bn.rmse), "sin dato = NO MEDIBLE (NaN)");

    std::printf("F5 topside: failures=%d tec=%.3f TECU bias=%.3f rmse=%.3f\n",
                failures, tec, b2.bias, b2.rmse);
    return failures == 0 ? 0 : 1;
}
