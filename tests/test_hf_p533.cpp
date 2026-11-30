// DW.37 F6: test determinista de puntos de control, secante, D-RAP y WSPR.
#include "Utils/HfP533.h"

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
    if (argc > 1 && std::strcmp(argv[1], "--bench") == 0) {
        std::vector<double> t;
        t.reserve(1000);
        for (int k = 0; k < 1000; ++k) {
            const auto a = std::chrono::high_resolution_clock::now();
            const auto cp = hfp533::controlPoints(40.0, -3.0, 50.0, 10.0, 5);
            const double m = hfp533::secantMuf(9.0, 2500.0, 250.0);
            const double l = hfp533::hafSubsolarMhz(1.0e-6);
            const auto r = hfp533::pathOpen(7.0, 5.0, 10.0, 12.0, 6.0);
            const auto b = std::chrono::high_resolution_clock::now();
            (void)cp; (void)m; (void)l; (void)r;
            t.push_back(std::chrono::duration<double, std::milli>(b - a).count());
        }
        std::sort(t.begin(), t.end());
        std::printf("F6 CPU bench n=1000 p50=%.4fms p95=%.4fms min=%.4f max=%.4f\n",
                    t[500], t[950], t[0], t[999]);
        return 0;
    }

    const auto cp = hfp533::controlPoints(40.0, -3.0, 50.0, 10.0, 5);
    check(cp.size() == 5, "cinco puntos de control");
    check(std::fabs(cp.front().latDeg - 40.0) < 1e-6 &&
          std::fabs(cp.back().latDeg - 50.0) < 1e-6, "extremos del gran circulo");
    check(cp.front().distanceKm == 0.0 && cp.back().distanceKm > 1000.0,
          "distancia acumulada creciente");

    const double m1 = hfp533::secantMuf(9.0, 1000.0, 250.0);
    const double m2 = hfp533::secantMuf(9.0, 3000.0, 250.0);
    check(m2 > m1, "secant MUF crece con distancia");
    check(std::fabs(m1 - 9.0 * hfmath::mFactor(250.0, 1000.0)) < 1e-9,
          "usa hfmath::mFactor sin reimplementar");

    // DW.63-C3: tabla NOAA verificada (tolerancia +/-2 MHz).
    check(std::fabs(hfp533::hafSubsolarMhz(1.0e-5) - 15.0) <= 2.0, "NOAA M1 -> 15 MHz");
    check(std::fabs(hfp533::hafSubsolarMhz(5.0e-5) - 20.0) <= 2.0, "NOAA M5 -> 20 MHz");
    check(std::fabs(hfp533::hafSubsolarMhz(1.0e-4) - 25.0) <= 2.0, "NOAA X1 -> 25 MHz");
    check(std::fabs(hfp533::hafSubsolarMhz(5.0e-4) - 30.0) <= 2.0, "NOAA X5 -> 30 MHz");
    check(std::fabs(hfp533::hafAtZenithMhz(1.0e-4, 0.5) -
                    25.0 * std::pow(0.5, 0.75)) < 1e-9, "NOAA taper cos^0.75");
    check(std::fabs(hfp533::attenuationDb(25.0, 10.0) - std::pow(2.5, 1.5)) < 1e-9,
          "NOAA A(f)=(f0/f)^1.5");
    check(hfp533::hafSubsolarMhz(0.0) == 0.0, "sin flujo -> HAF 0 (NO MEDIBLE)");
    check(hfp533::hafSubsolarMhz(1.0e-8) == 0.0, "DW.65-E2: fondo B -> HAF 0 (no negativo)");

    std::vector<StationSample> st;
    for (float v : {3.0f, 4.0f, 5.0f, 6.0f, 7.0f}) {
        StationSample s; s.valid = true; s.foEs = v; st.push_back(s);
    }
    const auto es = hfp533::foEsFbEs(st);
    check(es.n == 5 && std::fabs(es.foEsMedian - 5.0f) < 1e-6, "mediana foEs");
    check(es.foEsRef <= es.foEsMedian, "DW.65-E1: fbEs <= foEs (fisica)");
    check(std::fabs(es.foEsRef - 5.0f) < 1e-6, "DW.65-E1: fbEs = foEs mediana");
    check(std::fabs(hfp533::mufEs(5.0, 1000.0) - 5.0 * 3.9814) < 0.01,
          "DW.65-E1: sec(phi) 1000 km");
    check(std::fabs(hfp533::mufEs(5.0, 1500.0) - 5.0 * 4.9578) < 0.01,
          "DW.65-E1: sec(phi) 1500 km");
    check(std::fabs(hfp533::mufEs(5.0, 2000.0) - 5.0 * 5.3821) < 0.01,
          "DW.65-E1: sec(phi) 2000 km");
    check(std::fabs(hfp533::mufEs(5.0, 2300.0) - 5.0 * 5.4495) < 0.01,
          "DW.65-E1: sec(phi) 2300 km");
    check(hfp533::mufEs(5.0, 2300.0) > hfp533::mufEs(5.0, 1000.0),
          "DW.65-E1: MUF Es crece con el salto");

    const auto open = hfp533::pathOpen(7.0, 5.0, 10.0, 12.0, 8.0);
    check(open.open && open.esSupported && !open.lufGate, "open hasta FOT");
    const auto marg = hfp533::pathOpen(11.0, 5.0, 10.0, 12.0, 8.0);
    check(!marg.open && marg.marginal, "marginal entre FOT y MUF (DW.18)");
    const auto below = hfp533::pathOpen(4.0, 5.0, 10.0, 12.0, 8.0);
    check(!below.open && below.lufGate, "LUF gatea antes que MUF (DW.18)");
    const auto above = hfp533::pathOpen(14.0, 5.0, 10.0, 12.0, 8.0);
    check(!above.open && !above.marginal && !above.lufGate, "cerrado por encima de MUF");

    std::printf("F6 hf p533: failures=%d m=%.3f luf=%.3f fbEs=%.3f\n",
                failures, m2, hfp533::hafSubsolarMhz(1.0e-6), es.foEsRef);
    return failures == 0 ? 0 : 1;
}
