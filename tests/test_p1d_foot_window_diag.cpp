#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include "Utils/SolarWindCusp.h"
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <vector>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

int main(){
    swriver::RiverSim sim;
    sim.setCuspEntry(true);
    sim.setFieldAligned(true);
    sim.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
    sim.setSunDirection(glm::vec3(1,0,0));
    sim.reset();
    const float speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed); // Dp=2
    for(int s=0;s<600;++s) sim.step(1.0f/60.0f,speed,density,bz);

    const cusp::MagFrame mf = cusp::magneticFrame(igrfdip::dipoleAxisEngine2025());
    const glm::vec3 sun(1,0,0);
    const float lamC = cusp::cuspCenterMlat(bz);
    const float wMlt = cusp::cuspWindowMltHours(bz);
    int footMeas=0, footInWin=0;
    std::vector<float> mlats, mlts;
    const glm::vec3* feet = sim.footprints();
    for(int i=0;i<swriver::kCount;++i){
        if(!sim.footprintMeasurable(i)) continue;
        ++footMeas;
        float mlat, mlt;
        cusp::magneticCoords(feet[i], mf, sun, mlat, mlt);
        mlats.push_back(mlat); mlts.push_back(mlt);
        const float dMlat = std::fabs(mlat - lamC);
        float dMlt = std::fabs(mlt - 12.0f); if(dMlt>12.0f) dMlt = 24.0f-dMlt;
        if(dMlat <= cusp::kMlatHalf && dMlt <= wMlt/2.0f) ++footInWin;
    }
    auto minmaxmean = [](const std::vector<float>& v, float& mn, float& mx, float& mean){
        mn=1e9f; mx=-1e9f; double s=0; for(float x:v){ mn=std::min(mn,x); mx=std::max(mx,x); s+=x; } mean = v.empty()?0.0f:(float)(s/v.size());
    };
    float mlatMin=0,mlatMax=0,mlatMean=0, mltMin=0,mltMax=0,mltMean=0;
    minmaxmean(mlats,mlatMin,mlatMax,mlatMean); minmaxmean(mlts,mltMin,mltMax,mltMean);

    std::printf("DW74-P1d DIAG (no PASS)\n");
    std::printf("  captured=%d tested=%d inWinDeclared=%d\n", sim.capturedCount(), sim.testedCount(), sim.inWindowCount());
    std::printf("  footMeas=%d footInWin=%d\n", footMeas, footInWin);
    std::printf("  mlat min=%.3f max=%.3f mean=%.3f (lamC=%.3f half=%.3f)\n", mlatMin,mlatMax,mlatMean, lamC, cusp::kMlatHalf);
    std::printf("  mlt  min=%.3f max=%.3f mean=%.3f (center=12.0 halfWinH=%.3f)\n", mltMin,mltMax,mltMean, wMlt/2.0f);

    check("invariants: footInWin <= footMeas", footInWin <= footMeas);
    check("invariants: footMeas <= kCount", footMeas <= swriver::kCount);
    check("invariants: counts non-negative", sim.capturedCount()>=0 && sim.testedCount()>=0);
    check("determinism: footMeas>0 (fixture sanity)", footMeas > 0);
    // No assertion on footInWin band - diagnostic only.

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
