// DW.61-S9: oros del circuito HF (LUF en capa D, D-RAP, P.533 MUF).
#include "Utils/HfP533.h"
#include "Utils/HfMath.h"
#include "Ionosphere/HFTraceLayer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-68s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::isfinite(got) && std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-68s got %.6f want %.6f tol %.3g [%s]\n", w, got, want, tol, ok ? "OK" : "FAIL");
}

// Replica local de RadioPropagationAdapter::deriveLUF con el fixture S9.
static double lufFixture(double xrayFlux) {
    const float muf = 10.0f, foF2 = 8.0f;
    const float lat = 40.0f, lon = 60.0f;
    const float utcH = 12.0f;                  // 2026-06-01T12:00Z
    const float lstH = std::fmod(utcH + lon / 15.0f + 24.0f, 24.0f);  // 16 h
    const float dayF = std::max(0.0f, std::cosf((lstH - 12.0f) * 3.14159265f / 12.0f));
    const float absorb = 1.2f + 2.8f * dayF * 0.7f;
    const float flareAbsorb = (xrayFlux > 1e-7f)
        ? 2.5f * std::pow(xrayFlux / 1e-6f, 0.75f) * (0.3f + 0.7f * dayF) : 0.0f;
    float luf = 0.35f * muf + 0.5f * (absorb + flareAbsorb);
    luf = std::min(std::max(luf, 1.5f), 20.0f);
    if (foF2 > 0.0f && flareAbsorb <= 0.0f)
        luf = std::min(luf, std::max(2.0f, 0.9f * foF2));
    (void)lat;
    return std::max(2.0f, luf);
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    // Oro 1: mismo fixture, calma y flare.
    const double calm = lufFixture(1e-8);
    const double flare = lufFixture(1e-5);
    std::printf("LUF fixture: calma=%.3f flare=%.3f delta=%.3f MHz\n",
                calm, flare, flare - calm);
    near("LUF calma = 4.59", calm, 4.59, 0.02);
    near("LUF flare = 9.159", flare, 9.159, 0.02);
    check("delta flare en [4,5] MHz", flare - calm >= 4.0 && flare - calm <= 5.0);

    // Oro 2 (DW.63-C3): D-RAPNOAA verificado, sin duplicar el SID de
    // deriveLUF. Tabla M1->15, M5->20 con tolerancia +/-2 MHz.
    const double hafM1 = hfp533::hafSubsolarMhz(1e-5);
    const double hafM5 = hfp533::hafSubsolarMhz(5e-5);
    std::printf("NOAA HAF: M1=%.3f M5=%.3f MHz\n", hafM1, hafM5);
    check("NOAA M1=15 +/-2 MHz", std::fabs(hafM1 - 15.0) <= 2.0);
    check("NOAA M5=20 +/-2 MHz", std::fabs(hafM5 - 20.0) <= 2.0);

    // Oro 3: secantMuf P.533 coincide con el MUF historico.
    const double m533 = hfp533::secantMuf(9.0, 2500.0, 250.0);
    const double mOld = hfmath::mFactor(250.0, 2500.0) * 9.0;
    near("secantMuf == mFactor*foF2", m533, mOld, 1e-12);

    // Oro 4: absorcion en 1/4, 1/2 y 3/4 del salto (grid con gradiente).
    const int W = 72, H = 72;
    std::vector<float> g((size_t)W * H, 0.0f);
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            const double t = (double)x / (W - 1);
            g[(size_t)y * W + x] = (float)(2.0 + 8.0 * t * t * t);  // no lineal
        }
    }
    const double txLat = 40.0, txLon = -5.0, rxLat = 40.0, rxLon = 65.0;
    double eLat=0,eLon=0,mLat=0,mLon=0,xLat=0,xLon=0;
    hfc::arcPoint(txLat, txLon, rxLat, rxLon, 0.25, eLat, eLon);
    hfc::arcPoint(txLat, txLon, rxLat, rxLon, 0.50, mLat, mLon);
    hfc::arcPoint(txLat, txLon, rxLat, rxLon, 0.75, xLat, xLon);
    const double lE = hfc::sampleGrid(g.data(), W, H, eLat, eLon);
    const double lM = hfc::sampleGrid(g.data(), W, H, mLat, mLon);
    const double lX = hfc::sampleGrid(g.data(), W, H, xLat, xLon);
    const double mean = 0.5 * (lE + lX);
    std::printf("abs D: 1/4=%.4f 1/2=%.4f 3/4=%.4f media(1/4,3/4)=%.4f\n",
                lE, lM, lX, mean);
    check("media entrada/salida != reflexion", std::fabs(mean - lM) > 1e-6);
    check("salida > entrada en gradiente declarado", lX > lE);

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
