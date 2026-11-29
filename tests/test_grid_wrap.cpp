// DW.58-S6: oro del wrap antimeridiano en hfc::sampleGrid.
#include "Ionosphere/HFTraceLayer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-66s [%s]\n", w, ok ? "OK" : "FAIL");
}
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::isfinite(got) && std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-66s got %.9f want %.9f tol %.3g [%s]\n",
                w, got, want, tol, ok ? "OK" : "FAIL");
}

int main() {
    const int W = 72, H = 72;
    std::vector<float> v((size_t)W * H, 0.0f);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            v[(size_t)y * W + x] = (float)std::sin(2.0 * 3.14159265358979323846 * x / W);

    // Oro corregido: identidad exacta en el corte.
    const double v180 = hfc::sampleGrid(v.data(), W, H, 0.0, 180.0);
    const double vm180 = hfc::sampleGrid(v.data(), W, H, 0.0, -180.0);
    std::printf("sampleGrid(180)=%.9f sampleGrid(-180)=%.9f\n", v180, vm180);
    near("identidad exacta 180 == -180", v180, vm180, 1e-9);

    // Continuidad: tolerancia derivada del perfil antes de medir.
    const double dLon = 0.0002;                       // 179.9999 - (-179.9999)
    const double dRad = dLon * 3.14159265358979323846 / 180.0;
    const double tol = 2.0 * std::sin(dRad / 2.0);   // pendiente max del perfil unitario
    const double a = hfc::sampleGrid(v.data(), W, H, 0.0, 179.9999);
    const double b = hfc::sampleGrid(v.data(), W, H, 0.0, -179.9999);
    std::printf("continuidad 179.9999=%.9f -179.9999=%.9f diff=%.3e tol=%.3e\n",
                a, b, std::fabs(a - b), tol);
    check("sin salto: |dif| <= tolerancia derivada del perfil", std::fabs(a - b) <= tol);

    // x0/x1: con fx=71.48 en 179.9 el vecino debe ser la columna 0.
    // Se verifica indirectamente con un pico aislado en la columna 0.
    std::vector<float> spike((size_t)W * H, 0.0f);
    spike[36 * W + 0] = 1.0f;
    const double nearWrap = hfc::sampleGrid(spike.data(), W, H, 1.25, 179.9);
    std::printf("pico col0 visto desde 179.9 = %.6f\n", nearWrap);
    check("x1=(x0+1)%w: columna 0 visible desde 179.9", nearWrap > 0.1);

    // pin J6: 175 grados no cambia (x0=70, x1=71).
    std::vector<float> ramp((size_t)W * H, 0.0f);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            ramp[(size_t)y * W + x] = (float)(-180.0 + 5.0 * x);
    near("pin J6 lon 175 sin cambio", hfc::sampleGrid(ramp.data(), W, H, 0.0, 175.0), 172.5, 1e-9);

    // Perfil alternativo declarado.
    std::vector<float> v2((size_t)W * H, 0.0f);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            v2[(size_t)y * W + x] =
                (float)std::sin(2.0 * 3.14159265358979323846 * ((double)x + 0.5) / W);
    const double c = hfc::sampleGrid(v2.data(), W, H, 0.0, 180.0);
    const double d = hfc::sampleGrid(v2.data(), W, H, 0.0, -180.0);
    near("identidad 180==-180 con perfil desplazado", c, d, 1e-9);

    // Latitud: clamp intacto en los polos.
    near("lat clamp: -90 y -89.99 dan el mismo valor de fila 0",
         hfc::sampleGrid(v.data(), W, H, -90.0, 0.0),
         hfc::sampleGrid(v.data(), W, H, -89.99, 0.0), 1e-9);

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
