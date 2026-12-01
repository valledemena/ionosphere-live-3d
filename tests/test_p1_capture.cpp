// DW.74-P1c: captura per-particula (inWindow real) vs baseline pie declarado.
// Pure logic, sin GL. Mide N_cap ANTES/DESPUES con el mismo fixture.
#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include "Utils/SolarWindCusp.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-66s [%s]\n", w, ok ? "OK" : "FAIL");
}

static swriver::RiverSim make(bool perParticle, bool cuspEntry) {
    swriver::RiverSim s;
    s.setCapturePerParticle(perParticle);
    s.setCuspEntry(cuspEntry);
    s.setSunDirection(glm::vec3(1, 0, 0));
    s.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
    return s;
}

int main() {
    const float dt = 1.0f / 60.0f;
    const float speed = 400.0f;
    const float bz = -5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed);
    const int steps = 600;

    // ANTES: pie declarado (baseline P1).
    swriver::RiverSim before = make(false, true);
    for (int s = 0; s < steps; ++s) before.step(dt, speed, density, bz);
    const int capBefore = before.capturedCount();
    const int testedBefore = before.testedCount();
    const int declBefore = before.declaredInWindowCount();

    // DESPUES: particula real (DW.74).
    swriver::RiverSim after = make(true, true);
    for (int s = 0; s < steps; ++s) after.step(dt, speed, density, bz);
    const int capAfter = after.capturedCount();
    const int testedAfter = after.testedCount();
    const int inWinAfter = after.inWindowCount();
    const int declAfter = after.declaredInWindowCount();

    std::printf("ANTES (pie declarado): tested=%d declaredInWindow=%d N_cap=%d\n",
                testedBefore, declBefore, capBefore);
    std::printf("DESPUES (particula real): tested=%d realInWindow=%d declaredInWindow=%d N_cap=%d\n",
                testedAfter, inWinAfter, declAfter, capAfter);

    check("baseline N_cap en banda P1 [3,13]", capBefore >= 3 && capBefore <= 13);
    check("declaredInWindow>0 (pie declarado en ventana)", declBefore > 0);
    check("realInWindow (medido, reportado)", inWinAfter >= 0);
    check("inWindowCount<=testedCount", inWinAfter <= testedAfter);
    check("testedCount>=capturedCount", testedAfter >= capAfter);
    // Aceptacion pre-registrada: N_cap despues en [3,13]. Si es 0 -> NO CONFORME.
    check("N_cap DESPUES en [3,13] (aceptacion P1)", capAfter >= 3 && capAfter <= 13);

    // Determinismo (mismo modo, dos runs).
    swriver::RiverSim after2 = make(true, true);
    for (int s = 0; s < steps; ++s) after2.step(dt, speed, density, bz);
    check("N_cap repetible", after2.capturedCount() == capAfter);
    check("testedCount repetible", after2.testedCount() == testedAfter);
    check("inWindowCount repetible", after2.inWindowCount() == inWinAfter);
    bool coordsEqual = true;
    for (int i = 0; i < swriver::kCount; ++i) {
        if (after.particleMlat(i) != after2.particleMlat(i) ||
            after.particleMlt(i) != after2.particleMlt(i) ||
            after.particleInWindow(i) != after2.particleInWindow(i)) { coordsEqual = false; break; }
    }
    check("coords repetibles (bit a bit)", coordsEqual);

    // Byte-id OFF.
    swriver::RiverSim off = make(true, false);
    for (int s = 0; s < steps; ++s) off.step(dt, speed, density, bz);
    check("OFF tested=0", off.testedCount() == 0);
    check("OFF inWindow=0", off.inWindowCount() == 0);
    check("OFF captured=0", off.capturedCount() == 0);

    // Controles P1 (pie declarado).
    const auto f = cusp::magneticFrame(igrfdip::dipoleAxisEngine2025());
    float mlat = 0, mlt = 0;
    const glm::vec3 foot = cusp::footPoint(cusp::cuspCenterMlat(bz));
    cusp::magneticCoords(foot, f, glm::vec3(1, 0, 0), mlat, mlt);
    const float half = cusp::cuspWindowMltHours(bz) * 0.5f;
    const bool inside = (std::fabs(mlat - cusp::cuspCenterMlat(bz)) <= cusp::kMlatHalf) &&
                        (mlt >= 12.0f - half - cusp::kMltTolH) &&
                        (mlt <= 12.0f + half + cusp::kMltTolH);
    check("control positivo (pie declarado dentro)", inside);
    float mlat2 = 0, mlt2 = 0;
    cusp::magneticCoords(-foot, f, glm::vec3(1, 0, 0), mlat2, mlt2);
    check("control negativo (antipoda fuera)", std::fabs(mlt2 - 12.0f) > half);

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
