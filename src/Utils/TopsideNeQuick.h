#pragma once

#include "TopsideProfile.h"          // perfil unico (puro)
#include "Ionosphere/GridLayer.h"    // GridData

// DW.36 F5 / DW.55-S3: mapa bias/RMSE (GridData). El perfil topside
// vive en TopsideProfile.h (puro, sin GridLayer) y es la unica fuente.
namespace topside {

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
