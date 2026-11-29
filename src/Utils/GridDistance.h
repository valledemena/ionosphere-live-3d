#pragma once
// DW.56-S4: una sola implementación de distancia angular (grados),
// sin GL. `havDeg` queda como alias para los tests existentes.
#include <algorithm>
#include <cmath>

namespace geo {

inline double gridDistanceDeg(double la1, double lo1, double la2, double lo2) {
    const double kPi = 3.14159265358979323846;
    const double d2r = kPi / 180.0;
    const double dla = (la2 - la1) * d2r, dlo = (lo2 - lo1) * d2r;
    const double a = std::sin(dla / 2.0) * std::sin(dla / 2.0) +
                     std::cos(la1 * d2r) * std::cos(la2 * d2r) *
                     std::sin(dlo / 2.0) * std::sin(dlo / 2.0);
    return 2.0 * std::asin(std::min(1.0, std::sqrt(a))) / d2r;
}

inline double havDeg(double la1, double lo1, double la2, double lo2) {
    return gridDistanceDeg(la1, lo1, la2, lo2);
}

}  // namespace geo
