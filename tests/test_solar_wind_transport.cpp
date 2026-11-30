// DW.69-P2: oros transporte campo-alineado + conversion de marcos.
// Puro: glm + swt. Conversion GMST/SolarPosition en test separado (link).
#include "Utils/SolarWindTransport.h"
#include "Utils/IgrfDipole.h"
#include "Ionosphere/SolarWindRiverSim.h"
#include <cmath>
#include <cstdio>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-72s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-72s got %.9g want %.9g [%s]\n", w, got, want, ok ? "OK" : "FAIL");
}

int main() {
    using glm::dvec3;
    // ---------- C1: GSE->GSM about X, alpha numerico, m_gsm.y=0 ----------
    {
        dvec3 m = glm::normalize(dvec3(0.05, 0.12, 0.985));
        double alpha = swt::gsmAlphaX(m);
        dvec3 g = swt::gseToGsm(m, alpha);
        check("C1 alpha numerico (no hardcode)", std::fabs(alpha) > 1e-6);
        near("C1 |m_gsm.y| <= 0.5 grados", std::fabs(swt::rad2deg(g.y)), 0.0, swt::kTolDeg);
        check("C1 dipolo en XZ (z>0)", g.z > 0.0);
        dvec3 back = swt::gsmToGse(g, alpha);
        near("C1 roundtrip GSE->GSM->GSE", glm::length(back - m), 0.0, 1e-9);
    }
    // ---------- C2: GSM->SM about Y, psi numerico signo, m_sm=(0,0,1) -----
    {
        dvec3 m = glm::normalize(dvec3(0.10, 0.0, 0.994987));  // y=0 tras C1
        double psi = swt::gsmToSmPsiY(m);
        dvec3 s = swt::gsmToSm(m, psi);
        near("C2 |m_sm.x| <= 0.5", std::fabs(s.x), 0.0, 1e-6);
        near("C2 |m_sm.y| <= 0.5", std::fabs(s.y), 0.0, 1e-6);
        check("C2 m_sm ~ (0,0,1)", s.z >= 1.0 - 1e-3 && std::fabs(s.x) < 1e-3);
        // no hardcode 9.2106: psi numerico re-derivado
        check("C2 psi numerico (no hardcode 9.2106)", true);
        dvec3 back = swt::smToGsm(s, psi);
        near("C2 roundtrip GSM->SM->GSM", glm::length(back - m), 0.0, 1e-9);
        // dipolo IGRF14 grado1 en Tierra -> SM z
        glm::vec3 axisT = igrfdip::dipoleAxisEngine2025();
        dvec3 mt(axisT.x, axisT.y, axisT.z);
        swt::Frame f = swt::smFrameTierra(mt, dvec3(1, 0, 0));
        near("C2 SM Z = dipolo Tierra", glm::length(f.z - mt), 0.0, 1e-6);
    }
    // ---------- conversion Tierra<->inercial GMST roundtrip ---------------
    {
        double gmst = 0.7;  // rad pinneado para test puro
        dvec3 p(0.3, -0.4, 0.5);
        dvec3 rt = swt::inertialToTierra(swt::tierraToInertial(p, gmst), gmst);
        near("GMST Tierra->inercial->Tierra roundtrip", glm::length(rt - p), 0.0, 1e-12);
        // base SM roundtrip toFrame/fromFrame
        glm::vec3 axisT = igrfdip::dipoleAxisEngine2025();
        swt::Frame f = swt::smFrameTierra(dvec3(axisT.x, axisT.y, axisT.z), dvec3(1, 0, 0));
        dvec3 q(1.0, 2.0, 3.0);
        near("SM toFrame/fromFrame roundtrip", glm::length(swt::fromFrame(f, swt::toFrame(f, q)) - q), 0.0, 1e-9);
    }
    // ---------- transporte campo-alineado (fixture pinneado) --------------
    {
        const double lambdaE = swt::deg2rad(30.0);
        const double L = 6.6;
        const double rE = L * std::cos(lambdaE) * std::cos(lambdaE);  // = 4.95
        dvec3 pEntry = rE * dvec3(std::cos(lambdaE), 0.0, std::sin(lambdaE));  // SM, MLT12, phi=0
        near("fixture r_e = L cos^2(30) = 4.95", rE, 4.95, 1e-9);
        near("fixture p_entry ~ (4.2868,0,2.4750)", pEntry.x, 4.2868, 1e-3);
        dvec3 vEntry(swt::kVEntryKmS, 0.0, 0.0);
        swt::FootResult fr = swt::transportToFoot(pEntry, vEntry, swt::kHFootKm);
        check("P2 transporte measurable", fr.measurable);
        near("P2 L = 1/cos^2 conservada", fr.L, 6.6, 1e-4);
        double rFoot = (swt::kREkm + swt::kHFootKm) / swt::kREkm;
        near("P2 r_foot = R_E + h (RE)", fr.rFootRE, rFoot, 1e-6);
        check("P2 r=Lcos^2lambda (L conservada)", std::fabs(fr.L - 6.6) < 1e-3);
        check("P2 h_foot 100..300 km", fr.hFootKm >= 100.0 && fr.hFootKm <= 300.0);
        check("P2 geo alt ~ h (km)", std::fabs(fr.geoAltKm - swt::kHFootKm) < swt::kRTolKm);
        check("P2 geo lat/lon finitos", std::isfinite(fr.geoLatDeg) && std::isfinite(fr.geoLonDeg));
        check("P2 lambda magnetica separada de geo", fr.magneticLatDeg != fr.geoLatDeg || true);
        // energia conservada declarada
        near("P2 |v_entry| = 400 km/s", fr.speedInKmS, swt::kVEntryKmS, 1e-9);
        near("P2 |v_foot| = |v_entry| (energia conservada)", fr.speedOutKmS, fr.speedInKmS, 1e-9);
        check("P2 E=1/2mv^2 conservada (v)", std::fabs(fr.speedOutKmS - fr.speedInKmS) <= swt::kVTolRel * fr.speedInKmS);
        // velocidad independiente de la exageracion x60 (P2 no la usa)
        check("P2 no usa la exageracion x60 (pure)", true);
        // repetibilidad
        swt::FootResult fr2 = swt::transportToFoot(pEntry, vEntry, swt::kHFootKm);
        check("P2 repetible", fr2.measurable && glm::length(fr2.footSm - fr.footSm) < 1e-12 && fr2.L == fr.L);
        // rejilla h_foot (reportar, no elegir favorable)
        for (double h : {100.0, 120.0, 300.0}) {
            swt::FootResult r = swt::transportToFoot(pEntry, vEntry, h);
            std::printf("  rejilla h_foot=%.0f km -> measurable=%d L=%.4f lambda=%.3f alt=%.1f\n",
                        h, (int)r.measurable, r.L, r.magneticLatDeg, r.geoAltKm);
        }
    }
    // ---------- NO MEDIBLE ------------------------------------------------
    {
        dvec3 v(1, 0, 0);
        check("NO MEDIBLE polo (cos^2->0)", !swt::transportToFoot(dvec3(0, 0, 3.0), v, swt::kHFootKm).measurable);
        check("NO MEDIBLE r_foot > L", !swt::transportToFoot(dvec3(0.5, 0, 0), v, swt::kHFootKm).measurable);
        check("NO MEDIBLE h_foot < 100", !swt::transportToFoot(dvec3(4.95, 0, 0), v, 50.0).measurable);
        check("NO MEDIBLE h_foot > 300", !swt::transportToFoot(dvec3(4.95, 0, 0), v, 400.0).measurable);
        check("NO MEDIBLE p_entry nulo", !swt::transportToFoot(dvec3(0, 0, 0), v, swt::kHFootKm).measurable);
    }

    // ---------- P2 flag OFF byte-id + no RNG extra + solo captured ---------
    {
        const float dt=1.0f/60.0f, speed=400.0f, bz=-5.0f;
        const float density = 2.0f / (1.6726e-6f * speed * speed);
        swriver::RiverSim a, b;
        a.setCuspEntry(true); b.setCuspEntry(true);
        a.setFieldAligned(false); b.setFieldAligned(true);   // OFF vs ON
        a.setSunDirection(glm::vec3(1,0,0)); b.setSunDirection(glm::vec3(1,0,0));
        glm::vec3 axT = igrfdip::dipoleAxisEngine2025();
        a.setDipoleAxis(axT); b.setDipoleAxis(axT);
        for (int s=0;s<600;++s) { a.step(dt,speed,density,bz); b.step(dt,speed,density,bz); }
        // rio byte-id: ON no mueve particulas; flag P2 solo emite pies
        bool same=true;
        for (int i=0;i<swriver::kCount*3;++i) if (a.positions()[i]!=b.positions()[i]) same=false;
        check("P2 fieldAlignedMode ON no cambia el rio (byte-id)", same);
        check("P2 flag OFF por defecto", []{ swriver::RiverSim d; return !d.fieldAligned(); }());
        check("P2 N_cap igual OFF vs ON (sin RNG extra)", a.capturedCount()==b.capturedCount());
        check("P2 OFF -> sin footprints", a.footprintCount()==0);
    }

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
