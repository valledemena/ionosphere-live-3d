#pragma once
// =============================================================================
// TopsideProfile: perfil topside NeQuick-2 parametrizado, SIN GridLayer (puro).
// DW.55-S3: g y r son ADIMENSIONALES; H0 (km) es la escala que faltaba.
//   H(z) = H0 * (1 + kR*kG*z / (kR*H0 + kG*z))
//   Ne(z) = NmF2 * 4*e / (1+e)^2 ,  e = exp(-z/H)
// =============================================================================
#include <cmath>

namespace topside {

constexpr double kG = 0.125;          // adimensional
constexpr double kR = 100.0;          // adimensional
constexpr double kH0 = 70.0;          // km (parametrizable)
constexpr double kNmCoef = 1.24e10;   // m^-3 / MHz^2
constexpr double kTecu = 1.0e16;      // el/m^2 por TECU
constexpr double kTopKm = 20000.0;    // limite superior del TEC modelo

inline double nmF2(double foF2MHz) { return kNmCoef * foF2MHz * foF2MHz; }

inline double scaleHeight(double z, double H0 = kH0) {
    if (z <= 0.0) return H0;
    return H0 * (1.0 + kR * kG * z / (kR * H0 + kG * z));
}

inline double topsideNeFromNm(double NmF2, double z, double H0 = kH0) {
    if (z <= 0.0) return NmF2;
    const double e = std::exp(-z / scaleHeight(z, H0));
    return NmF2 * 4.0 * e / ((1.0 + e) * (1.0 + e));
}

inline double topsideNe(double hKm, double foF2MHz, double hmF2Km,
                        double H0 = kH0) {
    return topsideNeFromNm(nmF2(foF2MHz), hKm - hmF2Km, H0);
}

// Integra Ne desde hStartKm hasta hTopKm (step trapezoidal, km -> m).
// P2-15: el resto parcial (hTop - hStart no multiple de stepKm) se integra
// con un trapecio final; antes se descartaba (y si el rango total era
// menor que stepKm, devolvia 0 entero).
inline double topsideTecSegment(double NmF2, double hmF2Km, double hStartKm,
                                double hTopKm, double stepKm = 20.0,
                                double H0 = kH0) {
    if (!(NmF2 > 0.0) || !(hmF2Km > 0.0) || !(stepKm > 0.0) ||
        !(hTopKm > hStartKm) || !(hStartKm >= hmF2Km))
        return 0.0;
    const double span = hTopKm - hStartKm;
    const int n = (int)std::floor(span / stepKm);
    if (n < 1) {
        // P2-15: rango menor que un paso: un unico trapecio completo.
        const double n0 = topsideNeFromNm(NmF2, hStartKm - hmF2Km, H0);
        const double n1 = topsideNeFromNm(NmF2, hTopKm - hmF2Km, H0);
        return 0.5 * (n0 + n1) * span * 1000.0 / kTecu;
    }
    double sum = 0.0, hPrev = hStartKm;
    double nPrev = topsideNeFromNm(NmF2, hPrev - hmF2Km, H0);
    for (int i = 1; i <= n; ++i) {
        const double h = hStartKm + i * stepKm;
        const double nv = topsideNeFromNm(NmF2, h - hmF2Km, H0);
        sum += 0.5 * (nPrev + nv) * (h - hPrev) * 1000.0;
        hPrev = h; nPrev = nv;
    }
    // P2-15: resto parcial [hStart + n*step, hTop] con trapecio final.
    if (hPrev < hTopKm) {
        const double nv = topsideNeFromNm(NmF2, hTopKm - hmF2Km, H0);
        sum += 0.5 * (nPrev + nv) * (hTopKm - hPrev) * 1000.0;
    }
    return sum / kTecu;
}

inline double topsideTec(double foF2MHz, double hmF2Km,
                         double hTopKm = kTopKm, double stepKm = 20.0,
                         double H0 = kH0) {
    if (!(foF2MHz > 0.0)) return 0.0;
    return topsideTecSegment(nmF2(foF2MHz), hmF2Km, hmF2Km, hTopKm, stepKm, H0);
}

}  // namespace topside
