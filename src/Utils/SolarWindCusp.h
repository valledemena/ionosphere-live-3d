#pragma once
// =============================================================================
// SolarWindCusp: captura parametrizada en el cusp (DW.68-P1).
// Header puro, sin GL. MODELO PARAMETRICO DECLARADO: Lambda0 y k no son
// un ajuste publicado; f_cap es cualitativo (EOS: pequena fracion).
// P1 solo decide captura y pie declarado; el trazado campo-alineado es P2.
// =============================================================================
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>

namespace cusp {

constexpr float kLambda0 = 78.0f;      // MLAT, modelo declarado
constexpr float kK = 0.8f;             // grados por nT, modelo declarado
constexpr float kFcap = 0.02f;         // fraccion declarada ~2%
constexpr float kWidthNorthH = 2.1f;   // Newell 1989 (verificado P0)
constexpr float kWidthSouthH = 2.8f;   // Newell 1989 (verificado P0)
constexpr float kMlatHalf = 0.5f;      // tolerancia pre-registrada MLAT +-0.5 grados
constexpr float kMltTolH = 0.25f;      // tolerancia pre-registrada MLT +-0.25 h

inline float cuspCenterMlat(float bzNT) {
    return kLambda0 - kK * std::max(0.0f, -bzNT);
}
inline float cuspWindowMltHours(float bzNT) {
    return bzNT < 0.0f ? kWidthSouthH : kWidthNorthH;
}

struct MagFrame {
    glm::vec3 m, u, v;
};
inline MagFrame magneticFrame(const glm::vec3& dipoleAxis) {
    MagFrame f;
    f.m = glm::normalize(dipoleAxis);
    // A-F6: evitar discontinuidad en |m.z|==0.9; elegir ref menos paralelo.
    glm::vec3 zref(0.0f, 0.0f, 1.0f);
    glm::vec3 u = glm::cross(f.m, zref);
    if (glm::dot(u, u) < 1e-12f) {
        zref = glm::vec3(1.0f, 0.0f, 0.0f);
        u = glm::cross(f.m, zref);
        if (glm::dot(u, u) < 1e-12f) {
            zref = glm::vec3(0.0f, 1.0f, 0.0f);
            u = glm::cross(f.m, zref);
        }
    }
    f.u = glm::normalize(u);
    f.v = glm::cross(f.m, f.u);
    return f;
}

// Pie declarado del cusp: MLAT=Lambda_c, MLT=12 h por construccion.
// DW.74-DB: usa marco magnetico y sunDir vivos (corrige D1: sun hardcodeado).
// Con sun=(1,0,0) y eje IGRF2025, resultado identico al anterior.
inline glm::vec3 footPoint(float mlatDeg, const MagFrame& f, const glm::vec3& sunDir) {
    const float a = glm::radians(mlatDeg);
    glm::vec3 proj = sunDir - glm::dot(sunDir, f.m) * f.m;
    const float proj2 = glm::dot(proj, proj);
    const glm::vec3 east = (proj2 > 1e-12f) ? (proj / std::sqrt(proj2)) : f.u;
    return glm::normalize(std::sin(a) * f.m + std::cos(a) * east);
}

// MLT con mediodia a 12 h (+12 antes de wrap24, veredicto P1 v4).
inline void magneticCoords(const glm::vec3& p, const MagFrame& f,
                           const glm::vec3& sunDir,
                           float& mlatDeg, float& mltHours) {
    const glm::vec3 ph = glm::normalize(p);
    mlatDeg = glm::degrees(std::asin(std::max(-1.0f, std::min(1.0f,
        glm::dot(ph, f.m)))));
    const float sunA = std::atan2(glm::dot(sunDir, f.v), glm::dot(sunDir, f.u));
    const float pA = std::atan2(glm::dot(ph, f.v), glm::dot(ph, f.u));
    float t = (pA - sunA) * 12.0f / 3.14159265358979323846f + 12.0f;
    t = std::fmod(t, 24.0f);
    if (t < 0.0f) t += 24.0f;
    mltHours = t;
}

inline bool shueValid(float bzNT, float dpNPa) {
    return bzNT > -18.0f && bzNT < 15.0f &&
           dpNPa > 0.5f && dpNPa < 8.5f;
}

}  // namespace cusp
