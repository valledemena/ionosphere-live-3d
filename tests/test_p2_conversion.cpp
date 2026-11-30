// DW.69-P2: conversion numerica GMST + SolarPosition + GSE->GSM->SM.
#include "Utils/SolarWindTransport.h"
#include "Utils/IgrfDipole.h"
#include "Data/OrbitProp.h"
#include "Utils/SolarPosition.h"
#include <cmath>
#include <cstdio>

static int fail = 0;
static void check(const char* w, bool ok) { if (!ok) ++fail; std::printf("  %-72s [%s]\n", w, ok ? "OK" : "FAIL"); }

int main() {
    using glm::dvec3;
    const double epoch = 1767268800.0;  // 2026-01-01T12:00Z pinneado
    // GMST real (orbitprop::gmstRad, Vallado 3-45) finito, en [0,2pi)
    const double gmst = orbitprop::gmstRad(epoch);
    check("gmstRad finito en [0,2pi)", std::isfinite(gmst) && gmst >= 0.0 && gmst < 2.0 * swt::kPi);
    // sunDir Earth-fixed real; normalizado
    glm::vec3 sunF = SolarPosition::getDirection(epoch);
    dvec3 sunTierra(sunF.x, sunF.y, sunF.z);
    check("SolarPosition::getDirection normalizado", std::fabs(glm::length(sunTierra) - 1.0) < 1e-5);
    // Tierra->inercial GMST roundtrip
    dvec3 q(0.3, -0.4, 0.5);
    check("GMST roundtrip Tierra->inercial->Tierra",
          glm::length(swt::inertialToTierra(swt::tierraToInertial(q, gmst), gmst) - q) < 1e-12);
    // sunDir inercial via GMST + Tierra sun (ruta declarada; NO VERIFICADO end-to-end GSE)
    dvec3 sunInertial = swt::tierraToInertial(sunTierra, gmst);
    check("sunDir inercial normalizado", std::fabs(glm::length(sunInertial) - 1.0) < 1e-5);
    // dipolo IGRF14 grado1 Tierra (congelado epoch2025, indep GMST epoch pinneado)
    glm::vec3 axisT = igrfdip::dipoleAxisEngine2025();
    dvec3 mTierra(axisT.x, axisT.y, axisT.z);
    // SM frame en Tierra; z=dipolo; roundtrip
    swt::Frame f = swt::smFrameTierra(mTierra, sunTierra);
    check("SM Z = dipolo", glm::length(f.z - glm::normalize(mTierra)) < 1e-6);
    check("SM frame ortonormal", std::fabs(glm::dot(f.x, f.z)) < 1e-9 && std::fabs(glm::length(f.x) - 1.0) < 1e-9);
    check("SM toFrame/fromFrame roundtrip", glm::length(swt::fromFrame(f, swt::toFrame(f, q)) - q) < 1e-9);
    // C1/C2 sobre dipolo real convertido a inercial->GSE: verificar numericamente
    dvec3 mInertial = swt::tierraToInertial(mTierra, gmst);
    // pin sunDir_gse=(1,0,0) para pipeline puro GSE->GSM->SM (C1+C2 numerico)
    dvec3 mGse = mInertial;  // NOTA: GSE pole pinneado; NO VERIFICADO end-to-end
    double alpha = swt::gsmAlphaX(mGse);
    dvec3 mGsm = swt::gseToGsm(mGse, alpha);
    check("C1 |m_gsm.y|<=0.5g", std::fabs(swt::rad2deg(mGsm.y)) <= swt::kTolDeg);
    double psi = swt::gsmToSmPsiY(mGsm);
    dvec3 mSm = swt::gsmToSm(mGsm, psi);
    check("C2 m_sm(0,0,1)", std::fabs(mSm.x) < 1e-3 && std::fabs(mSm.y) < 1e-3 && mSm.z >= 1.0 - 1e-3);
    // honestidad impresa
    std::printf("  measured: gmst=%.6f alpha=%.6f psi=%.6f (numericos; no se afirma P0-numero)\n",
                gmst, alpha, psi);
    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
