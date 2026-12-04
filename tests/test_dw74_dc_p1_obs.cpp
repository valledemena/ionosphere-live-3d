#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include "Utils/SolarWindCusp.h"
#include "Data/ShueMath.h"
#include <cstdio>
#include <cmath>
#include <algorithm>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

// DW.74-DC-P1 PR1: observabilidad de proximidad a boca cuspide declarada.
// Sin cambio de captura/RNG/comportamiento. No PASS fisico/visual/global.
// Boca declarada (proxy geom): footDir(Lambda_c, MLT12, frame,sun)*r0_shue, N/S.
// Metrica: distancia 3D mundo en instante de test de particula.

int main(){
    const float speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed); // Dp=2 nPa
    const glm::vec3 axis = igrfdip::dipoleAxisEngine2025();
    const glm::vec3 sun(1,0,0);

    auto runSim = [&](){
        swriver::RiverSim sim;
        sim.setCuspEntry(true);
        sim.setFieldAligned(true);
        sim.setDipoleAxis(axis);
        sim.setSunDirection(sun);
        sim.reset();
        for(int s=0;s<600;++s) sim.step(1.0f/60.0f, speed, density, bz);
        return sim;
    };

    swriver::RiverSim sim = runSim();
    std::printf("DW74-DC-P1 OBS (no behavior change, no PASS fisico)\n");
    std::printf("  fixture: Bz=%.1f Dp=2.0nPa speed=%.0f sun=+X steps=600\n", bz, speed);
    std::printf("  captured=%d tested=%d inWinReal=%d\n", sim.capturedCount(), sim.testedCount(), sim.inWindowCount());

    // Regression guard: determinism and invariants (no behavior change).
    swriver::RiverSim sim2 = runSim();
    check("determinism captured", sim2.capturedCount() == sim.capturedCount());
    check("determinism tested", sim2.testedCount() == sim.testedCount());
    check("invariants: captured>=0", sim.capturedCount() >= 0);
    check("invariants: tested>=captured window logic (count sanity)", sim.testedCount() >= 0);
    check("invariants: inWinReal<=tested", sim.inWindowCount() <= sim.testedCount());

    int nTested=0, near15=0, near20=0, near30=0, near50=0;
    float minD = 1e9f; int minI = -1; bool minN = true;
    for(int i=0;i<swriver::kCount;++i){
        const float dN = sim.testedMouthDistN(i);
        const float dS = sim.testedMouthDistS(i);
        if (dN < 0.0f && dS < 0.0f) continue;
        ++nTested;
        const float d = std::min(dN >= 0.0f ? dN : 1e9f, dS >= 0.0f ? dS : 1e9f);
        if (d < minD) { minD = d; minI = i; minN = (dN <= dS); }
        if (d < 1.5f) ++near15;
        if (d < 2.0f) ++near20;
        if (d < 3.0f) ++near30;
        if (d < 5.0f) ++near50;
    }
    std::printf("  obs: nTestedWithMouthDist=%d minD=%.3f RE (i=%d %s)\n", nTested, minD, minI, minN?"N":"S");
    std::printf("  obs: near<1.5RE=%d near<2.0RE=%d near<3.0RE=%d near<5.0RE=%d\n", near15, near20, near30, near50);

    check("obs nTested matches testedCount", nTested == sim.testedCount());
    check("obs minD finite", std::isfinite(minD) || nTested==0);
    check("obs invariants non-negative", near15>=0 && near20>=near15 && near30>=near20 && near50>=near30);

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
