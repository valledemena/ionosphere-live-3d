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

    // DW.55-S3: oros que sustituyen al test debil 0<tec<100.
    const double foGold = 7.0, hmGold = 300.0;
    const double nm = topside::nmF2(foGold);
    const double r100 = topside::topsideNe(hmGold + 100.0, foGold, hmGold) / nm;
    const double r10 = topside::topsideNe(hmGold + 10.0, foGold, hmGold) / nm;
    std::printf("S3 oro Ne(hm+10)/Nm=%.6f Ne(hm+100)/Nm=%.6f\n", r10, r100);
    check(r100 >= 0.3 && r100 <= 0.9, "Ne(hm+100)/Nm en [0.3,0.9]");
    check(r10 > r100 && std::isfinite(r10), "+10 km sobre +100 km, finito");

    const double tec = topside::topsideTec(foGold, hmGold, topside::kTopKm);
    std::printf("S3 oro topsideTec(7,300,20000)=%.3f TECU\n", tec);
    check(std::isfinite(tec) && tec >= 11.0 && tec <= 17.0,
          "topsideTec 300-20000 en [11,17] TECU");

    // Referencia del bug corregido (replica local, NO produccion).
    auto legacyNe = [nm](double z) {
        const double gz = 0.125 * z;
        const double s = gz / (1.0 + gz / 100.0);
        return nm * std::pow(1.0 + s, -2.0) * std::exp(-s);
    };
    double legacyTec = 0.0;
    for (double z = 0.0; z < 1000.0; z += 20.0)
        legacyTec += 0.5 * (legacyNe(z) + legacyNe(z + 20.0)) * 20.0 * 1000.0;
    std::printf("S3 referencia bug topsideTec vieja (hasta 1000 km)=%.3f TECU\n",
                legacyTec / topside::kTecu);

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

    // P2-15 (bug hunt 2026-12-10): el resto parcial se integra con
    // trapecio final (antes se descartaba; rango < step devolvia 0).
    {
        const double nm = topside::nmF2(7.0);
        // Caso A: rango menor que un paso (antes devolvia 0 entero).
        const double a = topside::topsideTecSegment(nm, 300.0, 300.0, 310.0, 20.0);
        check(a > 0.0, "P2-15 rango < step: TEC > 0 (antes 0)");
        // monotonia: 10 km < 50 km < 200 km de rango
        const double b = topside::topsideTecSegment(nm, 300.0, 300.0, 350.0, 20.0);
        const double c = topside::topsideTecSegment(nm, 300.0, 300.0, 500.0, 20.0);
        check(a < b && b < c, "P2-15 monotonia por rango");
        // convergencia: step fino vs step grueso con resto parcial
        // difieren poco (el trapecio del resto no rompe la convergencia)
        const double coarse = topside::topsideTecSegment(nm, 300.0, 300.0, 1005.0, 100.0);
        const double fine = topside::topsideTecSegment(nm, 300.0, 300.0, 1005.0, 20.0);
        check(std::fabs(coarse - fine) / fine < 0.05,
              "P2-15 step grueso vs fino difieren < 5% (con resto 5 km)");
        // defaults con resto (19650/20 => resto 10): rango oro sigue en banda
        const double tec = topside::topsideTec(foGold, hmGold, topside::kTopKm);
        check(std::isfinite(tec) && tec >= 11.0 && tec <= 17.0,
              "P2-15 defaults con resto 10 km: oro sigue en [11,17]");
    }

    std::printf("F5 topside: failures=%d tec=%.3f TECU bias=%.3f rmse=%.3f\n",
                failures, tec, b2.bias, b2.rmse);
    return failures == 0 ? 0 : 1;
}
