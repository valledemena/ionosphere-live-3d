// DW.51-S1: oro del bottomside F2 IRI (pre-registro DW.51-S1-PRERREGISTRO.md).
#include "Ionosphere/LayerProfile.h"

#include <cmath>
#include <cstdio>

static int g_ok = 0, g_fail = 0;
static void check(const char* w, bool c) {
    (c ? g_ok : g_fail)++;
    std::printf("  %-62s [%s]\n", w, c ? "OK" : "FAIL");
}

// Referencia IRI independiente (Bilitza/Rawer) y replica del bug viejo,
// ambas transcritas en el test para no usar la produccion como oro.
static double iriBottom(double Nm, double hm, double B0, double B1, double h) {
    const double x = (hm - h) / B0;
    return Nm * std::exp(-std::pow(x, B1)) / std::cosh(x);
}
static double legacyBottom(double Nm, double hm, double B0, double B1, double h) {
    const double x = (hm - h) / B0;
    const double xc = x < 1.6 ? x : 1.6;
    double v = Nm * std::exp(-std::pow(xc, B1) / std::cosh(xc));
    if (x > 1.6) v *= std::exp(-(x - 1.6) / 1.2);
    return v;
}

// Cuadratura pre-registrada: 60-700 km, 48 nodos, h=60+640(i/47)^1.5,
// Ne=10^(8+4.5n) con n=clamp((log10 Ne-8)/4.5,0,1), trapezoidal en Ne, /1e16.
static double tecColumn(double Nm, double hm, double B0, double B1, bool legacy,
                        double topKm) {
    const int A = 48;
    double hs[A], ns[A];
    for (int i = 0; i < A; ++i) {
        hs[i] = 60.0 + (topKm - 60.0) * std::pow((double)i / (A - 1), 1.5);
        double ne;
        if (hs[i] <= hm) {
            ne = legacy ? legacyBottom(Nm, hm, B0, B1, hs[i])
                        : iriBottom(Nm, hm, B0, B1, hs[i]);
        } else {
            const double Htop = 60.0 * (1.0 + (hs[i] - hm) / 300.0);
            ne = Nm * std::exp(-(hs[i] - hm) / Htop);
        }
        double n = (std::log10(ne) - 8.0) / 4.5;
        n = n < 0.0 ? 0.0 : (n > 1.0 ? 1.0 : n);
        ns[i] = n;
    }
    double tec = 0.0;
    for (int i = 0; i + 1 < A; ++i)
        tec += 0.5 * (std::pow(10.0, 8.0 + 4.5 * ns[i]) +
                      std::pow(10.0, 8.0 + 4.5 * ns[i + 1])) *
               (hs[i + 1] - hs[i]) * 1000.0;
    return tec / 1.0e16;
}

int main() {
    std::printf("== ratios del bug (legacy/IRI) ==\n");
    LayerProfile p;
    p.NmF2 = 1.24e10f * 7.0f * 7.0f; p.hmF2 = 300.0f;
    p.B0 = 100.0f; p.B1 = 3.0f; p.hasF2 = true;
    const double Nm = p.NmF2, hm = 300.0, B0 = 100.0, B1 = 3.0;
    for (double d : {100.0, 140.0, 160.0, 180.0}) {
        const double h = hm - d;
        const double oldR = legacyBottom(Nm, hm, B0, B1, h) / iriBottom(Nm, hm, B0, B1, h);
        const double newR = f2Bottom(p, (float)h) / iriBottom(Nm, hm, B0, B1, h);
        std::printf("  d=%.0f km: legacy/IRI=%.2f  post/IRI=%.6f\n", d, oldR, newR);
        check("legacy muestra el bug >1.5x", oldR > 1.5);
        check("post-fix coincide con IRI (<1.1x)", newR <= 1.1 && newR >= 0.9);
    }

    std::printf("== monotonicidad B1 en [1,6] ==\n");
    for (double b1 : {1.0, 2.0, 3.0, 4.0, 5.0, 6.0}) {
        LayerProfile q = p; q.B1 = (float)b1;
        bool mono = true;
        float prev = f2Bottom(q, 300.0f);
        for (float h = 298.0f; h >= 60.0f; h -= 2.0f) {
            const float cur = f2Bottom(q, h);
            if (!(cur <= prev)) { mono = false; break; }
            prev = cur;
        }
        char w[64]; std::snprintf(w, sizeof(w), "f2Bottom monotona B1=%.0f", b1);
        check(w, mono);
    }

    std::printf("== noche: Ne(100 km) < 1e10 ==\n");
    {
        LayerProfile q;
        q.NmF2 = 1.24e10f * 5.0f * 5.0f; q.hmF2 = 320.0f;
        q.B0 = 100.0f; q.B1 = 3.0f; q.hasF2 = true;
        const float ne = evalNeTotal(q, 100.0f, -0.5f, 1.0f, nullptr);
        std::printf("  Ne(100)=%.3e\n", (double)ne);
        check("Ne(100) de noche < 1e10", ne < 1.0e10f);
    }

    std::printf("== TEC con la cuadratura pre-registrada ==\n");
    {
        const double oldT = tecColumn(Nm, hm, B0, B1, true, 700.0);
        const double newT = tecColumn(Nm, hm, B0, B1, false, 700.0);
        const double oldB = tecColumn(Nm, hm, B0, B1, true, 300.0);
        const double newB = tecColumn(Nm, hm, B0, B1, false, 300.0);
        std::printf("  60-700 km: legacy=%.3f IRI=%.3f TECU\n", oldT, newT);
        std::printf("  60-300 km (bottomside): legacy=%.3f IRI=%.3f TECU\n", oldB, newB);
        check("60-700: baja >1 TECU", oldT - newT > 1.0);
        check("60-300: baja >1 TECU", oldB - newB > 1.0);
        check("IRI < legacy en ambos rangos", newT < oldT && newB < oldB);
    }

    std::printf("== rama E/D por densidad (foE=0.5 de noche) ==\n");
    {
        LayerProfile q;
        q.NmE = 1.24e10f * 0.5f * 0.5f; q.hasE = true;
        q.NmF2 = 1.24e10f * 5.0f * 5.0f; q.hmF2 = 320.0f;
        q.B0 = 100.0f; q.B1 = 3.0f; q.hasF2 = true;
        for (float h : {80.0f, 110.0f}) {
            int w = -9;
            evalNeTotal(q, h, -0.5f, 1.0f, &w);
            char msg[64]; std::snprintf(msg, sizeof(msg), "h=%.0f winner no-F2", h);
            check(msg, w != 3);
        }
    }

    std::printf("\n%d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail == 0 ? 0 : 1;
}
