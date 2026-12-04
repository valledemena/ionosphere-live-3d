#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include "Utils/SolarWindTransport.h"
#include "Utils/SolarWindCusp.h"
#include <cstdio>
#include <cmath>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

// DW.74-DC-P1 PR3: pEntrySm stored on mouth capture; transport uses it when ON.
// D6: dipole pure from mouth may give feet ~85 deg (model declared), no physical PASS.

int main(){
    const float speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed); // Dp=2
    const glm::vec3 axis = igrfdip::dipoleAxisEngine2025();
    const glm::vec3 sun(1,0,0);

    auto run = [&](bool mouth){
        swriver::RiverSim sim;
        sim.setCuspEntry(true);
        sim.setFieldAligned(true);
        sim.setDipoleAxis(axis);
        sim.setSunDirection(sun);
        sim.setCuspMouthCaptureMode(mouth);
        sim.reset();
        for(int s=0;s<600;++s) sim.step(1.0f/60.0f,speed,density,bz);
        return sim;
    };

    swriver::RiverSim off = run(false);
    swriver::RiverSim on1 = run(true);
    swriver::RiverSim on2 = run(true);

    std::printf("DW74-DC-P1 PR3 pEntrySm (no PASS fisico)\n");
    std::printf("  OFF captured=%d tested=%d\n", off.capturedCount(), off.testedCount());
    std::printf("  ON  captured=%d tested=%d\n", on1.capturedCount(), on1.testedCount());

    check("OFF determinism", run(false).capturedCount() == off.capturedCount());
    check("ON determinism captured", on1.capturedCount() == on2.capturedCount());
    check("ON determinism tested", on1.testedCount() == on2.testedCount());

    // OFF must not have entrySm set as a requirement, but also should be unchanged.
    swriver::RiverSim def; def.setCuspEntry(true); def.setFieldAligned(true); def.setDipoleAxis(axis); def.setSunDirection(sun); def.reset();
    for(int s=0;s<600;++s) def.step(1.0f/60.0f,speed,density,bz);
    check("OFF==default captured", off.capturedCount() == def.capturedCount());

    int withEntry=0, capOn=0;
    for(int i=0;i<swriver::kCount;++i){
        if(on1.capturedFlags()[i]) ++capOn;
        if(on1.hasEntrySm(i)) {
            ++withEntry;
            const glm::dvec3 e = on1.entrySm(i);
            check("entrySm finite", std::isfinite(e.x)&&std::isfinite(e.y)&&std::isfinite(e.z));
            check("entrySm |r|>0.5", glm::length(e) > 0.5);
            // only check first few to avoid spam
            if(withEntry>3) { /* keep counting silently */ }
        }
    }
    // in mouth mode ON, every capture should have entrySm (captured by kernel branch)
    check("ON captured>0", capOn>0);
    check("ON hasEntrySm == captured count (mouth mode)", withEntry == capOn);
    std::printf("  ON withEntrySm=%d captured=%d\n", withEntry, capOn);

    // Transport from entrySm should be deterministic and match footprint if measurable.
    int checked=0;
    for(int i=0;i<swriver::kCount && checked<5;++i){
        if(!on1.hasEntrySm(i)) continue;
        const swt::FootResult& fr = on1.footResult(i);
        if(!fr.measurable) continue;
        // recompute from stored entrySm
        const cusp::MagFrame mf = cusp::magneticFrame(axis);
        const swt::Frame f = swt::smFrameTierra(glm::dvec3(mf.m.x,mf.m.y,mf.m.z), glm::dvec3(sun.x,sun.y,sun.z));
        glm::dvec3 v(0.0,0.0,(double)speed);
        swt::FootResult fr2 = swt::transportToFoot(on1.entrySm(i), v, swt::kHFootKm, &f);
        check("recomputed measurable matches", fr2.measurable == fr.measurable);
        if(fr2.measurable) {
            const double d = glm::length(fr2.footTierra - fr.footTierra);
            check("footprint matches entrySm transport", d < 1e-6);
        }
        ++checked;
    }
    check("checked>=1 footprint from entrySm", checked>=1);

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
