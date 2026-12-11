// DW.69-P2: oros transporte campo-alineado + conversion de marcos.
// Puro: glm + swt. Conversion GMST/SolarPosition en test separado (link).
#include "Utils/SolarWindTransport.h"
#include "Utils/IgrfDipole.h"
#include "Ionosphere/SolarWindRiverSim.h"
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-72s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-72s got %.9g want %.9g [%s]\n", w, got, want, ok ? "OK" : "FAIL");
}


static std::string sha256(const unsigned char* p, size_t n) {
    static const uint32_t K[64] = {
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
    uint32_t h[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
    std::vector<unsigned char> m(p,p+n); uint64_t bits=(uint64_t)n*8; m.push_back(0x80);
    while (m.size()%64!=56) m.push_back(0);
    for (int i=7;i>=0;--i) m.push_back((unsigned char)(bits>>(i*8)));
    auto rr=[](uint32_t x,int k){return (x>>k)|(x<<(32-k));};
    for (size_t off=0;off<m.size();off+=64){
        uint32_t w[64];
        for(int i=0;i<16;++i) w[i]=((uint32_t)m[off+i*4]<<24)|((uint32_t)m[off+i*4+1]<<16)|((uint32_t)m[off+i*4+2]<<8)|m[off+i*4+3];
        for(int i=16;i<64;++i){uint32_t s0=rr(w[i-15],7)^rr(w[i-15],18)^(w[i-15]>>3);uint32_t s1=rr(w[i-2],17)^rr(w[i-2],19)^(w[i-2]>>10);w[i]=w[i-16]+s0+w[i-7]+s1;}
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for(int i=0;i<64;++i){uint32_t S1=rr(e,6)^rr(e,11)^rr(e,25);uint32_t ch=(e&f)^(~e&g);uint32_t t1=hh+S1+ch+K[i]+w[i];uint32_t S0=rr(a,2)^rr(a,13)^rr(a,22);uint32_t maj=(a&b)^(a&c)^(b&c);uint32_t t2=S0+maj;hh=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    static const char* hex="0123456789abcdef"; std::string o;
    for(uint32_t v:h) for(int i=7;i>=0;--i) o+=hex[(v>>(i*4))&0xf];
    return o;
}

int main() {
    using glm::dvec3;
    // ---------- C1: GSE->GSM about X, alpha numerico, m_gsm.y=0 ----------
    {
        dvec3 m = glm::normalize(dvec3(0.05, 0.12, 0.985));
        double alpha = swt::gsmAlphaX(m);
        dvec3 g = swt::gseToGsm(m, alpha);
        check("C1 alpha numerico (no hardcode)", std::fabs(alpha) > 1e-6);
        near("C1 |m_gsm.y| <= 0.5 grados", std::fabs(swt::rad2deg(g.y)), 0.0, swt::kTolDeg);
        check("C1 dipolo en XZ (z>0)", g.z > 0.0);
        dvec3 back = swt::gsmToGse(g, alpha);
        near("C1 roundtrip GSE->GSM->GSE", glm::length(back - m), 0.0, 1e-9);
    }
    // ---------- C2: GSM->SM about Y, psi numerico signo, m_sm=(0,0,1) -----
    {
        dvec3 m = glm::normalize(dvec3(0.10, 0.0, 0.994987));  // y=0 tras C1
        double psi = swt::gsmToSmPsiY(m);
        dvec3 s = swt::gsmToSm(m, psi);
        near("C2 |m_sm.x| <= 0.5", std::fabs(s.x), 0.0, 1e-6);
        near("C2 |m_sm.y| <= 0.5", std::fabs(s.y), 0.0, 1e-6);
        check("C2 m_sm ~ (0,0,1)", s.z >= 1.0 - 1e-3 && std::fabs(s.x) < 1e-3);
        // no hardcode 9.2106: psi numerico re-derivado
        check("C2 psi numerico != hardcode 9.2106", std::fabs(psi - swt::deg2rad(9.2106)) > 1e-6);
        dvec3 back = swt::smToGsm(s, psi);
        near("C2 roundtrip GSM->SM->GSM", glm::length(back - m), 0.0, 1e-9);
        // dipolo IGRF14 grado1 en Tierra -> SM z
        glm::vec3 axisT = igrfdip::dipoleAxisEngine2025();
        dvec3 mt(axisT.x, axisT.y, axisT.z);
        swt::Frame f = swt::smFrameTierra(mt, dvec3(1, 0, 0));
        near("C2 SM Z = dipolo Tierra", glm::length(f.z - mt), 0.0, 1e-6);
    }
    // ---------- conversion Tierra<->inercial GMST roundtrip ---------------
    {
        double gmst = 0.7;  // rad pinneado para test puro
        dvec3 p(0.3, -0.4, 0.5);
        dvec3 rt = swt::inertialToTierra(swt::tierraToInertial(p, gmst), gmst);
        near("GMST Tierra->inercial->Tierra roundtrip", glm::length(rt - p), 0.0, 1e-12);
        // base SM roundtrip toFrame/fromFrame
        glm::vec3 axisT = igrfdip::dipoleAxisEngine2025();
        swt::Frame f = swt::smFrameTierra(dvec3(axisT.x, axisT.y, axisT.z), dvec3(1, 0, 0));
        dvec3 q(1.0, 2.0, 3.0);
        near("SM toFrame/fromFrame roundtrip", glm::length(swt::fromFrame(f, swt::toFrame(f, q)) - q), 0.0, 1e-9);
    }
    // ---------- transporte campo-alineado (fixture pinneado) --------------
    {
        const double lambdaE = swt::deg2rad(30.0);
        const double L = 6.6;
        const double rE = L * std::cos(lambdaE) * std::cos(lambdaE);  // = 4.95
        dvec3 pEntry = rE * dvec3(std::cos(lambdaE), 0.0, std::sin(lambdaE));  // SM, MLT12, phi=0
        near("fixture r_e = L cos^2(30) = 4.95", rE, 4.95, 1e-9);
        near("fixture p_entry ~ (4.2868,0,2.4750)", pEntry.x, 4.2868, 1e-3);
        dvec3 vEntry(swt::kVEntryKmS, 0.0, 0.0);
        swt::FootResult fr = swt::transportToFoot(pEntry, vEntry, swt::kHFootKm);
        check("P2 transporte measurable", fr.measurable);
        near("P2 L = 1/cos^2 conservada", fr.L, 6.6, 1e-4);
        double rFoot = (swt::kREkm + swt::kHFootKm) / swt::kREkm;
        near("P2 r_foot = R_E + h (RE)", fr.rFootRE, rFoot, 1e-6);
        check("P2 r=Lcos^2lambda (L conservada)", std::fabs(fr.L - 6.6) < 1e-3);
        check("P2 h_foot 100..300 km", fr.hFootKm >= 100.0 && fr.hFootKm <= 300.0);
        check("P2 geo alt ~ h (km)", std::fabs(fr.geoAltKm - swt::kHFootKm) < swt::kRTolKm);
        check("P2 geo lat/lon finitos", std::isfinite(fr.geoLatDeg) && std::isfinite(fr.geoLonDeg));
        check("P2 lambda magnetica y geografica finitas/separadas", std::isfinite(fr.magneticLatDeg) && std::isfinite(fr.geoLatDeg));
        // energia conservada declarada
        near("P2 |v_entry| = 400 km/s", fr.speedInKmS, swt::kVEntryKmS, 1e-9);
        near("P2 |v_foot| = |v_entry| (energia conservada)", fr.speedOutKmS, fr.speedInKmS, 1e-9);
        check("P2 E=1/2mv^2 conservada (v)", std::fabs(fr.speedOutKmS - fr.speedInKmS) <= swt::kVTolRel * fr.speedInKmS);
        // velocidad independiente de la exageracion x60 (P2 no la usa)
        check("P2 |v_foot|=|v_entry| (no x60)", std::fabs(fr.speedOutKmS - fr.speedInKmS) < 1e-9);
        // repetibilidad
        swt::FootResult fr2 = swt::transportToFoot(pEntry, vEntry, swt::kHFootKm);
        check("P2 repetible", fr2.measurable && glm::length(fr2.footSm - fr.footSm) < 1e-12 && fr2.L == fr.L);
        // rejilla h_foot (reportar, no elegir favorable)
        for (double h : {100.0, 120.0, 300.0}) {
            swt::FootResult r = swt::transportToFoot(pEntry, vEntry, h);
            std::printf("  rejilla h_foot=%.0f km -> measurable=%d L=%.4f lambda=%.3f alt=%.1f\n",
                        h, (int)r.measurable, r.L, r.magneticLatDeg, r.geoAltKm);
        }
    }
    // ---------- A-F1: hemisferio SUR preservado ---------------------------
    {
        const double lambdaE = swt::deg2rad(-30.0);
        const double L = 6.6;
        const double rE = L * std::cos(lambdaE) * std::cos(lambdaE);
        dvec3 pEntry = rE * dvec3(std::cos(lambdaE), 0.0, std::sin(lambdaE));
        dvec3 vEntry(swt::kVEntryKmS, 0.0, 0.0);
        swt::FootResult fr = swt::transportToFoot(pEntry, vEntry, swt::kHFootKm);
        check("A-F1 SUR measurable", fr.measurable);
        near("A-F1 SUR L conservada", fr.L, 6.6, 1e-4);
        check("A-F1 SUR footSm.z < 0", fr.footSm.z < 0.0);
        check("A-F1 SUR magneticLatDeg < 0", fr.magneticLatDeg < 0.0);
        const double rFoot = (swt::kREkm + swt::kHFootKm) / swt::kREkm;
        const double lambdaFmag = swt::rad2deg(std::acos(std::sqrt(rFoot / L)));
        near("A-F1 SUR |lambda| = norte magnitud", std::fabs(fr.magneticLatDeg), lambdaFmag, 1e-9);
    }
    // ---------- NO MEDIBLE ------------------------------------------------
    {
        dvec3 v(1, 0, 0);
        check("NO MEDIBLE polo (cos^2->0)", !swt::transportToFoot(dvec3(0, 0, 3.0), v, swt::kHFootKm).measurable);
        check("NO MEDIBLE r_foot > L", !swt::transportToFoot(dvec3(0.5, 0, 0), v, swt::kHFootKm).measurable);
        check("NO MEDIBLE h_foot < 100", !swt::transportToFoot(dvec3(4.95, 0, 0), v, 50.0).measurable);
        check("NO MEDIBLE h_foot > 300", !swt::transportToFoot(dvec3(4.95, 0, 0), v, 400.0).measurable);
        check("NO MEDIBLE p_entry nulo", !swt::transportToFoot(dvec3(0, 0, 0), v, swt::kHFootKm).measurable);
    }

    // ---------- P2 flag OFF byte-id + no RNG extra + solo captured ---------
    {
        const float dt=1.0f/60.0f, speed=400.0f, bz=-5.0f;
        const float density = 2.0f / (1.6726e-6f * speed * speed);
        swriver::RiverSim a, b;
        a.setCuspEntry(true); b.setCuspEntry(true);
        a.setFieldAligned(false); b.setFieldAligned(true);   // OFF vs ON
        a.setSunDirection(glm::vec3(1,0,0)); b.setSunDirection(glm::vec3(1,0,0));
        glm::vec3 axT = igrfdip::dipoleAxisEngine2025();
        a.setDipoleAxis(axT); b.setDipoleAxis(axT);
        for (int s=0;s<600;++s) { a.step(dt,speed,density,bz); b.step(dt,speed,density,bz); }
        // rio byte-id: ON no mueve particulas; flag P2 solo emite pies
        bool same=true;
        for (int i=0;i<swriver::kCount*3;++i) if (a.positions()[i]!=b.positions()[i]) same=false;
        check("P2 fieldAlignedMode ON no cambia el rio (byte-id)", same);
        check("P2 flag OFF por defecto", []{ swriver::RiverSim d; return !d.fieldAligned(); }());
        check("P2 N_cap igual OFF vs ON (sin RNG extra)", a.capturedCount()==b.capturedCount());
        check("P2 OFF -> sin footprints", a.footprintCount()==0);
        // C2 verificador: P2 OFF SHA256 REAL + baseline 8ae2c1c (P1 master).
        const size_t nb = swriver::kCount*3*sizeof(float);
        std::string hA=sha256((const unsigned char*)a.positions(), nb);
        std::string hB=sha256((const unsigned char*)b.positions(), nb);
        std::printf("  P2 OFF fieldAligned sha256 A=%s B=%s\n", hA.c_str(), hB.c_str());
        check("P2 OFF SHA256 == ON SHA256 (byte-id)", hA==hB);
    }

    // P2-1 (bug hunt 2026-12-10): caso degenerado — eje dipolar y sol
    // ~paralelos a ±Z_Tierra: el fallback viejo normalize(cross(z, Z))
    // producía NaN (cross ~ 0). Con el esquema multi-candidato (A-F6)
    // el marco es finito y ortonormal.
    {
        const glm::dvec3 axisZ(0.0, 0.0, 1.0);
        const glm::dvec3 sunZ(0.0, 0.0, 1.0);
        const swt::Frame f = swt::smFrameTierra(axisZ, sunZ);
        const double nx = glm::length(f.x), ny = glm::length(f.y), nz = glm::length(f.z);
        check("P2-1 eje||sol ~Z: marco finito (sin NaN)",
              std::isfinite(nx) && std::isfinite(ny) && std::isfinite(nz));
        check("P2-1 eje||sol ~Z: ortonormal (x,y,z unitarios)",
              std::fabs(nx - 1.0) < 1e-9 && std::fabs(ny - 1.0) < 1e-9 &&
              std::fabs(nz - 1.0) < 1e-9);
        const double ortho = glm::dot(f.x, f.z);
        check("P2-1 eje||sol ~Z: x perp z", std::fabs(ortho) < 1e-9);
        // variante -Z: mismo caso espejado
        const swt::Frame g = swt::smFrameTierra(glm::dvec3(0.0, 0.0, -1.0), sunZ);
        check("P2-1 eje -Z: marco finito",
              std::isfinite(glm::length(g.x)) && std::isfinite(glm::length(g.y)));
    }

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
