#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include <cstdio>
#include <cmath>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

// DW.74-DC-P1 PR2: kernel w(d) captura geométrica boca (flag OFF default).
// ON cambia RNG/captura (declarado). Boca proxy geom declarada, no medida.
// Bandas N_cap medidas por fixture (construcción), no físicas. No PASS físico.

int main(){
    const float speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed); // Dp=2 nPa
    const glm::vec3 axis = igrfdip::dipoleAxisEngine2025();
    const glm::vec3 sun(1,0,0);

    auto run = [&](bool mouthMode){
        swriver::RiverSim sim;
        sim.setCuspEntry(true);
        sim.setFieldAligned(true);
        sim.setDipoleAxis(axis);
        sim.setSunDirection(sun);
        sim.setCuspMouthCaptureMode(mouthMode);
        sim.reset();
        for(int s=0;s<600;++s) sim.step(1.0f/60.0f, speed, density, bz);
        return sim;
    };

    swriver::RiverSim off1 = run(false);
    swriver::RiverSim off2 = run(false);
    swriver::RiverSim on1  = run(true);
    swriver::RiverSim on2  = run(true);

    std::printf("DW74-DC-P1 PR2 kernel (no PASS fisico)\n");
    std::printf("  OFF captured=%d tested=%d inWin=%d\n", off1.capturedCount(), off1.testedCount(), off1.inWindowCount());
    std::printf("  ON  captured=%d tested=%d inWin=%d\n", on1.capturedCount(), on1.testedCount(), on1.inWindowCount());

    check("OFF determinism captured", off1.capturedCount() == off2.capturedCount());
    check("OFF determinism tested", off1.testedCount() == off2.testedCount());
    check("ON determinism captured", on1.capturedCount() == on2.capturedCount());
    check("ON determinism tested", on1.testedCount() == on2.testedCount());

    // OFF must match default (no flag set)
    swriver::RiverSim def;
    def.setCuspEntry(true); def.setFieldAligned(true); def.setDipoleAxis(axis); def.setSunDirection(sun);
    def.reset();
    for(int s=0;s<600;++s) def.step(1.0f/60.0f, speed, density, bz);
    check("OFF==default captured", off1.capturedCount() == def.capturedCount());
    check("OFF==default tested", off1.testedCount() == def.testedCount());

    // Construction bands (fixture-measured, not physical). Local UCRT64: ON=11.
    check("ON captured in construction band [1,30]", on1.capturedCount() >= 1 && on1.capturedCount() <= 30);
    check("ON tested>0", on1.testedCount() > 0);
    check("invariants OFF inWin<=tested", off1.inWindowCount() <= off1.testedCount());
    check("invariants ON inWin<=tested", on1.inWindowCount() <= on1.testedCount());
    check("invariants OFF captured>=0", off1.capturedCount() >= 0);
    check("invariants ON captured>=0", on1.capturedCount() >= 0);

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
