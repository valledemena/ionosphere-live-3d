#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include "Utils/SolarWindCusp.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

// DW.74-DF-P1: criterio físico/medible independiente (medición). No PASS físico/visual/global.
// Esperado posible FAIL del criterio por D6 (dipolo puro -> pies altos).

int main(){
    const float speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed); // Dp=2 nPa
    const glm::vec3 axis = igrfdip::dipoleAxisEngine2025();
    const glm::vec3 sun(1,0,0);
    const float lambdaC = cusp::cuspCenterMlat(bz);

    auto run=[&](){
        swriver::RiverSim sim;
        sim.setCuspEntry(true);
        sim.setFieldAligned(true);
        sim.setDipoleAxis(axis);
        sim.setSunDirection(sun);
        sim.setCuspMouthCaptureMode(true);
        sim.setCuspMouthGuidanceMode(false);
        sim.reset();
        for(int s=0;s<600;++s) sim.step(1.0f/60.0f,speed,density,bz);
        sim.computeFootprints(speed);
        return sim;
    };

    swriver::RiverSim a = run();
    swriver::RiverSim b = run();

    std::vector<double> lats;
    int withEntry=0, cap=0, meas=0, inBand=0, finite=0;
    for(int i=0;i<swriver::kCount;++i){
        if(a.capturedFlags()[i]) cap++;
        if(a.hasEntrySm(i)) withEntry++;
        if(a.footprintMeasurable(i)){
            meas++;
            double lat = std::fabs(a.footResult(i).magneticLatDeg);
            if(std::isfinite(lat)) { finite++; lats.push_back(lat); }
            if(std::isfinite(lat) && std::fabs(lat - (double)lambdaC) <= 10.0) inBand++;
        }
    }
    std::sort(lats.begin(), lats.end());
    double minL=lats.empty()?0:lats.front();
    double maxL=lats.empty()?0:lats.back();
    double medL=lats.empty()?0:lats[lats.size()/2];
    double pct = lats.empty()?0.0:(100.0*(double)inBand/(double)lats.size());

    std::printf("DW74-DF-P1 (no PASS fisico/global)\n");
    std::printf("  lambdaC=%.3f deg (Bz=%.1f)\n", (double)lambdaC, bz);
    std::printf("  captured=%d withEntry=%d footMeas=%d finite=%d\n", cap, withEntry, meas, finite);
    std::printf("  mlatAbs min=%.3f median=%.3f max=%.3f\n", minL, medL, maxL);
    std::printf("  inBand(|mlat-lambdaC|<=10deg)=%d/%zu pct=%.2f%%\n", inBand, lats.size(), pct);

    bool criterion = (!lats.empty() && finite==(int)lats.size() && pct >= 80.0);
    std::printf("  DF-P1 criterion (>=80%% in band, all finite): %s\n", criterion?"PASS":"FAIL");
    if(!criterion) std::printf("  NOTE: FAIL esperado por D6 (dipolo puro/modelo). No PASS fisico.\n");

    // Hard gates: measurement integrity / determinism (not the physical criterion)
    check("determinism captured", a.capturedCount()==b.capturedCount());
    check("determinism tested", a.testedCount()==b.testedCount());
    check("withEntry==captured", withEntry==cap);
    check("measurable<=captured", meas<=cap);
    check("all measurable finite", finite==meas);
    check("lat range sane [0,90]", lats.empty() || (minL>=0.0 && maxL<=90.0001));
    check("criterion evaluated (not vacuous)", !lats.empty());

    // Do NOT hard-fail on criterion pass/fail; it is the measured outcome.
    if(g_fail==0){ std::printf("ALL OK (measurement integrity). Criterion=%s\n", criterion?"PASS":"FAIL"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
