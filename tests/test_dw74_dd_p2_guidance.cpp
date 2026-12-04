#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include <cstdio>
#include <cmath>
#include <cstring>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

// DW.74-DD-P2 PR1: guiado declarado hacia boca (no MHD), flag OFF.

int main(){
    const float speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed); // Dp=2
    const glm::vec3 axis = igrfdip::dipoleAxisEngine2025();
    const glm::vec3 sun(1,0,0);

    auto run = [&](bool g){
        swriver::RiverSim sim;
        sim.setCuspEntry(true);
        sim.setFieldAligned(true);
        sim.setDipoleAxis(axis);
        sim.setSunDirection(sun);
        sim.setCuspMouthGuidanceMode(g);
        sim.reset();
        for(int s=0;s<600;++s) sim.step(1.0f/60.0f,speed,density,bz);
        return sim;
    };

    swriver::RiverSim off1 = run(false);
    swriver::RiverSim off2 = run(false);
    swriver::RiverSim on1 = run(true);
    swriver::RiverSim on2 = run(true);

    std::printf("DW74-DD-P2 guidance (no MHD, no PASS fisico)\n");
    std::printf("  OFF captured=%d tested=%d\n", off1.capturedCount(), off1.testedCount());
    std::printf("  ON  captured=%d tested=%d\n", on1.capturedCount(), on1.testedCount());

    // OFF byte-id vs default
    swriver::RiverSim def;
    def.setCuspEntry(true); def.setFieldAligned(true); def.setDipoleAxis(axis); def.setSunDirection(sun); def.reset();
    for(int s=0;s<600;++s) def.step(1.0f/60.0f,speed,density,bz);
    bool posEq = std::memcmp(off1.positions(), def.positions(), sizeof(float)*swriver::kCount*3) == 0;
    check("OFF positions byte-id vs default", posEq);
    check("OFF captured==default", off1.capturedCount() == def.capturedCount());
    check("OFF tested==default", off1.testedCount() == def.testedCount());
    check("OFF determinism positions", std::memcmp(off1.positions(), off2.positions(), sizeof(float)*swriver::kCount*3)==0);

    // ON determinism
    check("ON determinism captured", on1.capturedCount() == on2.capturedCount());
    check("ON determinism positions", std::memcmp(on1.positions(), on2.positions(), sizeof(float)*swriver::kCount*3)==0);

    // No NaN
    int nanOff=0,nanOn=0;
    const float* pO=off1.positions(); const float* pN=on1.positions();
    for(int i=0;i<swriver::kCount*3;++i){ if(!std::isfinite(pO[i])) nanOff++; if(!std::isfinite(pN[i])) nanOn++; }
    check("OFF no NaN/Inf", nanOff==0);
    check("ON no NaN/Inf", nanOn==0);

    // ON should differ from OFF (guidance has effect) in this fixture
    bool onDiff = std::memcmp(on1.positions(), off1.positions(), sizeof(float)*swriver::kCount*3) != 0;
    check("ON differs from OFF (fixture)", onDiff);

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
