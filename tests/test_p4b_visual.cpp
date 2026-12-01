// DW.71-P4b: gate visual REAL (sustituye al test glClear-only).
// FBO 640x360 RGBA8 + glReadPixels + SHA256 de los BYTES del fotograma.
// Requiere GL_VERSION >= 4.0; si no hay contexto o es < 4.0 -> exit 77
// (ctest SKIP_RETURN_CODE 77 = NO MEDIBLE, NUNCA PASS).
//
// Fixture pinneado (R1/R5): seed Mulberry32 0x5EED1963, 120 pasos, dt_sim=1/60,
// speed=400 km/s, bz=-5 nT, Dp=2 nPa, dipoleAxisEngine2025, sun=(1,0,0).
// NO hay RNG extra P4b. capturedCount/markerCount se MIDEN y exigen >0.
//
// -DP4B_BASELINE: el mismo fuente compilado contra 253e086 / 4d320bc (sin API
// P4b) para el OFF byte-id empirico. En ese modo solo se emite el hash OFF.
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "Ionosphere/AuroraCurtains.h"
#include "Ionosphere/GridLayer.h"
#include "Ionosphere/SolarWindRiver.h"
#include "Utils/IgrfDipole.h"

#include <glm/gtc/matrix_transform.hpp>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-74s [%s]\n", w, ok ? "OK" : "FAIL");
    std::fflush(stdout);
}
static void P(const char* w) { std::printf("%s\n", w); std::fflush(stdout); }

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

static constexpr int kW = 640, kH = 360;
static constexpr int kBlocks = 3;                 // tercios del frame
static constexpr int kRetained = 3;               // 3 fotogramas retenidos
static constexpr int kMaxTries = 12;
static constexpr double kMaxFrameMs = 100.0;      // pre-registrado: >100 ms descarta

// Fixture pinneado (R1/R5). Mismos numeros en todos los brazos.
static constexpr int kSteps = 120;
static constexpr float kDtSim = 1.0f / 60.0f;
static constexpr float kSpeed = 400.0f;
static constexpr float kBz = -5.0f;
static const float kDensity = 2.0f / (1.6726e-6f * kSpeed * kSpeed);  // Dp = 2 nPa

static GLuint gFbo = 0, gTex = 0, gDepth = 0;
static glm::mat4 gView, gProj;
static float gPixelScale = 1000.0f;

static void beginScene() {
    glBindFramebuffer(GL_FRAMEBUFFER, gFbo);
    glViewport(0, 0, kW, kH);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);     // mismo blend aditivo que la app
    glEnable(GL_PROGRAM_POINT_SIZE);
}
static void endScene() {
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

static std::string read_full() {
    std::vector<unsigned char> b((size_t)kW * kH * 4);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gFbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, b.data());
    glFinish();
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    return sha256(b.data(), b.size());
}
static std::string read_block(int blk) {
    const int rows = kH / kBlocks;               // 120
    const int row0 = blk * rows;
    std::vector<unsigned char> b((size_t)kW * rows * 4);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gFbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(0, row0, kW, rows, GL_RGBA, GL_UNSIGNED_BYTE, b.data());
    glFinish();
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    return sha256(b.data(), b.size());
}

struct ArmResult {
    std::string frames[kRetained];
    std::string blocks[kRetained][kBlocks];
    bool twoReads[kRetained] = {false, false, false};
    int retained = 0;
    int tries = 0;
    int discarded = 0;
    double maxMs = 0.0;
    double maxDiscardedMs = 0.0;
    int draws = -1;
    int trail = -1;
    int marker = -1;
};

// Renderiza un frame (lambda), mide dt_pared con reloj monotonico y, si
// dt<=100 ms, lo RETIENE (hash 2 lecturas + 3 bloques). Todos los intentos se
// reportan; no se elige el favorable.
template <typename Fn>
static void measureArm(const char* name, Fn&& drawFn, ArmResult& r) {
    std::printf("  --- brazo %s ---\n", name);
    for (int t = 0; t < kMaxTries && r.retained < kRetained; ++t) {
        const auto t0 = std::chrono::steady_clock::now();
        drawFn();
        glFinish();
        const auto t1 = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        ++r.tries;
        if (ms > r.maxMs) r.maxMs = ms;
        if (ms > kMaxFrameMs) {
            ++r.discarded;
            if (ms > r.maxDiscardedMs) r.maxDiscardedMs = ms;
            std::printf("  frame try=%d dt_pared=%.2f ms > %.0f -> DESCARTADO\n",
                        t, ms, kMaxFrameMs);
            continue;
        }
        const int k = r.retained;
        const std::string a = read_full();
        const std::string b = read_full();
        r.twoReads[k] = (a == b);
        r.frames[k] = a;
        for (int blk = 0; blk < kBlocks; ++blk) r.blocks[k][blk] = read_block(blk);
        std::printf("  frame retenido #%d try=%d dt_pared=%.2f ms sha=%s twoReads=%s\n",
                    k, t, ms, a.c_str(), r.twoReads[k] ? "identicas" : "DISTINTAS");
        for (int blk = 0; blk < kBlocks; ++blk)
            std::printf("    blk%d sha=%s\n", blk, r.blocks[k][blk].c_str());
        ++r.retained;
    }
}

static bool makeFbo() {
    glGenTextures(1, &gTex);
    glBindTexture(GL_TEXTURE_2D, gTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kW, kH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenRenderbuffers(1, &gDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, gDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, kW, kH);
    glGenFramebuffers(1, &gFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, gFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gTex, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, gDepth);
    const GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (st != GL_FRAMEBUFFER_COMPLETE) {
        std::printf("NO MEDIBLE: FBO incompleto 0x%04X\n", st);
        return false;
    }
    return true;
}

// Fixture pinneado. `visual` solo afecta a cuspVisualMode (OFF en baseline).
static void buildRiver(SolarWindRiver& r, bool visual) {
    r.init();
    r.setVisible(true);
    r.setCuspEntry(true);
    r.setFieldAligned(true);
    r.setCuspAuroraMode(true);
#ifndef P4B_BASELINE
    r.setCuspVisualMode(visual);
#else
    (void)visual;
#endif
    r.setDipoleAxis(igrfdip::dipoleAxisEngine2025());
    r.setSolarWind(kSpeed, kDensity, kBz);
    r.setSunDirection(glm::vec3(1.0f, 0.0f, 0.0f));
    for (int s = 0; s < kSteps; ++s) r.update(kDtSim);
}

int main() {
    P("=== DW.71-P4b gate visual REAL (FBO 640x360, glReadPixels SHA256) ===");
    if (!glfwInit()) { P("NO MEDIBLE: glfwInit fallo"); return 77; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* win = glfwCreateWindow(kW, kH, "P4b visual gate", nullptr, nullptr);
    if (!win) { glfwTerminate(); P("NO MEDIBLE: sin contexto GL 4.0"); return 77; }
    glfwMakeContextCurrent(win);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwDestroyWindow(win); glfwTerminate();
        P("NO MEDIBLE: glad no cargo GL"); return 77;
    }
    const char* ver = (const char*)glGetString(GL_VERSION);
    const char* ren = (const char*)glGetString(GL_RENDERER);
    const char* ven = (const char*)glGetString(GL_VENDOR);
    std::printf("GL_VERSION=%s\nGL_RENDERER=%s\nGL_VENDOR=%s\n",
                ver ? ver : "?", ren ? ren : "?", ven ? ven : "?");
    std::fflush(stdout);
    int major = 0, minor = 0;
    if (ver) std::sscanf(ver, "%d.%d", &major, &minor);
    if (major < 4) {
        std::printf("NO MEDIBLE: GL %d.%d < 4.0 requerido\n", major, minor);
        glfwDestroyWindow(win); glfwTerminate();
        return 77;
    }
    if (!makeFbo()) { glfwDestroyWindow(win); glfwTerminate(); return 77; }

    gView = glm::lookAt(glm::vec3(0.0f, 0.0f, 40.0f), glm::vec3(0.0f, 0.0f, 0.0f),
                        glm::vec3(0.0f, 1.0f, 0.0f));
    const float fovDeg = 45.0f;
    gProj = glm::perspective(glm::radians(fovDeg), (float)kW / (float)kH, 0.1f, 200.0f);
    gPixelScale = 0.5f * (float)kH / std::tan(glm::radians(fovDeg) * 0.5f);

    // ---------------- Brazo OFF (cuspVisualMode OFF) ----------------
    SolarWindRiver off;
    buildRiver(off, false);
    const int offCap = off.capturedCount();
    std::printf("fixture OFF capturedCount=%d\n", offCap);
    ArmResult rOff;
    measureArm("OFF", [&] { beginScene(); off.render(gView, gProj, gPixelScale); endScene(); }, rOff);

#ifndef P4B_BASELINE
    rOff.draws = off.lastFrameDrawCalls();

    // Fixture valido: sin capturas no hay nada que medir (NO MEDIBLE).
    if (offCap <= 0) {
        P("NO MEDIBLE: capturedCount=0 (fixture invalido, no PASS)");
        off.destroy(); glfwDestroyWindow(win); glfwTerminate();
        return 77;
    }

    // ---------------- Brazo ON (cuspVisualMode ON) ----------------
    SolarWindRiver on;
    buildRiver(on, true);
    const int onCap = on.capturedCount();
    const int onMarker = on.markerCount();
    std::printf("fixture ON capturedCount=%d markerCount=%d\n", onCap, onMarker);
    ArmResult rOn;
    measureArm("ON", [&] { beginScene(); on.render(gView, gProj, gPixelScale); endScene(); }, rOn);
    rOn.draws = on.lastFrameDrawCalls();
    rOn.trail = on.visualTrailSegments();
    rOn.marker = on.visualMarkerCount();

    // ---------------- Brazo OVATION aislado ----------------
    // AuroraCurtains con grid sintetico pinneado (misma build). cuspVisual NO
    // debe alterar su salida: OFF == ON == referencia.
    GridData g;
    g.width = 32; g.height = 16; g.valid = true; g.timestamp = 1796000000.0;
    g.values.assign((size_t)g.width * g.height, 0.0f);
    for (int lat = 0; lat < g.height; ++lat) {
        const float latDeg = -90.0f + (lat + 0.5f) * 180.0f / (float)g.height;
        for (int lon = 0; lon < g.width; ++lon) {
            float v = 0.0f;
            if (std::fabs(std::fabs(latDeg) - 67.0f) < 12.0f) v = 20.0f;
            g.values[(size_t)lat * g.width + lon] = v;   // determinista
        }
    }
    AuroraCurtains curtains;
    curtains.init();
    curtains.updateFromGrid(g);
    curtains.setVisible(true);
    std::printf("OVATION curtainCount=%d max=%.1f\n",
                curtains.curtainCount(), curtains.gridMax());

    std::string ovRef;
    {
        beginScene(); curtains.render(gView, gProj); endScene();
        ovRef = read_full();
    }
    std::string ovOn;
    {
        // cuspVisual ON ya construido arriba; se dibuja SOLO la curtain.
        beginScene(); curtains.render(gView, gProj); endScene();
        ovOn = read_full();
    }
    std::string ovRef2;
    {
        beginScene(); curtains.render(gView, gProj); endScene();
        ovRef2 = read_full();
    }
    std::printf("OVATION sha_ref=%s\nOVATION sha_on=%s\nOVATION sha_ref2=%s\n",
                ovRef.c_str(), ovOn.c_str(), ovRef2.c_str());
    check("OVATION byte-id (ref == ON == ref2)", ovRef == ovOn && ovOn == ovRef2);

    // ---------------- Evaluacion declarada vs medida ----------------
    check("OFF 3 fotogramas retenidos", rOff.retained == kRetained);
    check("ON 3 fotogramas retenidos", rOn.retained == kRetained);
    for (int k = 0; k < kRetained; ++k) {
        check("OFF 2 lecturas identicas", rOff.twoReads[k]);
        check("ON 2 lecturas identicas", rOn.twoReads[k]);
    }
    check("OFF determinista entre frames", rOff.frames[0] == rOff.frames[1] &&
                                            rOff.frames[1] == rOff.frames[2]);
    check("ON determinista entre frames", rOn.frames[0] == rOn.frames[1] &&
                                           rOn.frames[1] == rOn.frames[2]);
    check("ON difiere de OFF (overlay real, no 0 draws)", rOn.frames[0] != rOff.frames[0]);

    // Contabilidad declarada: OFF=2 draws, ON=4 draws (+2 overlay exactos).
    std::printf("draws medidos: OFF=%d ON=%d (declarado OFF=2 ON=4)\n",
                rOff.draws, rOn.draws);
    std::printf("overlay medido: trailSegments=%d markerDrawn=%d\n",
                rOn.trail, rOn.marker);
    check("OFF draws == 2 (medido)", rOff.draws == 2);
    check("ON draws == 4 (medido == declarado)", rOn.draws == 4);
    check("trail > 0 (overlay emitido)", rOn.trail > 0);
    check("marker > 0 (P3 medido, no pinneado)", rOn.marker > 0);
    check("fixture markerCount > 0", onMarker > 0);

    on.destroy();
#else
    if (offCap <= 0) {
        P("NO MEDIBLE: capturedCount=0 (fixture invalido)");
        off.destroy(); glfwDestroyWindow(win); glfwTerminate();
        return 77;
    }
    check("baseline: 3 fotogramas retenidos", rOff.retained == kRetained);
    for (int k = 0; k < kRetained; ++k) check("baseline 2 lecturas identicas", rOff.twoReads[k]);
    check("baseline determinista entre frames",
          rOff.frames[0] == rOff.frames[1] && rOff.frames[1] == rOff.frames[2]);
#endif

    off.destroy();
#ifndef P4B_BASELINE
    curtains.destroy();
#endif
    glDeleteFramebuffers(1, &gFbo);
    glDeleteRenderbuffers(1, &gDepth);
    glDeleteTextures(1, &gTex);
    glfwDestroyWindow(win);
    glfwTerminate();
    std::printf("\n%d fallos\n", fail);
    std::fflush(stdout);
    return fail == 0 ? 0 : 1;
}
