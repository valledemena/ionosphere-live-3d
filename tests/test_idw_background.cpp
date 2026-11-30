// DW.64-R2: experimento de fondo (a-e), leave-one-out real.
#include "Utils/IdwResidual.h"
#include "Utils/IdwInterp.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

static const double kUtc = 1767268800.0;   // fixture S4/S9
static const float kF107 = 100.0f;

// Replica local del residuo de C4 (revertido): mismo fondo y pesos.
// Se usa SOLO en el experimento diagnostico, nunca en produccion.
static double residualLocal(double lat, double lon,
                            const std::vector<StationSample>& samples,
                            double utc, float f107) {
    float wsum = 0.004f, rsum = 0.0f;
    for (const auto& q : samples) {
        if (!q.valid || q.stale || !(q.foF2 > 0.0f)) continue;
        const double dla = (q.latDeg - lat) * 3.141592653589793 / 180.0;
        const double dlo = (q.lonDeg - lon) * 3.141592653589793 / 180.0;
        const double a = std::sin(dla/2)*std::sin(dla/2) +
            std::cos(lat*3.141592653589793/180.0)*std::cos(q.latDeg*3.141592653589793/180.0)*
            std::sin(dlo/2)*std::sin(dlo/2);
        const double d = 2.0 * std::asin(std::min(1.0, std::sqrt(a))) * 180.0 / 3.141592653589793;
        if (d > 50.0) continue;
        const float wt = 1.0f / (1.0f + (float)(d*d));
        wsum += wt;
        rsum += wt * (q.foF2 - idwres::climatologyFoF2(q.latDeg, q.lonDeg, utc, f107));
    }
    return idwres::climatologyFoF2(lat, lon, utc, f107) + rsum / wsum;
}

struct Acc { double s = 0, s2 = 0; int n = 0; };
static void add(Acc& a, double e) { a.s += e; a.s2 += e * e; ++a.n; }
static std::string rmse(const Acc& a) {
    if (a.n < 2) return "NO MEDIBLE";
    return std::to_string(std::sqrt(std::max(0.0, a.s2 / a.n)));
}

int main() {
    std::vector<StationSample> st;
    for (int i = 0; i < 12; ++i) {
        StationSample s;
        s.latDeg = (i < 6) ? -60.0f + (i % 3) * 60.0f : 20.0f + (i % 3) * 20.0f;
        s.lonDeg = -170.0f + (i % 6) * 60.0f;
        s.foF2 = 4.0f + (float)(i % 5);
        s.valid = true;
        st.push_back(s);
    }
    // (e) persistencia: mismo punto 48 h antes (misma hora local exacta),
    // ventana declarada [24h,72h] y hora local +/-1 h.
    std::vector<StationSample> hist;
    for (const auto& s : st) {
        StationSample old = s;
        old.timeUtc = kUtc - 172800.0;      // 48 h, dentro de [24,72]
        old.foF2 = s.foF2 * 0.9f;           // sintetico declarado
        hist.push_back(old);
    }

    Acc aAll,bAll,cAll,dAll,eAll;
    Acc aDay,bDay,cDay,dDay,eDay;
    Acc aNig,bNig,cNig,dNig,eNig;
    Acc aLo,bLo,cLo,dLo,eLo;
    Acc aHi,bHi,cHi,dHi,eHi;

    for (size_t i = 0; i < st.size(); ++i) {
        std::vector<StationSample> train = st;
        train.erase(train.begin() + (long)i);   // leave-one-out real
        std::vector<float> vals;
        for (const auto& q : train) if (q.foF2 > 0.0f) vals.push_back(q.foF2);
        std::sort(vals.begin(), vals.end());
        const double med = vals.empty() ? 0.0 : vals[vals.size() / 2];
        const double bg = idwres::climatologyFoF2(st[i].latDeg, st[i].lonDeg, kUtc, kF107);
        const double c = residualLocal(st[i].latDeg, st[i].lonDeg, train, kUtc, kF107);
        const double d = med + (c - bg);

        double e = std::numeric_limits<double>::quiet_NaN();
        for (const auto& h : hist) {
            if (h.timeUtc != hist[i].timeUtc) continue;   // misma hora local exacta
            const double ageH = kUtc - h.timeUtc;
            if (ageH >= 86400.0 && ageH <= 259200.0) e = h.foF2;
        }
        const double obs = st[i].foF2;
        add(aAll, med - obs); add(bAll, bg - obs); add(cAll, c - obs);
        add(dAll, d - obs); if (std::isfinite(e)) add(eAll, e - obs);
        const bool day = idwres::solarZenithCos(kUtc, st[i].latDeg, st[i].lonDeg) > 0.2f;
        Acc& ad = day ? aDay : aNig; Acc& bd = day ? bDay : bNig;
        Acc& cd = day ? cDay : cNig; Acc& dd = day ? dDay : dNig;
        Acc& ed = day ? eDay : eNig;
        add(ad, med - obs); add(bd, bg - obs); add(cd, c - obs);
        add(dd, d - obs); if (std::isfinite(e)) add(ed, e - obs);
        const bool low = std::fabs(idwres::modipAt(st[i].latDeg, st[i].lonDeg, kUtc)) < 45.0f;
        Acc& al = low ? aLo : aHi; Acc& bl = low ? bLo : bHi;
        Acc& cl = low ? cLo : cHi; Acc& dl = low ? dLo : dHi;
        Acc& el = low ? eLo : eHi;
        add(al, med - obs); add(bl, bg - obs); add(cl, c - obs);
        add(dl, d - obs); if (std::isfinite(e)) add(el, e - obs);
    }

    auto show = [](const char* name, const Acc& a, const Acc& b, const Acc& c,
                   const Acc& d, const Acc& e) {
        std::printf("R2 %-9s n=%2d a=%s b=%s c=%s d=%s e=%s\n", name, a.n,
                    rmse(a).c_str(), rmse(b).c_str(), rmse(c).c_str(),
                    rmse(d).c_str(), rmse(e).c_str());
    };
    show("global", aAll,bAll,cAll,dAll,eAll);
    show("dia", aDay,bDay,cDay,dDay,eDay);
    show("noche", aNig,bNig,cNig,dNig,eNig);
    show("MODIP<45", aLo,bLo,cLo,dLo,eLo);
    show("MODIP>=45", aHi,bHi,cHi,dHi,eHi);

    const bool bgWorse = std::sqrt(bAll.s2 / bAll.n) > std::sqrt(aAll.s2 / aAll.n);
    std::printf("R2 fondo_peor_que_mediana=%d (si 1, problema de climatologia)\n", bgWorse ? 1 : 0);
    std::printf("R2 residualMetrics NO es leave-one-out (declarado)\n");

    // Comprobacion de produccion: S4 dejo idwres en mapa/grid HF.
    auto s4 = idwres::giroResidualGridVar(st, kUtc, kF107, 72, 72, 0);
    auto old = giroInterpGrid(st, 0, 72, 72);
    Acc pOld, pNew;
    for (size_t i = 0; i < st.size(); ++i) {
        const int y = (int)((st[i].latDeg + 90.0) / 180.0 * 72);
        const int x = (int)((st[i].lonDeg + 180.0) / 360.0 * 72);
        add(pOld, old.values[y * 72 + x] - st[i].foF2);
        add(pNew, s4.values[y * 72 + x] - st[i].foF2);
    }
    std::printf("R2 produccion RMSE giroInterp=%.6f idwres=%.6f\n",
                std::sqrt(pOld.s2 / pOld.n), std::sqrt(pNew.s2 / pNew.n));
    return 0;
}
