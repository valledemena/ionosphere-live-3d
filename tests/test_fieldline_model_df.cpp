#include "Utils/FieldLineModel.h"
#include "Utils/Igrf.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static int g_fail = 0;
static void check(const char* name, bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", name); if(!ok) ++g_fail; }

namespace {

// --- A3 (P1-1): referencia "configuracion previa" = -totalFieldSm actual ----
// La configuracion previa al fix (dipolo +z, B_eff sur) es exactamente la
// negacion del campo actual (dipolo -z, B_eff norte). Se reproduce con el mismo
// RK2 y las mismas condiciones de parada para comparar los conjuntos trazados.
glm::dvec3 negFieldDir(const glm::dvec3& p, double bEff) {
    const glm::dvec3 b = -flmodel::totalFieldSm(p, bEff);
    const double m = glm::length(b);
    if (!(m > 1e-15) || !std::isfinite(m)) return glm::dvec3(0.0);
    return b / m;
}

bool stopRef(const glm::dvec3& p, const flmodel::TraceOpts& o,
             bool& inner, bool& outer, bool& tail) {
    const double r = glm::length(p);
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) || !std::isfinite(r)) {
        outer = true; return true;
    }
    if (r < o.rMin) { inner = true; return true; }
    if (r > o.rMax) { outer = true; return true; }
    if (p.x < o.xTail) { tail = true; return true; }
    return false;
}

void traceRefDir(const glm::dvec3& seed, double bEff, double sign,
                 const flmodel::TraceOpts& o, std::vector<glm::dvec3>& out,
                 bool& inner, bool& outer, bool& tail, bool& neutral) {
    glm::dvec3 p = seed;
    for (int i = 0; i < o.maxSteps; ++i) {
        const glm::dvec3 d1 = negFieldDir(p, bEff);
        if (glm::length(d1) < 1e-15) { neutral = true; return; }
        const glm::dvec3 pm = p + sign * o.ds * 0.5 * d1;
        const glm::dvec3 d2 = negFieldDir(pm, bEff);
        if (glm::length(d2) < 1e-15) { neutral = true; return; }
        p = p + sign * o.ds * d2;
        out.push_back(p);
        if (stopRef(p, o, inner, outer, tail)) return;
    }
    outer = true;
}

struct RefTrace {
    std::vector<glm::dvec3> pts;
    bool closed = false, openTail = false;
    bool inner = false, outer = false, tail = false, neutral = false;
};

RefTrace traceRef(const glm::dvec3& seed, double bEff, const flmodel::TraceOpts& o) {
    RefTrace r;
    std::vector<glm::dvec3> fwd, bwd;
    bool iF=false, oF=false, tF=false, nF=false;
    bool iB=false, oB=false, tB=false, nB=false;
    traceRefDir(seed, bEff, +1.0, o, fwd, iF, oF, tF, nF);
    traceRefDir(seed, bEff, -1.0, o, bwd, iB, oB, tB, nB);
    for (auto it = bwd.rbegin(); it != bwd.rend(); ++it) r.pts.push_back(*it);
    r.pts.push_back(seed);
    for (const auto& p : fwd) r.pts.push_back(p);
    r.inner = iF || iB; r.outer = oF || oB; r.tail = tF || tB; r.neutral = nF || nB;
    r.closed = iF && iB;
    r.openTail = (tF || tB) && !(iF && iB);
    return r;
}

bool lexLess(const glm::dvec3& a, const glm::dvec3& b) {
    if (a.x != b.x) return a.x < b.x;
    if (a.y != b.y) return a.y < b.y;
    return a.z < b.z;
}

// Comparacion determinista: ordenar ambos conjuntos lexicograficamente (x,y,z).
bool sameSet(const std::vector<glm::dvec3>& aIn, const std::vector<glm::dvec3>& bIn,
             double eps, double& maxd) {
    std::vector<glm::dvec3> a = aIn, b = bIn;
    std::sort(a.begin(), a.end(), lexLess);
    std::sort(b.begin(), b.end(), lexLess);
    maxd = 0.0;
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        maxd = std::max(maxd, std::fabs(a[i].x - b[i].x));
        maxd = std::max(maxd, std::fabs(a[i].y - b[i].y));
        maxd = std::max(maxd, std::fabs(a[i].z - b[i].z));
    }
    return maxd <= eps;
}

} // namespace

int main(){
    std::printf("DW87-DF PR1 + P1-1 DIAG/TEST (no PASS fisico)\n");
    // B_eff monotonicity: smaller r0 (more compression) => larger B_eff for C=1
    const double b1 = flmodel::bEff_nT(-5.0f, 2.0f, 1.0);  // r0 ~9.8
    const double b2 = flmodel::bEff_nT(-10.0f, 4.0f, 1.0); // more compressed
    std::printf("  bEff(-5,2)=%.3f nT  bEff(-10,4)=%.3f nT\n", b1, b2);
    check("bEff finite", std::isfinite(b1) && std::isfinite(b2));
    check("bEff monotonic with stronger compression (r0 smaller)", b2 > b1);
    check("bEff C=+1 is north (+z)", b1 > 0.0);
    check("bEff C=-1 is south (-z)", flmodel::bEff_nT(-5.0f, 2.0f, -1.0) < 0.0);

    // --- A1 (P1-1): signo del dipolo, valor independiente del pin ----------
    {
        const double bz = flmodel::dipoleFieldSm(glm::dvec3(0.0, 0.0, 2.0)).z;
        const double kA1 = -7337.5; // 2*g10/r^3 con g10=-29350, r=2 RE
        std::printf("  A1 dipoleFieldSm(0,0,2).z=%.3f nT (pin %.3f)\n", bz, kA1);
        check("A1 north axis Bz < 0 (field enters)", bz < 0.0);
        check("A1 |Bz - (-7337.5)| <= 0.1%", std::fabs(bz - kA1) <= 0.001 * std::fabs(kA1));
        check("A1 totalFieldSm(bEff=0) points -z", flmodel::totalFieldSm(glm::dvec3(0.0, 0.0, 2.0), 0.0).z < 0.0);
    }

    // --- A2 (P1-1): mismo sentido que el IGRF de produccion -----------------
    {
        const igrf::Ned b = igrf::fieldNed(90.0, 0.0, 0.0);
        std::printf("  A2 igrf fieldNed(90,0,0) n=%.2f d=%.2f |B|=%.2f dip=%.3f\n",
                    (double)b.n, (double)b.d, (double)igrf::modNed(b), (double)igrf::dipDeg(b));
        check("A2 IGRF 90N down positive (entering)", b.d > 0.0f);
        check("A2 dipole 90N axis -z (entering)", flmodel::dipoleFieldSm(glm::dvec3(0.0, 0.0, 2.0)).z < 0.0);
    }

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

    // Construction band: northward B_eff (P1-1: dipolo g10<0) creates the axis
    // neutral point near analytic (2*|B0|/|Be|)^(1/3)
    {
        const double beN = flmodel::bEff_nT(-5.0f,2.0f,+1.0); // northward
        const double rNanalytic = std::pow(2.0*std::fabs(flmodel::kB0nT) / std::fabs(beN), 1.0/3.0);
        flmodel::TraceOpts on; on.ds=0.05; on.maxSteps=8000; on.rMin=1.02; on.rMax=30.0; on.xTail=-60.0;
        auto below = flmodel::traceFieldLine(glm::dvec3(0.0,0.0,5.0), beN, on);
        auto above = flmodel::traceFieldLine(glm::dvec3(0.0,0.0,15.0), beN, on);
        auto endNearNeutral = [&](const flmodel::TraceResult& tr){
            double d0 = std::fabs(glm::length(tr.pointsSm.front()) - rNanalytic);
            double d1 = std::fabs(glm::length(tr.pointsSm.back()) - rNanalytic);
            return std::min(d0,d1);
        };
        std::printf("  rN analytic=%.3f below endNear=%.3f above endNear=%.3f below(inner=%d outer=%d neutral=%d) above(inner=%d outer=%d neutral=%d)\n",
                    rNanalytic, endNearNeutral(below), endNearNeutral(above),
                    below.hitInner?1:0, below.hitOuter?1:0, below.hitNeutral?1:0,
                    above.hitInner?1:0, above.hitOuter?1:0, above.hitNeutral?1:0);
        check("northward neutral point near analytic (construction band <=1RE)", endNearNeutral(below) <= 1.0 && endNearNeutral(above) <= 1.0);
        check("below neutral: hits inner", below.hitInner);
        check("above neutral: hits outer", above.hitOuter);
    }

    // --- A3 (P1-1): invariancia acoplada (H2) ------------------------------
    // La configuracion previa (dipolo +z, B_eff sur) es -totalFieldSm actual.
    // Se exige el mismo conjunto (ordenado lexicograficamente, <=1e-9) y los
    // seis contadores iguales. Si falla, H2 es falsa: no es un pin a rebasar.
    {
        const double beA3 = flmodel::bEff_nT(-5.0f, 2.0f, +1.0);
        flmodel::TraceOpts oa; oa.ds=0.05; oa.maxSteps=8000; oa.rMin=1.02; oa.rMax=30.0; oa.xTail=-60.0;
        const glm::dvec3 seeds[] = {
            {0.0,0.0,5.0}, {0.0,0.0,15.0}, {3.0,0.0,0.0},
            {0.0,3.0,0.0}, {0.1,0.0,2.5}, {0.0,0.1,-2.5}
        };
        bool setsOk = true, countersOk = true;
        double worst = 0.0;
        for (const auto& s : seeds) {
            const auto cur = flmodel::traceFieldLine(s, beA3, oa);
            const auto ref = traceRef(s, beA3, oa);
            double maxd = 0.0;
            const bool same = sameSet(cur.pointsSm, ref.pts, 1e-9, maxd);
            const bool cnt = cur.closed == ref.closed && cur.openTail == ref.openTail &&
                             cur.hitInner == ref.inner && cur.hitOuter == ref.outer &&
                             cur.hitTail == ref.tail && cur.hitNeutral == ref.neutral;
            std::printf("  A3 seed(%.2f,%.2f,%.2f) n=%zu/%zu maxd=%.3e counters=%d\n",
                        s.x, s.y, s.z, cur.pointsSm.size(), ref.pts.size(), maxd, cnt?1:0);
            worst = std::max(worst, maxd);
            setsOk = setsOk && same;
            countersOk = countersOk && cnt;
        }
        std::printf("  A3 worst |dp|=%.3e (cota 1e-9)\n", worst);
        check("A3 coupled invariance: sets equal (<=1e-9)", setsOk);
        check("A3 coupled invariance: 6 counters equal", countersOk);
    }

    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
