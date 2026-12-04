#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <vector>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

// DW.74-CHAIN-MEASURE-P1: fixture measurement only (no src change). No physical/visual/global PASS.

struct R {
    int captured=0, tested=0, inWin=0, withEntry=0, footMeas=0;
    double minAbsMlat=1e9, maxAbsMlat=0.0;
};

static R runCase(bool mouth, bool guidance){
    const float speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed); // Dp=2 nPa
    const glm::vec3 axis = igrfdip::dipoleAxisEngine2025();
    const glm::vec3 sun(1,0,0);
    swriver::RiverSim sim;
    sim.setCuspEntry(true);
    sim.setFieldAligned(true);
    sim.setDipoleAxis(axis);
    sim.setSunDirection(sun);
    sim.setCuspMouthCaptureMode(mouth);
    sim.setCuspMouthGuidanceMode(guidance);
    sim.reset();
    for(int s=0;s<600;++s) sim.step(1.0f/60.0f, speed, density, bz);
    sim.computeFootprints(speed);
    R r;
    r.captured = sim.capturedCount();
    r.tested = sim.testedCount();
    r.inWin = sim.inWindowCount();
    for(int i=0;i<swriver::kCount;++i){
        if(sim.hasEntrySm(i)) r.withEntry++;
        if(sim.footprintMeasurable(i)){
            r.footMeas++;
            double a = std::fabs(sim.footResult(i).magneticLatDeg);
            if(a < r.minAbsMlat) r.minAbsMlat = a;
            if(a > r.maxAbsMlat) r.maxAbsMlat = a;
        }
    }
    if(r.footMeas==0){ r.minAbsMlat = 0; r.maxAbsMlat = 0; }
    return r;
}

static bool sameR(const R& a, const R& b){
    return a.captured==b.captured && a.tested==b.tested && a.inWin==b.inWin && a.withEntry==b.withEntry && a.footMeas==b.footMeas
        && std::fabs(a.minAbsMlat-b.minAbsMlat)<1e-9 && std::fabs(a.maxAbsMlat-b.maxAbsMlat)<1e-9;
}

static void printR(const char* name, const R& r){
    std::printf("  %s: captured=%d tested=%d inWin=%d withEntry=%d footMeas=%d mlatAbs[min=%.3f max=%.3f]\n",
        name, r.captured,r.tested,r.inWin,r.withEntry,r.footMeas,r.minAbsMlat,r.maxAbsMlat);
}

int main(){
    std::printf("DW74-CHAIN-MEASURE-P1 (fixture, no PASS fisico)\n");
    R off1 = runCase(false,false);
    R off2 = runCase(false,false);
    R mouth1 = runCase(true,false);
    R mouth2 = runCase(true,false);
    R full1 = runCase(true,true);
    R full2 = runCase(true,true);

    printR("OFF", off1);
    printR("MOUTH_ON", mouth1);
    printR("MOUTH+GUIDE_ON", full1);

    check("OFF determinism", sameR(off1,off2));
    check("MOUTH determinism", sameR(mouth1,mouth2));
    check("FULL determinism", sameR(full1,full2));

    // OFF baseline coherence (construction bands, not physical)
    check("OFF captured>=0", off1.captured>=0);
    check("OFF inWin<=tested", off1.inWin <= off1.tested);
    check("OFF withEntry==0 (mouth mode off)", off1.withEntry==0);

    // mouth ON coherence
    check("MOUTH withEntry==captured", mouth1.withEntry == mouth1.captured);
    check("MOUTH captured in construction band [0,60]", mouth1.captured>=0 && mouth1.captured<=60);
    check("MOUTH footMeas in [0,captured]", mouth1.footMeas>=0 && mouth1.footMeas<=mouth1.captured);

    // full chain coherence
    check("FULL withEntry==captured", full1.withEntry == full1.captured);
    check("FULL inWin<=tested", full1.inWin <= full1.tested);

    // D6 honesty guard: if measurable, latitudes must be finite (model declared, may be high)
    auto finiteLats = [](const R& r){ return std::isfinite(r.minAbsMlat) && std::isfinite(r.maxAbsMlat) && r.maxAbsMlat <= 90.0001; };
    check("OFF lats finite/range", finiteLats(off1));
    check("MOUTH lats finite/range", finiteLats(mouth1));
    check("FULL lats finite/range", finiteLats(full1));

    // guidance effect observable as some state difference or at least deterministic/no-NaN (may equal in counts)
    // We assert no-NaN/finite already; effect on positions is covered by test_dw74_dd_p2_guidance.
    check("FULL captured band [0,80]", full1.captured>=0 && full1.captured<=80);

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
