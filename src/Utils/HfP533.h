#pragma once

// DW.37 F6: puntos decontrol HF, secante reutilizada y D-RAP declarado.
//
// NO reimplementa la secante: usa hfmath::mFactor (M(D) estilo P.1240)
// y hfmath::hopCountForDistance de Utils/HfMath.h, ya verificados.
// El LUF base es RadioPropagationAdapter::deriveLUF (Sauer-Wilkinson
// simplificado, verificado M7); aqui solo se añade una correccion
// D-RAP PARAMETRICA DECLARADA, no el algoritmo ITU-R oficial.
// fbEs = 1,6*foEs es una convencion declarada, no una medida.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "Utils/HfMath.h"
#include "Data/GiroAdapter.h"

namespace hfp533 {

struct ControlPoint {
    double latDeg = 0.0;
    double lonDeg = 0.0;
    double distanceKm = 0.0;
};

// Interpolacion en gran circulo (declared), con distancia acumulada.
inline std::vector<ControlPoint> controlPoints(double txLat, double txLon,
                                               double rxLat, double rxLon, int n) {
    std::vector<ControlPoint> out;
    if (n < 2) return out;
    const double toRad = 3.14159265358979323846 / 180.0;
    const double p1 = txLat * toRad, l1 = txLon * toRad;
    const double p2 = rxLat * toRad, l2 = rxLon * toRad;
    const double dlon = l2 - l1, dphi = p2 - p1;
    const double a = std::sin(dphi / 2) * std::sin(dphi / 2) +
                     std::cos(p1) * std::cos(p2) * std::sin(dlon / 2) * std::sin(dlon / 2);
    const double d = 2.0 * std::atan2(std::sqrt(a), std::sqrt(std::max(0.0, 1.0 - a)));
    out.reserve(n);
    for (int i = 0; i < n; ++i) {
        const double f = (n == 1) ? 0.0 : (double)i / (n - 1);
        double lat, lon;
        if (d < 1e-9) { lat = p1; lon = l1; }
        else {
            const double A = std::sin((1 - f) * d) / std::sin(d);
            const double B = std::sin(f * d) / std::sin(d);
            const double x = A * std::cos(p1) * std::cos(l1) + B * std::cos(p2) * std::cos(l2);
            const double y = A * std::cos(p1) * std::sin(l1) + B * std::cos(p2) * std::sin(l2);
            const double z = A * std::sin(p1) + B * std::sin(p2);
            lat = std::atan2(z, std::sqrt(x * x + y * y));
            lon = std::atan2(y, x);
        }
        out.push_back({lat / toRad, lon / toRad, f * d * hfmath::kEarthRadiusKm});
    }
    return out;
}

inline double secantMuf(double foF2MHz, double hopKm, double hmF2Km) {
    return foF2MHz * hfmath::mFactor(hmF2Km, hopKm);
}

// DW.63-C3: D-RAP segun documentacion NOAA SWPC (leida y verificada):
//   HAF = 10*log10(F [W/m2]) + 65 MHz en el punto subsolar
//   tabla M1->15, M5->20, X1->25, X5->30 MHz (ajuste +/-2 MHz)
//   atenuacion a otros puntos: (cos chi)^0.75
//   A(f) = (f0/f)^1.5 * A(f0) dB
// HAF es para incidencia VERTICAL; el circuito HF es oblicuo (1/sin(alpha)).
// El SID de deriveLUF NO se duplica aqui: estas funciones son diagnosticas.
inline double hafSubsolarMhz(double xrayFlux) {
    if (!(xrayFlux > 0.0)) return 0.0;
    return std::max(0.0, 10.0 * std::log10(xrayFlux) + 65.0);
}

inline double hafAtZenithMhz(double xrayFlux, double cosChi) {
    return hafSubsolarMhz(xrayFlux) *
           std::pow(std::max(0.0, std::min(1.0, cosChi)), 0.75);
}

inline double attenuationDb(double hafMhz, double freqMHz) {
    if (!(hafMhz > 0.0) || !(freqMHz > 0.0)) return 0.0;
    return std::pow(hafMhz / freqMHz, 1.5);   // A(f0)=1 dB en HAF
}

// DW.65-E1: MUF oblicua de Es. La frecuencia de bloqueo cumple
// fbEs <= foEs; lo que abre 6/10 m es foEs*sec(phi), con phi el angulo
// de incidencia a h=110 km sobre una Tierra esferica de R=6371 km.
// theta = hopKm/R, tan(phi) = R*sin(theta/2) / (R + h - R*cos(theta/2)).
inline double mufEs(double foEsMHz, double hopKm,
                    double hKm = 110.0, double radiusKm = 6371.0) {
    if (!(foEsMHz > 0.0) || !(hopKm > 0.0)) return 0.0;
    // DW.66-F1: horizonte de la capa Es a h km. Mas alla no hay
    // reflexion: devolver 0 en lugar de un numero finito.
    const double hopMax = 2.0 * radiusKm *
                          std::acos(radiusKm / (radiusKm + hKm));
    if (hopKm > hopMax) return 0.0;
    const double theta = hopKm / radiusKm;
    const double half = theta * 0.5;
    const double den = radiusKm + hKm - radiusKm * std::cos(half);
    if (!(den > 0.0)) return 0.0;
    const double tanPhi = radiusKm * std::sin(half) / den;
    return foEsMHz * std::sqrt(1.0 + tanPhi * tanPhi);
}

struct EsSummary {
    int n = 0;
    float foEsMedian = 0.0f;
    float foEsRef = 0.0f;
};

inline EsSummary foEsFbEs(const std::vector<StationSample>& samples) {
    EsSummary s;
    std::vector<float> vals;
    for (const auto& p : samples)
        if (p.valid && !p.stale && std::isfinite(p.foEs) && p.foEs > 0.0f)
            vals.push_back(p.foEs);
    if (vals.empty()) return s;
    std::sort(vals.begin(), vals.end());
    s.n = (int)vals.size();
    s.foEsMedian = vals[vals.size() / 2];
    s.foEsRef = s.foEsMedian;   // DW.66-F1: foEs de referencia (no fbEs)
    return s;
}

// Misma semantica que hfc::bandState (DW.18): open hasta FOT, marginal
// hasta MUF, LUF gatea antes que MUF. No sustituye al bandState del HUD.
struct PathResult {
    bool open = false;         // LUF <= f <= FOT
    bool marginal = false;     // LUF <= f <= MUF (fuera de open)
    bool esSupported = false;  // f <= fbEs (modo Es declarado)
    bool lufGate = false;      // f < LUF -> cerrado por abajo (DW.18)
};

inline PathResult pathOpen(double freqMHz, double luf, double fot, double muf,
                           double foEsRef, double hopKm = 0.0) {
    PathResult r;
    r.lufGate = freqMHz < luf;
    const bool aboveLuf = !r.lufGate;
    r.open = aboveLuf && (freqMHz <= fot);
    r.marginal = aboveLuf && (freqMHz <= muf) && !r.open;
    const double esLimit = hopKm > 0.0 ? mufEs(foEsRef, hopKm) : foEsRef;
    r.esSupported = aboveLuf && (freqMHz <= esLimit);
    return r;
}

}  // namespace hfp533
