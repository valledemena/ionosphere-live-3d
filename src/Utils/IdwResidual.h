#pragma once

// DW.35 F4: IDW de RESIDUO sobre un fondo climatologico ANALITICO.
//
// El fondo NO es un dato medido: es una parametrizacion declarada que
// usa MODIP (irtameval::igrfDip, IGRF-14 NMAX=13, marco Tierra) y el
// cenit solar calculado del UTC. Coeficientes declarados aqui:
//   A(F10.7) = 4.0 + 0.03*(F107-100)   [MHz]
//   g(|modip|) = 1.0 - 0.4*sat(|modip|/90)  // DECRECIENTE (S4)
//   foF2_bg = A * g * (0.30 + 0.70*sqrt(max(0, cos(chi))))
// Fondo EMPIRICO NO VALIDADO (no P.1239); suelo nocturno > 0.
// El residuo observado-fondo se interpola IDW (radio 50 grados, peso de
// fondo debil 0.004 como en giroInterpGrid) y se suma al fondo.
//
// La metrica es leave-one-out sobre las MISMAS estaciones: validacion
// interna, NO un producto operativo ni una medida de exactitud global.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <limits>
#include <vector>

#include "Data/GiroAdapter.h"
#include "Data/IrtamGridEval.h"
#include "Ionosphere/GridLayer.h"
#include "Utils/GridDistance.h"
#include "Utils/GridCoords.h"

namespace idwres {

constexpr float kRadiusDeg = 50.0f;
constexpr float kBgWeight = 0.004f;

inline float declinationDeg(double utcSeconds) {
    std::time_t tt = (std::time_t)utcSeconds;
    std::tm tm{};
#if defined(_WIN32)
    if (gmtime_s(&tm, &tt) != 0) return 0.0f;
#else
    if (gmtime_r(&tt, &tm) == nullptr) return 0.0f;
#endif
    const int doy = tm.tm_yday + 1;
    return 23.44f * (float)std::sin(2.0 * 3.14159265358979323846 * (doy - 81) / 365.0);
}

inline float solarZenithCos(double utcSeconds, double latDeg, double lonDeg) {
    const float dec = declinationDeg(utcSeconds);
    const double daySec = std::fmod(std::max(0.0, utcSeconds), 86400.0);
    const double subsolarLon = 180.0 - daySec / 240.0;   // 15 grados/hora
    const double lat = latDeg * 3.14159265358979323846 / 180.0;
    const double d = dec * 3.14159265358979323846 / 180.0;
    const double h = (lonDeg - subsolarLon) * 3.14159265358979323846 / 180.0;
    const float c = (float)(std::sin(lat) * std::sin(d) +
                            std::cos(lat) * std::cos(d) * std::cos(h));
    return std::max(0.0f, c);
}

inline float modipAt(double latDeg, double lonDeg, double utcSeconds) {
    std::time_t tt = (std::time_t)utcSeconds;
    std::tm tm{};
    double year = 2025.0;
#if defined(_WIN32)
    if (gmtime_s(&tm, &tt) == 0) year = 1900.0 + tm.tm_year + (tm.tm_yday + 1) / 365.0;
#else
    if (gmtime_r(&tt, &tm) != nullptr) year = 1900.0 + tm.tm_year + (tm.tm_yday + 1) / 365.0;
#endif
    double x = 0.0;
    if (!irtameval::igrfDip(latDeg, lonDeg, year, 300.0, x) || !std::isfinite(x)) return 0.0f;
    return (float)x;
}

// Peso empirico decreciente con |MODIP| (cresta ecuatorial > altas lat).
inline float modipWeight(float modipAbsDeg) {
    return 1.0f - 0.4f * std::min(1.0f, std::fabs(modipAbsDeg) / 90.0f);
}

inline float climatologyFoF2(double latDeg, double lonDeg, double utcSeconds, float f107) {
    const float a = 4.0f + 0.03f * (f107 - 100.0f);
    // Cresta ecuatorial diurna > altas latitudes: g DECRECE con |MODIP|.
    const float g = modipWeight(modipAt(latDeg, lonDeg, utcSeconds));
    const float cz = solarZenithCos(utcSeconds, latDeg, lonDeg);
    // Suelo nocturno finito y != 0 (antes sqrt(cosChi) daba 0).
    return a * g * (0.30f + 0.70f * std::sqrt(cz));
}

// Fondo hmF2 empirico para la variante 2 del IDW de residuo.
inline float climatologyHmF2(double latDeg, double lonDeg, double utcSeconds) {
    const float lat = std::fabs((float)latDeg);
    const float cz = solarZenithCos(utcSeconds, latDeg, lonDeg);
    const float t = std::min(1.0f, std::max(0.0f, (cz + 0.12f) / 0.27f));
    return (300.0f + 0.2f * lat) * (1.0f - t) + (250.0f - 0.35f * lat) * t;
}

// Reglas declaradas (DW.35): exclusion de estaciones !valid o stale;
// minimo 3 estaciones para bias/RMSE global y minimo 2 por estrato;
// estrato vacio o por debajo del minimo = NO MEDIBLE (NaN), nunca 0.
// Cortes: |MODIP| < 45 bajo, >= 45 alto; cos(chi) > 0.2 dia, <= 0.2 noche.
struct Metrics {
    int n = 0;
    int nLowModip = 0;
    int nHighModip = 0;
    int nDay = 0;
    int nNight = 0;
    float bias = 0.0f;
    float rmse = 0.0f;
    float rmseLowModip = 0.0f;
    float rmseHighModip = 0.0f;
    float rmseDay = 0.0f;
    float rmseNight = 0.0f;
};

inline Metrics residualMetrics(const std::vector<StationSample>& samples,
                               double utcSeconds, float f107) {
    Metrics m;
    double sum = 0.0, sum2 = 0.0;
    double lo = 0.0, lo2 = 0.0, loN = 0.0;
    double hi = 0.0, hi2 = 0.0, hiN = 0.0;
    double day = 0.0, day2 = 0.0, dayN = 0.0;
    double night = 0.0, night2 = 0.0, nightN = 0.0;
    for (const auto& s : samples) {
        if (!s.valid || s.stale || !(s.foF2 > 0.0f)) continue;
        const float bg = climatologyFoF2(s.latDeg, s.lonDeg, utcSeconds, f107);
        const float e = s.foF2 - bg;
        ++m.n; sum += e; sum2 += e * e;
        if (std::fabs(modipAt(s.latDeg, s.lonDeg, utcSeconds)) < 45.0f) {
            lo += e; lo2 += e * e; ++loN;
        } else {
            hi += e; hi2 += e * e; ++hiN;
        }
        if (solarZenithCos(utcSeconds, s.latDeg, s.lonDeg) > 0.2f) {
            day += e; day2 += e * e; ++dayN;
        } else {
            night += e; night2 += e * e; ++nightN;
        }
    }
    m.nLowModip = (int)loN;
    m.nHighModip = (int)hiN;
    m.nDay = (int)dayN;
    m.nNight = (int)nightN;
    if (m.n >= 3) {
        m.bias = (float)(sum / m.n);
        m.rmse = (float)std::sqrt(std::max(0.0, sum2 / m.n));
    } else {
        m.bias = std::numeric_limits<float>::quiet_NaN();
        m.rmse = std::numeric_limits<float>::quiet_NaN();   // NO MEDIBLE
    }
    auto sq = [](double s2, double n) {
        return n >= 2.0 ? (float)std::sqrt(std::max(0.0, s2 / n))
                        : std::numeric_limits<float>::quiet_NaN();  // NO MEDIBLE
    };
    m.rmseLowModip = sq(lo2, loN);
    m.rmseHighModip = sq(hi2, hiN);
    m.rmseDay = sq(day2, dayN);
    m.rmseNight = sq(night2, nightN);
    return m;
}

inline GridData giroResidualGrid(const std::vector<StationSample>& samples,
                                 double utcSeconds, float f107, int w, int h) {
    GridData g;
    g.width = w; g.height = h;
    g.values.assign(w * h, 0.0f);
    g.timestamp = utcSeconds;
    g.valid = false;
    std::vector<const StationSample*> pts;
    for (const auto& s : samples) if (s.valid && !s.stale && s.foF2 > 0.0f) pts.push_back(&s);
    if (pts.empty() || w <= 0 || h <= 0) return g;

    std::vector<float> resi(pts.size());
    for (size_t i = 0; i < pts.size(); ++i)
        resi[i] = pts[i]->foF2 - climatologyFoF2(pts[i]->latDeg, pts[i]->lonDeg, utcSeconds, f107);

    const float cellLat = 180.0f / h;
    const float cellLon = 360.0f / w;
    for (int latIdx = 0; latIdx < h; ++latIdx) {
        const float lat = (float)gridcoords::gridLat(latIdx, h);
        for (int lonIdx = 0; lonIdx < w; ++lonIdx) {
            const float lon = (float)gridcoords::gridLon(lonIdx, w);
            float wsum = kBgWeight;
            float rsum = 0.0f;
            for (size_t i = 0; i < pts.size(); ++i) {
                const float d = (float)geo::gridDistanceDeg(
                    lat, lon, (double)pts[i]->latDeg, (double)pts[i]->lonDeg);
                if (d > kRadiusDeg) continue;
                const float wt = 1.0f / (1.0f + d * d);
                wsum += wt;
                rsum += wt * resi[i];
            }
            g.values[latIdx * w + lonIdx] = climatologyFoF2(lat, lon, utcSeconds, f107) + rsum / wsum;
        }
    }
    g.valid = true;
    return g;
}

// DW.56-S4: misma maquinaria para hmF2 (var 2), fondo empirico.
inline GridData giroResidualGridVar(const std::vector<StationSample>& samples,
                                    double utcSeconds, float f107, int w, int h,
                                    int var) {
    if (var == 0) return giroResidualGrid(samples, utcSeconds, f107, w, h);
    GridData g;
    g.width = w; g.height = h;
    g.values.assign((size_t)w * h, 0.0f);
    g.timestamp = utcSeconds;
    g.valid = false;
    if (var != 2 || w <= 0 || h <= 0) return g;
    std::vector<const StationSample*> pts;
    for (const auto& s : samples)
        if (s.valid && !s.stale && s.hmF2 > 0.0f) pts.push_back(&s);
    if (pts.empty()) return g;
    std::vector<float> resi(pts.size());
    for (size_t i = 0; i < pts.size(); ++i)
        resi[i] = pts[i]->hmF2 - climatologyHmF2(pts[i]->latDeg, pts[i]->lonDeg, utcSeconds);
    const float cellLat = 180.0f / h, cellLon = 360.0f / w;
    for (int y = 0; y < h; ++y) {
        const float lat = (float)gridcoords::gridLat(y, h);
        for (int x = 0; x < w; ++x) {
            const float lon = (float)gridcoords::gridLon(x, w);
            float wsum = kBgWeight, rsum = 0.0f;
            for (size_t i = 0; i < pts.size(); ++i) {
                const float d = (float)geo::gridDistanceDeg(lat, lon,
                    (double)pts[i]->latDeg, (double)pts[i]->lonDeg);
                if (d > kRadiusDeg) continue;
                const float wt = 1.0f / (1.0f + d * d);
                wsum += wt; rsum += wt * resi[i];
            }
            g.values[(size_t)y * w + x] =
                climatologyHmF2(lat, lon, utcSeconds) + rsum / wsum;
        }
    }
    g.valid = true;
    return g;
}

// DW.63-C4: punto de residuo (sin grid) para interpLayerProfiles, con el
// MISMO fondo y la MISMA metrica que giroResidualGrid: mapa y volumen
// dejan de usar dos climatologias distintas.
inline float residualAt(double lat, double lon,
                        const std::vector<StationSample>& samples,
                        double utcSeconds, float f107) {
    float wsum = kBgWeight, rsum = 0.0f;
    for (const auto& s : samples) {
        if (!s.valid || s.stale || !(s.foF2 > 0.0f)) continue;
        const float d = (float)geo::gridDistanceDeg(lat, lon,
            (double)s.latDeg, (double)s.lonDeg);
        if (d > kRadiusDeg) continue;
        const float wt = 1.0f / (1.0f + d * d);
        wsum += wt;
        rsum += wt * (s.foF2 - climatologyFoF2(s.latDeg, s.lonDeg, utcSeconds, f107));
    }
    return climatologyFoF2(lat, lon, utcSeconds, f107) + rsum / wsum;
}

inline float hmResidualAt(double lat, double lon,
                          const std::vector<StationSample>& samples,
                          double utcSeconds) {
    float wsum = kBgWeight, rsum = 0.0f;
    for (const auto& s : samples) {
        if (!s.valid || s.stale || !(s.hmF2 > 0.0f)) continue;
        const float d = (float)geo::gridDistanceDeg(lat, lon,
            (double)s.latDeg, (double)s.lonDeg);
        if (d > kRadiusDeg) continue;
        const float wt = 1.0f / (1.0f + d * d);
        wsum += wt;
        rsum += wt * (s.hmF2 - climatologyHmF2(s.latDeg, s.lonDeg, utcSeconds));
    }
    return climatologyHmF2(lat, lon, utcSeconds) + rsum / wsum;
}

}  // namespace idwres
