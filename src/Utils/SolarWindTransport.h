#pragma once
// =============================================================================
// SolarWindTransport (DW.69-P2): transporte campo-alineado.
// PURO, sin GL. MODELO PARAMETRICO DECLARADO, no dato medido.
// Dipolo IGRF-14 grado 1 (epoch 2025.0 congelado, src/Utils/IgrfDipole.h);
// sin magnitud B(r), sin MHD, sin reconexion, sin inyeccion nocturna.
// Conversion de marcos explicita (GMST + GSE->GSM X + GSM->SM Y); ver
// pre-registro docs/DW.69-P2-PRERREGISTRO.md (v3 CONFORME).
// =============================================================================
#include <glm/glm.hpp>
#include <cmath>
#include <vector>

namespace swt {

constexpr double kREkm = 6371.0;        // 1 R_E
constexpr double kHFootKm = 120.0;      // pie pinneado (rejilla 100/120/300)
constexpr double kHFootMinKm = 100.0;
constexpr double kHFootMaxKm = 300.0;
constexpr double kTolDeg = 0.5;         // tolerancia pre-registrada
constexpr double kRTolKm = 1.0;         // tolerancia pre-registrada
constexpr double kVTolRel = 1e-3;       // tolerancia pre-registrada
constexpr double kVEntryKmS = 400.0;    // fixture pinneado
constexpr double kPi = 3.14159265358979323846;
// NOTA: la exageracion visual x60 del rio NO se lee ni se usa aqui (oro C4).

inline double clampd(double v, double lo, double hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
inline double deg2rad(double d) { return d * kPi / 180.0; }
inline double rad2deg(double r) { return r * 180.0 / kPi; }

// ---------------- rotaciones rectas ----------------
// Rx(theta): (x, c*y - s*z, s*y + c*z)
inline glm::dvec3 rotX(const glm::dvec3& v, double a) {
    const double c = std::cos(a), s = std::sin(a);
    return glm::dvec3(v.x, c * v.y - s * v.z, s * v.y + c * v.z);
}
inline glm::dvec3 rotXInv(const glm::dvec3& v, double a) { return rotX(v, -a); }
// Ry(theta) derecha sobre +Y: x' = c*x + s*z ; z' = -s*x + c*z
inline glm::dvec3 rotY(const glm::dvec3& v, double a) {
    const double c = std::cos(a), s = std::sin(a);
    return glm::dvec3(c * v.x + s * v.z, v.y, -s * v.x + c * v.z);
}
inline glm::dvec3 rotYInv(const glm::dvec3& v, double a) { return rotY(v, -a); }
// Rz(theta): (c*x - s*y, s*x + c*y, z)
inline glm::dvec3 rotZ(const glm::dvec3& v, double a) {
    const double c = std::cos(a), s = std::sin(a);
    return glm::dvec3(c * v.x - s * v.y, s * v.x + c * v.y, v.z);
}
inline glm::dvec3 rotZInv(const glm::dvec3& v, double a) { return rotZ(v, -a); }

// ---------------- conversion de marcos ----------------
// Tierra (ECEF) <-> inercial via GMST (rotacion +Z). gmst se pasa in;
// caller usa orbitprop::gmstRad(utc). (SolarPosition -> GSE: ver test.)
inline glm::dvec3 tierraToInertial(const glm::dvec3& vTierra, double gmstRad) {
    return rotZ(vTierra, gmstRad);
}
inline glm::dvec3 inertialToTierra(const glm::dvec3& vInertial, double gmstRad) {
    return rotZInv(vInertial, gmstRad);
}

// alpha GSE->GSM about X: pone el dipolo en XZ anulando m_gsm.y.
inline double gsmAlphaX(const glm::dvec3& mGse) {
    return std::atan2(mGse.y, mGse.z);   // Rx(alpha) anula y
}
inline glm::dvec3 gseToGsm(const glm::dvec3& vGse, double alpha) {
    return rotX(vGse, alpha);
}
inline glm::dvec3 gsmToGse(const glm::dvec3& vGsm, double alpha) {
    return rotXInv(vGsm, alpha);
}
// psi GSM->SM about Y (SIGNO CORREGIDO P2 v3): anula m_sm.x, SM Z=dipolo.
inline double gsmToSmPsiY(const glm::dvec3& mGsm) {
    return std::atan2(-mGsm.x, mGsm.z);  // tan = -x/z
}
inline glm::dvec3 gsmToSm(const glm::dvec3& vGsm, double psi) {
    return rotY(vGsm, psi);
}
inline glm::dvec3 smToGsm(const glm::dvec3& vSm, double psi) {
    return rotYInv(vSm, psi);
}

// Base SM ortonormal en marco TIERRA: z = dipolo; x sunward perp m; y=z x x.
struct Frame { glm::dvec3 x, y, z; };
inline Frame smFrameTierra(const glm::dvec3& mTierra, const glm::dvec3& sunDirTierra) {
    Frame f;
    f.z = glm::normalize(mTierra);
    glm::dvec3 sun = sunDirTierra;
    const double sl = glm::length(sun);
    sun = (sl > 1e-12) ? sun / sl : glm::dvec3(1, 0, 0);
    glm::dvec3 x = sun - glm::dot(sun, f.z) * f.z;
    const double xl = glm::length(x);
    if (xl > 1e-12) {
        f.x = x / xl;
    } else {
        // P2-1: cross(f.z, Z) ~ 0 si el eje dipolar es ~ paralelo a
        // +-Z_Tierra => normalize(0) = NaN. Esquema multi-candidato de
        // cusp::magneticFrame (A-F6): referencia menos paralela.
        glm::dvec3 zref(0.0, 0.0, 1.0);
        glm::dvec3 u = glm::cross(f.z, zref);
        if (glm::dot(u, u) < 1e-24) {
            zref = glm::dvec3(1.0, 0.0, 0.0);
            u = glm::cross(f.z, zref);
            if (glm::dot(u, u) < 1e-24) {
                zref = glm::dvec3(0.0, 1.0, 0.0);
                u = glm::cross(f.z, zref);
            }
        }
        f.x = glm::normalize(u);
    }
    f.y = glm::cross(f.z, f.x);
    return f;
}
inline glm::dvec3 toFrame(const Frame& f, const glm::dvec3& p) {
    return glm::dvec3(glm::dot(p, f.x), glm::dot(p, f.y), glm::dot(p, f.z));
}
inline glm::dvec3 fromFrame(const Frame& f, const glm::dvec3& p) {
    return p.x * f.x + p.y * f.y + p.z * f.z;
}

// ---------------- transporte campo-alineado (SM, dipolo grado1) ----------
// L = 1/cos^2(lambda) ; r = L*cos^2(lambda) ; SM Z=dipolo. Sin B(r).
struct FootResult {
    bool measurable = false;     // NO MEDIBLE si false
    glm::dvec3 footSm = glm::dvec3(0.0);     // pie en SM (R_E)
    glm::dvec3 footTierra = glm::dvec3(0.0); // pie en Tierra (R_E)
    double hFootKm = kHFootKm;
    double magneticLatDeg = 0.0; // lambda magnética del pie (separada)
    double L = 0.0;              // shell, se conserva
    double rFootRE = 0.0;
    // salida geografica (Tierra, no se mezcla con lambda magnetica)
    double geoLatDeg = 0.0;
    double geoLonDeg = 0.0;
    double geoAltKm = 0.0;
    // velocidad conservada (declarada): |v_foot| = |v_entry|; sin E-field
    glm::dvec3 vFoot = glm::dvec3(0.0);
    double speedInKmS = 0.0;
    double speedOutKmS = 0.0;
};

inline double magneticLatDeg(const glm::dvec3& pSm) {
    const double r = glm::length(pSm);
    if (r <= 1e-12) return 0.0;
    return rad2deg(std::asin(clampd(pSm.z / r, -1.0, 1.0)));
}

// p_entry en SM (R_E) sobre/derivado de una linea dipolar; hFootKm pie.
inline FootResult transportToFoot(const glm::dvec3& pEntrySm,
                                  const glm::dvec3& vEntryKmS,
                                  double hFootKm,
                                  const Frame* smToTierra = nullptr,
                                  const glm::dvec3* geoCenterTierra = nullptr) {
    FootResult out;
    out.hFootKm = hFootKm;
    // pie en rango pre-registrado
    if (!(hFootKm >= kHFootMinKm && hFootKm <= kHFootMaxKm)) return out;

    const double rE = glm::length(pEntrySm);
    if (!(rE > 1e-9) || !std::isfinite(rE)) return out;

    const double lambdaE = std::asin(clampd(pEntrySm.z / rE, -1.0, 1.0));
    const double cosE = std::cos(lambdaE);
    const double cos2E = cosE * cosE;
    if (!(cos2E > 1e-12)) return out;                 // polo: cos^2 -> 0

    const double L = rE / cos2E;                       // L = 1/cos^2(lambda)
    if (!(L > 0.0) || !std::isfinite(L)) return out;

    const double rFootRE = (kREkm + hFootKm) / kREkm;  // pie 100-300 km
    // precondiciones L: cos^2 lambda_foot = r_foot/L <=1, r_foot<=L, >0
    const double cos2F = rFootRE / L;
    if (!(cos2F > 1e-12 && cos2F <= 1.0 + 1e-9)) return out;   // NO MEDIBLE
    if (!(rFootRE <= L + 1e-9)) return out;                    // r_foot<=L
    const double cosF = std::sqrt(clampd(cos2F, 0.0, 1.0));
    // A-F1: preservar hemisferio de pEntrySm (lambdaE con signo).
    const double lambdaFmag = std::acos(cosF);                // [0,pi/2]
    const double lambdaF = std::copysign(lambdaFmag, lambdaE);

    const double phi = std::atan2(pEntrySm.y, pEntrySm.x);     // meridiano conservado
    glm::dvec3 footSm = rFootRE * glm::dvec3(cosF * std::cos(phi),
                                             cosF * std::sin(phi),
                                             std::sin(lambdaF));
    // verificacion interna r=Lcos^2: L conservada
    const double rF = glm::length(footSm);
    const double lambdaFcheck = std::asin(clampd(footSm.z / rF, -1.0, 1.0));
    const double Lcheck = rF / (std::cos(lambdaFcheck) * std::cos(lambdaFcheck));
    if (std::fabs(Lcheck - L) > 1e-6 * (1.0 + L)) return out;   // no campo-alineado

    out.measurable = true;
    out.footSm = footSm;
    out.magneticLatDeg = rad2deg(lambdaF);
    out.L = L;
    out.rFootRE = rF;

    // conversion GSM->Tierra->geografico (explicita; frame provisto)
    glm::dvec3 footTierra = footSm;
    if (smToTierra) footTierra = fromFrame(*smToTierra, footSm);
    out.footTierra = footTierra;
    const double rk = glm::length(footTierra);
    const glm::dvec3 base = geoCenterTierra ? *geoCenterTierra : glm::dvec3(0.0);
    const glm::dvec3 rel = footTierra - base;
    const double rg = glm::length(rel);
    out.geoLatDeg = (rg > 1e-12) ? rad2deg(std::asin(clampd(rel.z / rg, -1.0, 1.0))) : 0.0;
    out.geoLonDeg = (rg > 1e-12) ? rad2deg(std::atan2(rel.y, rel.x)) : 0.0;
    out.geoAltKm = (rk - 1.0) * kREkm;                 // honesto; ~hFootKm
    // velocidad conservada (declarada): sin perdida; no se usa la exageracion x60
    out.speedInKmS = glm::length(vEntryKmS);
    out.speedOutKmS = out.speedInKmS;                  // |v_foot|=|v_entry|
    out.vFoot = vEntryKmS;                             // sin E-field; NO guiding-center
    return out;
}

// DW.86: l?nea de campo dipolar param?trica (modelo), no trayectoria cin?tica medida.
// Muestreo determinista en SM: r = L*cos^2(lambda), phi constante, lambda E->F.
struct FieldLineSample {
    std::vector<glm::dvec3> pointsSm;  // N+1 puntos, SM
    bool measurable = false;
};

inline FieldLineSample sampleDipoleFieldLine(const glm::dvec3& pEntrySm,
                                             const glm::dvec3& footSm,
                                             double L, int segments = 24,
                                             double tol = 1e-6) {
    FieldLineSample out;
    if (!(segments >= 1 && segments <= 256)) return out;
    if (!(L > 0.0) || !std::isfinite(L) || !(tol > 0.0) || !std::isfinite(tol)) return out;
    const double rE = glm::length(pEntrySm);
    const double rF = glm::length(footSm);
    if (!(rE > 1e-9) || !(rF > 1e-9) || !std::isfinite(rE) || !std::isfinite(rF)) return out;
    const double lambdaE = std::asin(clampd(pEntrySm.z / rE, -1.0, 1.0));
    const double lambdaF = std::asin(clampd(footSm.z / rF, -1.0, 1.0));
    const double cosE = std::cos(lambdaE);
    const double cosF = std::cos(lambdaF);
    if (!(cosE * cosE > 1e-12) || !(cosF * cosF > 1e-12)) return out;
    const double phiE = std::atan2(pEntrySm.y, pEntrySm.x);
    const double phiF = std::atan2(footSm.y, footSm.x);
    auto angDiff = [](double a, double b) {
        double d = std::fmod(a - b + kPi, 2.0 * kPi);
        if (d < 0.0) d += 2.0 * kPi;
        return std::fabs(d - kPi);
    };
    if (angDiff(phiE, phiF) > tol * 1000.0) return out; // C1: mismo meridiano (tol angular)
    const double rEexpected = L * cosE * cosE;
    const double rFexpected = L * cosF * cosF;
    if (std::fabs(rE - rEexpected) > tol * (1.0 + L)) return out; // C1/C4
    if (std::fabs(rF - rFexpected) > tol * (1.0 + L)) return out; // C1/C4
    const double phi = phiE;
    out.pointsSm.reserve(static_cast<size_t>(segments) + 1);
    for (int i = 0; i <= segments; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(segments);
        const double lambda = lambdaE + (lambdaF - lambdaE) * t;
        const double c = std::cos(lambda);
        const double r = L * c * c;
        if (!(r > 0.0) || !std::isfinite(r)) return FieldLineSample{};
        glm::dvec3 p(r * c * std::cos(phi), r * c * std::sin(phi), r * std::sin(lambda));
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) return FieldLineSample{};
        out.pointsSm.push_back(p);
    }
    out.measurable = (out.pointsSm.size() == static_cast<size_t>(segments) + 1);
    return out;
}

}  // namespace swt
