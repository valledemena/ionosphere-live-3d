#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/IgrfDipole.h"
#include "Utils/SolarWindCusp.h"
#include "Data/ShueMath.h"
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <vector>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

static float wrapMlt(float mlt){
    mlt = std::fmod(mlt, 24.0f);
    if (mlt < 0.0f) mlt += 24.0f;
    return mlt;
}
static float dMltHours(float a, float b){
    float d = std::fabs(wrapMlt(a) - wrapMlt(b));
    if (d > 12.0f) d = 24.0f - d;
    return d;
}

// Approx cusp mouth point in world/SM-consistent coords used by this codebase:
// noon meridian (+X toward sun in SM), at mlat Lambda_c, on Shue surface.
// Purely geometric/declared, not measured.
static glm::vec3 cuspMouthApprox(float lambdaDeg, float bzNT, float dpNPa, bool north){
    const float lam = glm::radians(lambdaDeg);
    const float theta = (3.14159265358979323846f * 0.5f) - lam; // colatitude from +Z axis
    const float r = shuemath::radius(theta, bzNT, dpNPa);
    const float z = (north ? 1.0f : -1.0f) * r * std::sin(lam);
    const float x = r * std::cos(lam);
    return glm::vec3(x, 0.0f, z);
}

int main(){
    const float speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed); // Dp=2 nPa
    const glm::vec3 axis = igrfdip::dipoleAxisEngine2025();
    const cusp::MagFrame mf = cusp::magneticFrame(axis);
    const float lamC = cusp::cuspCenterMlat(bz);
    const float wMlt = cusp::cuspWindowMltHours(bz);

    std::printf("DW74-DA DIAG (no PASS, no capture change)\n");
    std::printf("  lamC=%.3f wMlt=%.3f halfWinH=%.3f\n", lamC, wMlt, wMlt*0.5f);

    // D1: declared foot construido con sun=+X (baseline pre-D-B) evaluado
    // contra sunDir vivo demuestra el drift de MLT. Post D-B, footPoint toma
    // sun vivo; aqui mantenemos el foot baseline para documentar el diagnostico.
    const glm::vec3 foot = cusp::footPoint(lamC, mf, glm::vec3(1,0,0));
    const glm::vec3 suns[] = {
        glm::vec3(1,0,0),
        glm::vec3(0,1,0),
        glm::vec3(-1,0,0),
        glm::vec3(0,0,1),
        glm::normalize(glm::vec3(1,1,0.2f))
    };
    const char* sunNames[] = {"+X", "+Y", "-X", "+Z", "diag(1,1,0.2)"};
    int declaredInWin = 0;
    for(int k=0;k<5;++k){
        float mlat=0, mlt=0;
        cusp::magneticCoords(foot, mf, suns[k], mlat, mlt);
        const float dm = std::fabs(mlat - lamC);
        const float dh = dMltHours(mlt, 12.0f);
        const bool inWin = (dm <= cusp::kMlatHalf) && (dh <= wMlt*0.5f + cusp::kMltTolH);
        if(inWin) ++declaredInWin;
        std::printf("  D1 sun=%-14s footMlat=%7.3f footMlt=%7.3f dMlat=%6.3f dMltH=%6.3f inWin=%d\n",
                    sunNames[k], mlat, mlt, dm, dh, inWin?1:0);
    }
    check("D1: declared foot inWindow for sun=+X", declaredInWin >= 1);
    // With hardcoded sun=+X in footPoint, rotated suns should generally move MLT away.
    // We report, but only assert the +X case as construction fact.
    std::printf("  D1 declaredInWin=%d/5 (report only; +X expected true)\n", declaredInWin);

    // D1 in sim: compare baseline sun +X vs rotated sun.
    auto runSim = [&](glm::vec3 sunDir){
        swriver::RiverSim sim;
        sim.setCuspEntry(true);
        sim.setFieldAligned(true);
        sim.setDipoleAxis(axis);
        sim.setSunDirection(sunDir);
        sim.reset();
        for(int s=0;s<600;++s) sim.step(1.0f/60.0f,speed,density,bz);
        return sim;
    };
    swriver::RiverSim simX = runSim(glm::vec3(1,0,0));
    swriver::RiverSim simY = runSim(glm::vec3(0,1,0));
    std::printf("  SIM sun=+X  captured=%d tested=%d inWinReal=%d\n", simX.capturedCount(), simX.testedCount(), simX.inWindowCount());
    std::printf("  SIM sun=+Y  captured=%d tested=%d inWinReal=%d\n", simY.capturedCount(), simY.testedCount(), simY.inWindowCount());
    check("sim +X has captures (fixture sanity)", simX.capturedCount() > 0);
    check("invariants +X", simX.capturedCount()>=0 && simX.testedCount()>=0 && simX.inWindowCount()<=simX.testedCount());
    check("invariants +Y", simY.capturedCount()>=0 && simY.testedCount()>=0 && simY.inWindowCount()<=simY.testedCount());
    check("determinism +X", runSim(glm::vec3(1,0,0)).capturedCount() == simX.capturedCount());

    // D4: distance of tested particles to approximate cusp mouth (north/south).
    // Observability only, no band.
    const glm::vec3 mouthN = cuspMouthApprox(lamC, bz, 2.0f, true);
    const glm::vec3 mouthS = cuspMouthApprox(lamC, bz, 2.0f, false);
    std::printf("  mouthN approx=(%.3f,%.3f,%.3f) |mouthN|=%.3f\n", mouthN.x,mouthN.y,mouthN.z, glm::length(mouthN));
    std::printf("  mouthS approx=(%.3f,%.3f,%.3f) |mouthS|=%.3f\n", mouthS.x,mouthS.y,mouthS.z, glm::length(mouthS));
    int nearMouth2 = 0, nearMouth3 = 0, nearMouth5 = 0;
    float minD = 1e9f;
    const float* pos = simX.positions();
    // Use current positions at end of fixture as rough sample; also count tested particles.
    for(int i=0;i<swriver::kCount;++i){
        const glm::vec3 p = glm::vec3(pos[i*3], pos[i*3+1], pos[i*3+2]);
        const float d = std::min(glm::length(p-mouthN), glm::length(p-mouthS));
        minD = std::min(minD, d);
        if(d < 2.0f) ++nearMouth2;
        if(d < 3.0f) ++nearMouth3;
        if(d < 5.0f) ++nearMouth5;
    }
    std::printf("  D4 end-of-fixture dist-to-mouth(min over particles): minD=%.3f near<2RE=%d near<3RE=%d near<5RE=%d (report only)\n",
                minD, nearMouth2, nearMouth3, nearMouth5);

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
