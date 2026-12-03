#include "Utils/FieldLineModel.h"
#include <cstdio>
#include <cmath>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

int main(){
    std::printf("DW87-DF PR1 DIAG/TEST (no PASS fisico)\n");
    // B_eff monotonicity: smaller r0 (more compression) => larger B_eff for C=1
    const double b1 = flmodel::bEff_nT(-5.0f, 2.0f, 1.0);  // r0 ~9.8
    const double b2 = flmodel::bEff_nT(-10.0f, 4.0f, 1.0); // more compressed
    std::printf("  bEff(-5,2)=%.3f nT  bEff(-10,4)=%.3f nT\n", b1, b2);
    check("bEff finite", std::isfinite(b1) && std::isfinite(b2));
    check("bEff monotonic with stronger compression (r0 smaller)", b2 > b1);

    // Dipole-only field line should be closed for moderate L seed in noon meridian
    flmodel::TraceOpts o; o.ds=0.05; o.maxSteps=4000; o.rMin=1.02; o.rMax=25.0; o.xTail=-40.0;
    // seed at equator, r=4 RE, noon (+X)
    flmodel::TraceResult dip = flmodel::traceFieldLine(glm::dvec3(4.0,0.0,0.0), 0.0, o);
    std::printf("  dipole-only seed(4,0,0): ok=%d closed=%d openTail=%d inner=%d outer=%d tail=%d n=%zu\n",
                dip.ok?1:0,dip.closed?1:0,dip.openTail?1:0,dip.hitInner?1:0,dip.hitOuter?1:0,dip.hitTail?1:0,dip.pointsSm.size());
    check("dipole-only trace ok", dip.ok);
    check("dipole-only finite points", [&](){ for(auto& p:dip.pointsSm){ if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)) return false; } return true; }());
    check("dipole-only closed (both ends hit inner)", dip.closed);

    // Determinism
    flmodel::TraceResult dip2 = flmodel::traceFieldLine(glm::dvec3(4.0,0.0,0.0), 0.0, o);
    bool same = dip.pointsSm.size()==dip2.pointsSm.size();
    for(size_t i=0;same && i<dip.pointsSm.size();++i) same = dip.pointsSm[i]==dip2.pointsSm[i];
    check("determinism bit-identical", same && dip.closed==dip2.closed && dip.openTail==dip2.openTail);

    // With B_eff, no NaN across a small seed set
    const double be = flmodel::bEff_nT(-5.0f,2.0f,1.0);
    bool allFinite = true;
    for(int k=0;k<12;++k){
        double lat = -80.0 + k*(160.0/11.0);
        double la = lat * flmodel::kPi/180.0;
        glm::dvec3 seed(std::cos(la)*3.0, 0.0, std::sin(la)*3.0);
        auto tr = flmodel::traceFieldLine(seed, be, o);
        for(auto& p:tr.pointsSm){ if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)) { allFinite=false; break; } }
    }
    check("no NaN/Inf across seed sweep with B_eff", allFinite);

    // Construction band: southward B_eff creates axis neutral point near analytic (2*B0/|Be|)^(1/3)
    {
        const double beS = -flmodel::bEff_nT(-5.0f,2.0f,1.0); // southward
        const double rNanalytic = std::pow(2.0*flmodel::kB0nT / std::fabs(beS), 1.0/3.0);
        flmodel::TraceOpts on; on.ds=0.05; on.maxSteps=8000; on.rMin=1.02; on.rMax=30.0; on.xTail=-60.0;
        auto below = flmodel::traceFieldLine(glm::dvec3(0.0,0.0,5.0), beS, on);
        auto above = flmodel::traceFieldLine(glm::dvec3(0.0,0.0,15.0), beS, on);
        auto endNearNeutral = [&](const flmodel::TraceResult& tr){
            double d0 = std::fabs(glm::length(tr.pointsSm.front()) - rNanalytic);
            double d1 = std::fabs(glm::length(tr.pointsSm.back()) - rNanalytic);
            return std::min(d0,d1);
        };
        std::printf("  rN analytic=%.3f below endNear=%.3f above endNear=%.3f below(inner=%d outer=%d neutral=%d) above(inner=%d outer=%d neutral=%d)\n",
                    rNanalytic, endNearNeutral(below), endNearNeutral(above),
                    below.hitInner?1:0, below.hitOuter?1:0, below.hitNeutral?1:0,
                    above.hitInner?1:0, above.hitOuter?1:0, above.hitNeutral?1:0);
        check("southward neutral point near analytic (construction band <=1RE)", endNearNeutral(below) <= 1.0 && endNearNeutral(above) <= 1.0);
        check("below neutral: hits inner", below.hitInner);
        check("above neutral: hits outer", above.hitOuter);
    }

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
