// =============================================================================
// test_golden_gl - M-8: golden image del render GL con tolerancia DECLARADA.
//
// Fixture pinneado: MagnetosphereLayer visible (anillos + meridianos + dipolo),
// viento (400 km/s, 5 cm^-3, Bz=-5 nT), sol +X, vista/proyeccion fijas, FBO
// 320x180 RGBA8. Se renderiza 3 veces y se exige determinismo in-process.
//
// Golden: tests/golden/magnetosphere_320x180.rgba (bytes crudos RGBA).
// - Si NO existe: escribe build/golden_candidate_magnetosphere_320x180.rgba y
//   devuelve 77 (ctest SKIP = NO MEDIBLE, nunca PASS). El golden debe generarse
//   en el MISMO entorno de CI (llvmpipe) y comitearse aparte.
// - Si existe: compara con tolerancia declarada
//       media(|diff| por pixel, canal maximo) <= 1.0  Y  p99 <= 8
//   (0-255). Reporta siempre las metricas; si no cumple, exit 1.
//
// Sin red. Requiere GL >= 4.0; si no hay contexto -> 77 (NO MEDIBLE).
// =============================================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Ionosphere/MagnetosphereLayer.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#ifndef GOLDEN_DIR
#define GOLDEN_DIR "tests/golden"
#endif

static constexpr int W = 320, H = 180;
static constexpr double kMeanTol = 1.0;   // declarado
static constexpr double kP99Tol = 8.0;    // declarado

static GLuint gFbo = 0, gTex = 0, gRbo = 0;

static bool readPixels(std::vector<unsigned char>& px) {
    px.resize((size_t)W * H * 4);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gFbo);
    glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    return true;
}

static bool sameBytes(const std::vector<unsigned char>& a,
                      const std::vector<unsigned char>& b) {
    return a.size() == b.size() && std::memcmp(a.data(), b.data(), a.size()) == 0;
}

int main() {
    if (!glfwInit()) { std::printf("NO MEDIBLE: glfwInit\n"); return 77; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* win = glfwCreateWindow(W, H, "golden", nullptr, nullptr);
    if (!win) { glfwTerminate(); std::printf("NO MEDIBLE: window\n"); return 77; }
    glfwMakeContextCurrent(win);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwDestroyWindow(win); glfwTerminate();
        std::printf("NO MEDIBLE: glad\n"); return 77;
    }
    const char* ver = (const char*)glGetString(GL_VERSION);
    const char* ren = (const char*)glGetString(GL_RENDERER);
    int maj = 0, min = 0;
    if (ver) std::sscanf(ver, "%d.%d", &maj, &min);
    std::printf("GL %s (%s)\n", ver ? ver : "?", ren ? ren : "?");
    if (maj < 4) {
        glfwDestroyWindow(win); glfwTerminate();
        std::printf("NO MEDIBLE: GL<4\n"); return 77;
    }

    glGenFramebuffers(1, &gFbo); glBindFramebuffer(GL_FRAMEBUFFER, gFbo);
    glGenTextures(1, &gTex); glBindTexture(GL_TEXTURE_2D, gTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gTex, 0);
    glGenRenderbuffers(1, &gRbo); glBindRenderbuffer(GL_RENDERBUFFER, gRbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, W, H);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, gRbo);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::printf("NO MEDIBLE: FBO\n"); return 77;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    const glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)W / H, 0.1f, 200.0f);
    const glm::mat4 view = glm::lookAt(glm::vec3(0, 0, 25), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));

    MagnetosphereLayer layer;
    layer.init();
    layer.setVisible(true);
    layer.setSolarWind(400.0f, 5.0f, -5.0f);
    layer.setSunDirection(glm::vec3(1, 0, 0));
    layer.setFieldLineV2(false);
    layer.setMouthFunnel(false);
    layer.update();

    auto render = [&](std::vector<unsigned char>& px) {
        glBindFramebuffer(GL_FRAMEBUFFER, gFbo);
        glViewport(0, 0, W, H);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        layer.render(view, proj);
        glDepthMask(GL_TRUE);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        readPixels(px);
    };

    std::vector<unsigned char> a, b, c;
    render(a); render(b); render(c);
    const bool deterministic = sameBytes(a, b) && sameBytes(b, c);
    std::printf("determinismo in-process (3 renders): %s\n", deterministic ? "OK" : "FALLA");

    // El golden se genera en el entorno que valida (llvmpipe). En otra GPU el
    // resultado difiere por driver: NO MEDIBLE, nunca FAIL (evita falsos rojos).
    const std::string rendererName = ren ? ren : "";
    const bool llvmpipe = rendererName.find("llvmpipe") != std::string::npos;

    const std::string goldenPath = std::string(GOLDEN_DIR) + "/magnetosphere_320x180.rgba";
    const std::string candidatePath = "golden_candidate_magnetosphere_320x180.rgba";
    std::vector<unsigned char> golden;
    {
        FILE* fp = std::fopen(goldenPath.c_str(), "rb");
        if (fp) {
            std::fseek(fp, 0, SEEK_END);
            const long n = std::ftell(fp);
            std::fseek(fp, 0, SEEK_SET);
            golden.resize((size_t)std::max(0L, n));
            if (!golden.empty() && std::fread(golden.data(), 1, golden.size(), fp) != golden.size())
                golden.clear();
            std::fclose(fp);
        }
    }

    layer.destroy();
    glDeleteFramebuffers(1, &gFbo); glDeleteTextures(1, &gTex); glDeleteRenderbuffers(1, &gRbo);
    glfwDestroyWindow(win); glfwTerminate();

    if (!deterministic) { std::printf("FALLA: render no determinista in-process\n"); return 1; }

    if (golden.empty()) {
        if (!llvmpipe) {
            std::printf("NO MEDIBLE: sin golden y renderer no es llvmpipe (%s)\n", rendererName.c_str());
            return 77;
        }
        FILE* fp = std::fopen(candidatePath.c_str(), "wb");
        if (fp) { std::fwrite(a.data(), 1, a.size(), fp); std::fclose(fp); }
        std::printf("GOLDEN AUSENTE (%s): candidato escrito en %s\n", goldenPath.c_str(), candidatePath.c_str());
        std::printf("NO MEDIBLE: sin golden llvmpipe comiteado\n");
        return 77;
    }

    if (!llvmpipe) {
        std::printf("NO MEDIBLE: golden generado con llvmpipe; GL_RENDERER=%s\n", rendererName.c_str());
        return 77;
    }

    if (golden.size() != a.size()) {
        std::printf("FALLA: tamanos distintos golden=%d render=%d\n", (int)golden.size(), (int)a.size());
        return 1;
    }

    double sum = 0.0;
    int maxD = 0;
    std::vector<int> diffs;
    diffs.reserve((size_t)W * H);
    for (size_t i = 0; i < a.size(); i += 4) {
        int d = 0;
        for (int ch = 0; ch < 4; ch++) d = std::max(d, std::abs((int)a[i + ch] - (int)golden[i + ch]));
        diffs.push_back(d);
        sum += d;
        maxD = std::max(maxD, d);
    }
    const double mean = sum / (double)diffs.size();
    std::sort(diffs.begin(), diffs.end());
    const int p99 = diffs[(size_t)((diffs.size() - 1) * 0.99)];
    const bool pass = mean <= kMeanTol && (double)p99 <= kP99Tol;
    std::printf("diff vs golden: media=%.4f (tol %.1f) p99=%d (tol %.0f) max=%d\n",
                mean, kMeanTol, p99, kP99Tol, maxD);
    std::printf("%s\n", pass ? "ALL OK" : "FALLA: diff fuera de tolerancia declarada");
    return pass ? 0 : 1;
}
