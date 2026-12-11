#pragma once
// =============================================================================
// FieldLineModel: campo dipolar axial SM (momento -z, IGRF-14 g10<0) + campo
// uniforme efectivo B_eff*z_SM.
// DW.87-DF PR1 + P1-1. Puro, sin GL. MODELO ANALITICO DE PRIMER ORDEN DECLARADO:
// no dato medido, no Tsyganenko, no corrientes de anillo/cola real.
// B_eff no es el IMF; representa compresion agregada tipo Chapman-Ferraro.
// La direccion declarada de B_eff la fija el llamador con C (+1 norte, -1 sur)
// y se escala con |g10|, independiente del signo del dipolo.
// NOTA historica: con la configuracion previa (dipolo +z, C=-1) el dry-run
// 2026-12-04 no produjo lineas openTail. Ver docs/P1-1-PRERREGISTRO-LIGERO.md.
// =============================================================================
#include "Data/ShueMath.h"
#include "Utils/IgrfDipole.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace flmodel {

constexpr double kRE = 6371.0; // km, solo referencia; coords en R_E
constexpr double kB0nT = -29350.0; // g10 IGRF-14 2025.0 (signo incluido), nT * R_E^3
constexpr double kPi = 3.14159265358979323846;

struct TraceResult {
    std::vector<glm::dvec3> pointsSm;
    bool closed = false;   // ambos extremos tocan esfera interna
    bool openTail = false; // algun extremo alcanza cola/límite lejano
    bool hitInner = false;
    bool hitOuter = false;
    bool hitTail = false;
    bool hitNeutral = false; // campo ~0 (separatriz/punto neutro)
    bool ok = false;
};

inline double bEff_nT(float bzNT, float dpNPa, double C = 1.0) {
    const double r0 = (double)shuemath::r0(bzNT, dpNPa);
    if (!(r0 > 0.1) || !std::isfinite(r0)) return 0.0;
    // C es la direccion declarada del campo uniforme (+1 norte / -1 sur).
    // |kB0nT| desacopla C del signo del dipolo (P1-1): C no hereda el signo de g10.
    return C * std::fabs(kB0nT) / (r0 * r0 * r0);
}

// Dipolo axial en SM (eje z; momento -z, g10<0: el campo entra por el polo norte).
// B en nT, r en R_E.
// B = (B0/r^5) * (3*x*z, 3*y*z, 2*z^2 - x^2 - y^2)
inline glm::dvec3 dipoleFieldSm(const glm::dvec3& pSm) {
    const double x = pSm.x, y = pSm.y, z = pSm.z;
    const double r2 = x*x + y*y + z*z;
    if (!(r2 > 1e-12) || !std::isfinite(r2)) return glm::dvec3(0.0);
    const double r = std::sqrt(r2);
    const double r5 = r2 * r2 * r;
    if (!(r5 > 1e-18) || !std::isfinite(r5)) return glm::dvec3(0.0);
    const double f = kB0nT / r5;
    return f * glm::dvec3(3.0*x*z, 3.0*y*z, 2.0*z*z - x*x - y*y);
}

inline glm::dvec3 uniformEffFieldSm(double bEff) {
    return glm::dvec3(0.0, 0.0, bEff);
}

inline glm::dvec3 totalFieldSm(const glm::dvec3& pSm, double bEff) {
    return dipoleFieldSm(pSm) + uniformEffFieldSm(bEff);
}

inline glm::dvec3 fieldDir(const glm::dvec3& pSm, double bEff) {
    const glm::dvec3 b = totalFieldSm(pSm, bEff);
    const double m = glm::length(b);
    if (!(m > 1e-15) || !std::isfinite(m)) return glm::dvec3(0.0);
    return b / m;
}

struct TraceOpts {
    double ds = 0.05;        // R_E
    int maxSteps = 2000;
    double rMin = 1.02;      // R_E, superficie interna
    double rMax = 25.0;      // R_E
    double xTail = -40.0;    // R_E, cola
};

inline bool stopReason(const glm::dvec3& p, const TraceOpts& o,
                       bool& inner, bool& outer, bool& tail) {
    const double r = glm::length(p);
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) || !std::isfinite(r)) {
        outer = true; return true;
    }
    if (r < o.rMin) { inner = true; return true; }
    if (r > o.rMax) { outer = true; return true; }
    if (p.x < o.xTail) { tail = true; return true; }
    return false;
}

// Traza en una direccion (sign = +1 sigue B, -1 contra B).
inline void traceDir(const glm::dvec3& seed, double bEff, double sign,
                     const TraceOpts& o, std::vector<glm::dvec3>& out,
                     bool& inner, bool& outer, bool& tail, bool& neutral) {
    glm::dvec3 p = seed;
    for (int i = 0; i < o.maxSteps; ++i) {
        const glm::dvec3 d1 = fieldDir(p, bEff);
        if (glm::length(d1) < 1e-15) { neutral = true; return; }
        const glm::dvec3 pm = p + sign * o.ds * 0.5 * d1;
        const glm::dvec3 d2 = fieldDir(pm, bEff);
        if (glm::length(d2) < 1e-15) { neutral = true; return; }
        p = p + sign * o.ds * d2;
        out.push_back(p);
        if (stopReason(p, o, inner, outer, tail)) return;
    }
    outer = true; // max steps => tratar como limite
}

inline TraceResult traceFieldLine(const glm::dvec3& seedSm, double bEff,
                                  const TraceOpts& o = TraceOpts{}) {
    TraceResult res;
    if (!(o.ds > 1e-6 && o.ds < 5.0) || o.maxSteps < 1 || o.maxSteps > 200000) return res;
    const double r0 = glm::length(seedSm);
    if (!(r0 > 0.0) || !std::isfinite(r0)) return res;

    std::vector<glm::dvec3> fwd, bwd;
    fwd.reserve((size_t)o.maxSteps);
    bwd.reserve((size_t)o.maxSteps);
    bool inF=false, outF=false, tailF=false, neuF=false;
    bool inB=false, outB=false, tailB=false, neuB=false;
    traceDir(seedSm, bEff, +1.0, o, fwd, inF, outF, tailF, neuF);
    traceDir(seedSm, bEff, -1.0, o, bwd, inB, outB, tailB, neuB);

    res.pointsSm.clear();
    res.pointsSm.reserve(bwd.size() + 1 + fwd.size());
    for (auto it = bwd.rbegin(); it != bwd.rend(); ++it) res.pointsSm.push_back(*it);
    res.pointsSm.push_back(seedSm);
    for (const auto& p : fwd) res.pointsSm.push_back(p);

    res.hitInner = inF || inB;
    res.hitOuter = outF || outB;
    res.hitTail = tailF || tailB;
    res.hitNeutral = neuF || neuB;
    res.closed = inF && inB;
    res.openTail = (tailF || tailB) && !(inF && inB);
    res.ok = !res.pointsSm.empty();
    return res;
}

} // namespace flmodel
