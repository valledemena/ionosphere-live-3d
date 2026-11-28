#pragma once

// DW.36 F5: perfil topside PARAMETRICO inspirado en NeQuick-2 (no el
// Fortran oficial). Coeficientes pineados del plan:
//   g = 0,125 km^-1, r = 100 km
//   z = h - hmF2, s = g*z/(1+g*z/r)
//   Ne(h) = NmF2 * (1+s)^-2 * exp(-s)
//   NmF2 = 1,24e10 * foF2^2  [m^-3] (foF2 en MHz)
// TEC sigue la convencion de DensityVolume.h: 1 TECU = 1e16 el/m^2.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include "Ionosphere/GridLayer.h"   // GridData

namespace topside {

constexpr double kG = 0.125;      // km^-1
constexpr double kR = 100.0;      // km
constexpr double kNmCoef = 1.24e10;
constexpr double kTecu = 1.0e16;

inline double nmF2(double foF2MHz) {
    return kNmCoef * foF2MHz * foF2MHz;
}

inline double topsideNe(double hKm, double foF2MHz, double hmF2Km) {
    const double z = hKm - hmF2Km;
    if (!(z >= 0.0)) return nmF2(foF2MHz);   // z=0 -> NmF2
    const double gz = kG * z;
    const double s = gz / (1.0 + gz / kR);
    return nmF2(foF2MHz) * std::pow(1.0 + s, -2.0) * std::exp(-s);
}

inline double topsideTec(double foF2MHz, double hmF2Km,
                         double hTopKm = 1000.0, double stepKm = 20.0) {
    if (!(foF2MHz > 0.0) || !(hmF2Km > 0.0) || !(stepKm > 0.0) || !(hTopKm > hmF2Km))
        return 0.0;
    const int n = (int)std::floor((hTopKm - hmF2Km) / stepKm);
    if (n < 1) return 0.0;
    double sum = 0.0;
    double hPrev = hmF2Km;
    double nPrev = topsideNe(hPrev, foF2MHz, hmF2Km);
    for (int i = 1; i <= n; ++i) {
        const double h = hmF2Km + i * stepKm;
        const double nv = topsideNe(h, foF2MHz, hmF2Km);
        sum += 0.5 * (nPrev + nv) * (h - hPrev) * 1000.0;   // km -> m
        hPrev = h; nPrev = nv;
    }
    return sum / kTecu;
}

struct Bounds {
    int n = 0;
    int nLow = 0, nMid = 0, nHigh = 0;
    double bias = 0.0;
    double rmse = 0.0;
    double rmseLow = 0.0, rmseMid = 0.0, rmseHigh = 0.0;
};

// Celdas con ambos grids validos. NaN = NO MEDIBLE (minimo 2 celdas).
inline Bounds biasRmseMap(const GridData& model, const GridData& obs) {
    Bounds b;
    if (!model.valid || !obs.valid || model.width <= 0 || model.height <= 0 ||
        model.width != obs.width || model.height != obs.height ||
        (int)model.values.size() < model.width * model.height ||
        (int)obs.values.size() < model.width * model.height) {
        b.bias = std::numeric_limits<double>::quiet_NaN();
        b.rmse = std::numeric_limits<double>::quiet_NaN();
        b.rmseLow = b.rmseMid = b.rmseHigh = std::numeric_limits<double>::quiet_NaN();
        return b;
    }
    double sum = 0.0, sum2 = 0.0;
    double sL = 0.0, sL2 = 0.0, sM = 0.0, sM2 = 0.0, sH = 0.0, sH2 = 0.0;
    for (int latIdx = 0; latIdx < model.height; ++latIdx) {
        const double lat = std::fabs(-90.0 + (latIdx + 0.5) * 180.0 / model.height);
        for (int lonIdx = 0; lonIdx < model.width; ++lonIdx) {
            const std::size_t i = (std::size_t)latIdx * model.width + lonIdx;
            const double m = model.values[i], o = obs.values[i];
            if (!std::isfinite(m) || !std::isfinite(o)) continue;
            const double e = m - o;
            ++b.n; sum += e; sum2 += e * e;
            if (lat < 30.0) { sL += e; sL2 += e * e; ++b.nLow; }
            else if (lat < 60.0) { sM += e; sM2 += e * e; ++b.nMid; }
            else { sH += e; sH2 += e * e; ++b.nHigh; }
        }
    }
    auto rmse = [](double s2, int n) {
        return n >= 2 ? std::sqrt(std::max(0.0, s2 / n))
                      : std::numeric_limits<double>::quiet_NaN();
    };
    if (b.n >= 2) { b.bias = sum / b.n; b.rmse = rmse(sum2, b.n); }
    else { b.bias = std::numeric_limits<double>::quiet_NaN();
           b.rmse = std::numeric_limits<double>::quiet_NaN(); }
    b.rmseLow = rmse(sL2, b.nLow);
    b.rmseMid = rmse(sM2, b.nMid);
    b.rmseHigh = rmse(sH2, b.nHigh);
    return b;
}

}  // namespace topside
