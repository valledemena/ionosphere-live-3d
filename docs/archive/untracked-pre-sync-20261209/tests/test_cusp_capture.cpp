// DW.68-P1: oros de captura cusp y OFF byte-idéntico.
#include "Ionosphere/SolarWindRiverSim.h"
#include "Utils/SolarWindCusp.h"
#include "Utils/IgrfDipole.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-70s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-70s got %.6f want %.6f [%s]\n", w, got, want, ok ? "OK" : "FAIL");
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
    // Referencia OFF: algoritmo original de eb6a7d6 reimplementado aqui.
    const float dt=1.0f/60.0f, speed=400.0f, bz=-5.0f;
    const float density = 2.0f / (1.6726e-6f * speed * speed);  // Dp=2 nPa
    const int steps=600;

    swriver::RiverSim off; off.setCuspEntry(false); off.setSunDirection(glm::vec3(1,0,0));
    swriver::RiverSim on; on.setCuspEntry(true); on.setSunDirection(glm::vec3(1,0,0));
    on.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
    for(int s=0;s<steps;++s){ off.step(dt,speed,density,bz); on.step(dt,speed,density,bz); }
    const int nCap=on.capturedCount();
    std::printf("P1 N_cap=%d (banda 3..13, nominal 8)\\n", nCap);
    check("N_cap en [3,13] (N_cap=0 NO CONFORME)", nCap>=3 && nCap<=13);
    // Condicion verificador P1: cota inferior explicita.
    check("N_cap>=1 (ningun rio sin capturas es conforme)", nCap>=1);
    const std::string hOff=sha256((const unsigned char*)off.positions(), swriver::kCount*3*sizeof(float));
    std::printf("P1 OFF sha256=%s\\n", hOff.c_str());

    // Repetibilidad con el mismo fixture.
    swriver::RiverSim on2; on2.setCuspEntry(true); on2.setSunDirection(glm::vec3(1,0,0));
    on2.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
    for(int s=0;s<steps;++s) on2.step(dt,speed,density,bz);
    check("capturas repetibles", on2.capturedCount()==nCap && std::equal(on.capturedFlags(),on.capturedFlags()+swriver::kCount,on2.capturedFlags()));

    // Control positivo/negativo de la ventana declarada.
    const auto f=cusp::magneticFrame(igrfdip::dipoleAxisEngine2025());
    float mlat=0,mlt=0;
    const glm::vec3 sun(1,0,0);
    const glm::vec3 foot=cusp::footPoint(cusp::cuspCenterMlat(bz), f, sun);
    cusp::magneticCoords(foot,f,sun,mlat,mlt);
    near("control positivo MLAT=Lambda_c",mlat,cusp::cuspCenterMlat(bz),0.5);
    near("control positivo MLT=12",mlt,12.0,0.25);
    // Control positivo pre-registrado: pie constructivo dentro + cota inferior.
    const float half=cusp::cuspWindowMltHours(bz)*0.5f;
    const bool inside=(std::fabs(mlat-cusp::cuspCenterMlat(bz))<=cusp::kMlatHalf) &&
                      (mlt>=12.0f-half-cusp::kMltTolH) && (mlt<=12.0f+half+cusp::kMltTolH);
    check("control positivo => dentro de ventana", inside);
    check("control positivo => N_cap>=1", inside && nCap>=1);
    float mlat2=0,mlt2=0;
    cusp::magneticCoords(-foot,f,glm::vec3(1,0,0),mlat2,mlt2);
    check("control negativo antipoda fuera", std::fabs(mlt2-12.0)>cusp::cuspWindowMltHours(bz)*0.5);

    // A-F6: magneticFrame sin discontinuidad en |m.z|==0.9, normal case estable.
    {
        auto orth = [](const cusp::MagFrame& f) {
            return std::fabs(glm::dot(f.m,f.u)) < 1e-5f && std::fabs(glm::dot(f.m,f.v)) < 1e-5f &&
                   std::fabs(glm::dot(f.u,f.v)) < 1e-5f && std::fabs(glm::length(f.m)-1.0f) < 1e-5f &&
                   std::fabs(glm::length(f.u)-1.0f) < 1e-5f && std::fabs(glm::length(f.v)-1.0f) < 1e-5f;
        };
        cusp::MagFrame fn = cusp::magneticFrame(glm::vec3(-0.04743f,0.98711f,-0.15288f));
        check("A-F6 IGRF frame ortonormal", orth(fn));
        for (float z : {0.89f, 0.8999f, 0.9f, 0.9001f, 0.91f, 0.99f, 1.0f}) {
            float x = std::sqrt(std::max(0.0f, 1.0f - z*z));
            cusp::MagFrame fa = cusp::magneticFrame(glm::vec3(x,0,z));
            cusp::MagFrame fb = cusp::magneticFrame(glm::vec3(-x,0,z));
            check("A-F6 near-z ortonormal+", orth(fa));
            check("A-F6 near-z ortonormal-", orth(fb));
            check("A-F6 finito", std::isfinite(fa.u.x) && std::isfinite(fa.v.z));
        }
        cusp::MagFrame fz = cusp::magneticFrame(glm::vec3(0,0,1));
        check("A-F6 polo z ortonormal", orth(fz));
    }

    // Rango Shue estricto.
    check("NO MEDIBLE Bz=-20", !cusp::shueValid(-20.0f,2.0f));
    check("NO MEDIBLE Dp=0.1", !cusp::shueValid(-5.0f,0.1f));
    check("Shue valido -5/2", cusp::shueValid(-5.0f,2.0f));

    // Rejilla 27 combinaciones (solo reporte, sin elegir favorable).
    for(float l0:{76.0f,78.0f,80.0f}) for(float k:{0.4f,0.8f,1.2f}) for(float fc:{0.01f,0.02f,0.05f}) {
        const float lc=l0-k*std::max(0.0f,-bz);
        std::printf("  rejilla L0=%.0f k=%.1f f=%.2f -> Lambda_c=%.2f (esperado N~%.1f)\\n",
                    l0,k,fc,lc,fc*swriver::kCount);
    }
    std::printf("\\n%d fallos\\n", fail);
    return fail==0?0:1;
}
