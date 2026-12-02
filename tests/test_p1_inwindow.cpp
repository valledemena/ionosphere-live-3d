// DW.73-P1b: inWindow sobre pie REAL (observabilidad).
// Registra coordenadas magneticas de la particula en el momento del test y si
// cayo en la ventana declarada. NO cambia la captura (sigue pie declarado).
// Pure logic, sin GL. Gate: determinismo + byte-id OFF.
#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include "Utils/SolarWindCusp.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-60s [%s]\n", w, ok ? "OK" : "FAIL");
}

int main() {
    const float dt = 1.0f / 60.0f;
    const float speed = 400.0f;
    const float bz = -5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed);  // Dp=2 nPa
    const int steps = 600;

    // Fixture ON (cuspEntry=1).
    swriver::RiverSim on;
    on.setCuspEntry(true);
    on.setSunDirection(glm::vec3(1, 0, 0));
    on.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
    for (int s = 0; s < steps; ++s) on.step(dt, speed, density, bz);

    const int tested = on.testedCount();
    const int inWin = on.inWindowCount();
    const int cap = on.capturedCount();
    std::printf("P1b ON: tested=%d inWindow=%d captured=%d (N_cap=%d)\n",
                tested, inWin, cap, cap);
    check("testedCount >= capturedCount", tested >= cap);
    check("inWindowCount <= testedCount", inWin <= tested);
    check("capturedCount >= 1 (P1)", cap >= 1);
    check("N_cap en banda P1 [3,13]", cap >= 3 && cap <= 13);

    // Repetibilidad.
    swriver::RiverSim on2;
    on2.setCuspEntry(true);
    on2.setSunDirection(glm::vec3(1, 0, 0));
    on2.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
    for (int s = 0; s < steps; ++s) on2.step(dt, speed, density, bz);
    check("testedCount repetible", on2.testedCount() == tested);
    check("inWindowCount repetible", on2.inWindowCount() == inWin);
    check("capturedCount repetible", on2.capturedCount() == cap);
    // Coords bit a bit.
    bool coordsEqual = true;
    for (int i = 0; i < swriver::kCount; ++i) {
        if (on.particleMlat(i) != on2.particleMlat(i) ||
            on.particleMlt(i) != on2.particleMlt(i) ||
            on.particleInWindow(i) != on2.particleInWindow(i)) { coordsEqual = false; break; }
    }
    check("coords por particula repetibles (bit a bit)", coordsEqual);

    // Byte-id OFF: cuspEntry=0 -> sin registro.
    swriver::RiverSim off;
    off.setCuspEntry(false);
    off.setSunDirection(glm::vec3(1, 0, 0));
    off.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
    for (int s = 0; s < steps; ++s) off.step(dt, speed, density, bz);
    check("OFF testedCount=0 (byte-id)", off.testedCount() == 0);
    check("OFF inWindowCount=0", off.inWindowCount() == 0);
    check("OFF capturedCount=0", off.capturedCount() == 0);
    // OFF positions byte-id vs sim sin cuspEntry (ya verificado en P1; aqui solo count).

    // Invariante: inWindow particles subset of tested (verificado por counts).
    std::printf("  (inWindowCount=%d <= testedCount=%d)\n", inWin, tested);

    // V-H1: toggle ON -> OFF debe limpiar estado cusp/P2 y restaurar contadores
    // limpios (no byte-id del rio completo tras evolucion ON, pero si estado OFF).
    {
        swriver::RiverSim t;
        t.setCuspEntry(true);
        t.setSunDirection(glm::vec3(1, 0, 0));
        t.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
        t.setFieldAligned(true);
        t.setCuspAuroraMode(true);
        for (int s = 0; s < 120; ++s) t.step(dt, speed, density, bz);
        check("VH1 pre: captured>0", t.capturedCount() > 0);
        t.setCuspEntry(false);
        check("VH1 toggle OFF captured=0", t.capturedCount() == 0);
        check("VH1 toggle OFF tested=0", t.testedCount() == 0);
        check("VH1 toggle OFF inWindow=0", t.inWindowCount() == 0);
        check("VH1 toggle OFF footprints=0", t.footprintCount() == 0);
        check("VH1 toggle OFF markers=0", t.markerCount() == 0);
        bool allClean = true;
        for (int i = 0; i < swriver::kCount; ++i) {
            if (t.capturedFlags()[i] || t.particleInWindow(i) || t.footprintMeasurable(i)) {
                allClean = false;
                break;
            }
        }
        check("VH1 flags per-particle limpias", allClean);
        // Tras un step con cusp OFF no debe reaparecer estado.
        for (int s = 0; s < 10; ++s) t.step(dt, speed, density, bz);
        check("VH1 post-step captured=0", t.capturedCount() == 0);
        check("VH1 post-step tested=0", t.testedCount() == 0);
        check("VH1 post-step footprints=0", t.footprintCount() == 0);
        check("VH1 post-step markers=0", t.markerCount() == 0);
    }

    // A-F5 cobertura: rot_!=I debe aplicarse a posiciones antes de marcos Tierra.
    {
        const float dt = 1.0f / 60.0f;
        const float speed = 400.0f, bz = -5.0f;
        const float density = 2.0f / (1.6726e-6f * speed * speed);
        swriver::RiverSim a, b;
        a.reset(1234u); b.reset(1234u);
        a.setCuspEntry(true); b.setCuspEntry(true);
        a.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
        b.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
        // b: rotaci?n 90deg alrededor de Y (sim +X -> world +Z)
        glm::mat3 rot(0.0f);
        rot[0] = glm::vec3(0.0f, 0.0f, -1.0f);
        rot[1] = glm::vec3(0.0f, 1.0f, 0.0f);
        rot[2] = glm::vec3(1.0f, 0.0f, 0.0f);
        b.setRotation(rot);
        b.setSunDirection(glm::vec3(0.0f, 0.0f, 1.0f));
        for (int s = 0; s < 600; ++s) { a.step(dt, speed, density, bz); b.step(dt, speed, density, bz); }
        bool anyDiff = false;
        bool allFinite = true;
        for (int i = 0; i < swriver::kCount; ++i) {
            if (!std::isfinite(a.testedMlatDeg(i)) || !std::isfinite(a.testedMltHours(i)) ||
                !std::isfinite(b.testedMlatDeg(i)) || !std::isfinite(b.testedMltHours(i))) allFinite = false;
            if (a.particleTested(i) && b.particleTested(i)) {
                if (std::fabs(a.testedMlatDeg(i) - b.testedMlatDeg(i)) > 1e-4f ||
                    std::fabs(a.testedMltHours(i) - b.testedMltHours(i)) > 1e-4f) { anyDiff = true; }
            }
        }
        check("A-F5 rot!=I: valores finitos", allFinite);
        check("A-F5 rot!=I: cambia mlat/mlt observada (rot aplicada)", anyDiff);
    }

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
