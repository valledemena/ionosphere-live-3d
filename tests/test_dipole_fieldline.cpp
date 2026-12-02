// DW.86-PR1: sampleDipoleFieldLine (puro, sin GL).
// G1: determinismo. G3: validez geom?trica. C4: NO MEDIBLE.
#include "Utils/SolarWindTransport.h"
#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"

#include <glm/glm.hpp>
#include <cmath>
#include <cstdio>
#include <vector>

static int g_fail = 0;
static void check(const char* name, bool ok) {
    std::printf("  %s %s\n", ok ? "[OK]" : "[FAIL]", name);
    if (!ok) ++g_fail;
}
static bool near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

int main() {
    using namespace swt;
    // Fixture: mismo que P2 (lambdaE=30deg, L=6.6, phi=0)
    const double lambdaE = deg2rad(30.0);
    const double L = 6.6;
    const double rE = L * std::cos(lambdaE) * std::cos(lambdaE);
    glm::dvec3 pEntry(rE * std::cos(lambdaE), 0.0, rE * std::sin(lambdaE));
    glm::dvec3 vEntry(kVEntryKmS, 0.0, 0.0);
    FootResult fr = transportToFoot(pEntry, vEntry, kHFootKm);
    check("fixture foot measurable", fr.measurable);

    FieldLineSample s1 = sampleDipoleFieldLine(pEntry, fr.footSm, fr.L, 24);
    check("sample measurable", s1.measurable);
    check("sample count = 25", s1.pointsSm.size() == 25);

    // G1 determinismo
    FieldLineSample s2 = sampleDipoleFieldLine(pEntry, fr.footSm, fr.L, 24);
    bool same = s1.pointsSm.size() == s2.pointsSm.size();
    for (size_t i = 0; same && i < s1.pointsSm.size(); ++i)
        same = (s1.pointsSm[i].x == s2.pointsSm[i].x && s1.pointsSm[i].y == s2.pointsSm[i].y && s1.pointsSm[i].z == s2.pointsSm[i].z);
    check("G1 determinista (bitwise)", same);

    // G3 geometr?a
    const double phi = std::atan2(pEntry.y, pEntry.x);
    bool finite = true, onFieldLine = true, hemiOk = true;
    for (const auto& p : s1.pointsSm) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) finite = false;
        const double r = glm::length(p);
        if (!(r > 1e-9)) { onFieldLine = false; continue; }
        const double lam = std::asin(clampd(p.z / r, -1.0, 1.0));
        const double rExpected = fr.L * std::cos(lam) * std::cos(lam);
        if (!near(r, rExpected, 1e-6 * (1.0 + fr.L))) onFieldLine = false;
        const double pphi = std::atan2(p.y, p.x);
        // phi constante (manejar wrap no necesario aqu?, phi=0)
        if (!near(pphi, phi, 1e-6)) onFieldLine = false;
        if ((p.z > 0) != (pEntry.z > 0) && std::fabs(lam) > 1e-9) hemiOk = false;
    }
    check("G3 finitos", finite);
    check("G3 r=L*cos^2(lambda), phi constante", onFieldLine);
    check("G3 hemisferio preservado", hemiOk);
    check("G3 endpoint inicio cerca pEntry", glm::length(s1.pointsSm.front() - pEntry) < 1e-6);
    check("G3 endpoint fin cerca footSm", glm::length(s1.pointsSm.back() - fr.footSm) < 1e-6);

    // C4 NO MEDIBLE
    FieldLineSample bad1 = sampleDipoleFieldLine(pEntry, fr.footSm, -1.0, 24);
    check("C4 L<=0 => NO MEDIBLE", !bad1.measurable && bad1.pointsSm.empty());
    FieldLineSample bad2 = sampleDipoleFieldLine(glm::dvec3(0), fr.footSm, fr.L, 24);
    check("C4 pEntry nulo => NO MEDIBLE", !bad2.measurable);
    FieldLineSample bad3 = sampleDipoleFieldLine(pEntry, fr.footSm, fr.L, 0);
    check("C4 segments<1 => NO MEDIBLE", !bad3.measurable);
    glm::dvec3 footBadPhi = fr.footSm; footBadPhi.y += 0.1; // rompe meridiano
    FieldLineSample bad4 = sampleDipoleFieldLine(pEntry, footBadPhi, fr.L, 24);
    check("C4 meridiano inconsistente => NO MEDIBLE", !bad4.measurable);
    glm::dvec3 footBadR = fr.footSm * 1.1;
    FieldLineSample bad5 = sampleDipoleFieldLine(pEntry, footBadR, fr.L, 24);
    check("C4 r!=L*cos^2(lambda) => NO MEDIBLE", !bad5.measurable);

    // DW.86 PR2 sim-level: flag OFF por defecto => no puntos.
    {
        swriver::RiverSim sim;
        check("DW86 flag OFF por defecto", sim.cuspFieldLineMode() == false);
        auto pts = sim.fieldLineTierra(0, 24);
        check("DW86 OFF => sin puntos", pts.empty());
        sim.setCuspEntry(true);
        sim.setFieldAligned(true);
        sim.setCuspFieldLineMode(true);
        const float density = 2.0f / (1.6726e-6f * 400.0f * 400.0f);
        for (int s = 0; s < 600; ++s) sim.step(1.0f/60.0f, 400.0f, density, -5.0f);
        bool any = false;
        for (int i = 0; i < swriver::kCount; ++i) if (!sim.fieldLineTierra(i, 24).empty()) { any = true; break; }
        if (sim.capturedCount() > 0) check("DW86 ON+captured+medible => genera puntos", any);
        else std::printf("  DW86: captured=0 (no assert)\n");
        std::printf("  DW86 fieldline any=%d captured=%d\n", any?1:0, sim.capturedCount());
    }

    if (g_fail == 0) { std::printf("ALL OK\\n"); return 0; }
    std::printf("%d FAIL\\n", g_fail); return 1;
}
