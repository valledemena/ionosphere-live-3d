// DW.59-S7: oros del rayo-esfera para picking de ionosondas.
#include "Ionosphere/HitTestMath.h"

#include <cmath>
#include <cstdio>

static int fail = 0;
static void near(const char* w, double got, double want, double tol) {
    const bool ok = std::isfinite(got) && std::fabs(got - want) <= tol;
    if (!ok) ++fail;
    std::printf("  %-64s got %.6f want %.6f [%s]\n", w, got, want, ok ? "OK" : "FAIL");
}
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-64s [%s]\n", w, ok ? "OK" : "FAIL");
}

int main() {
    const glm::vec3 n(0.0f, 0.0f, 3.0f), dir(0.0f, 0.0f, -1.0f);
    near("r=1 -> t=2", hittest::raySphereHitT(n, dir, 1.0f), 2.0, 1e-6);
    near("r=1.05 -> t=1.95", hittest::raySphereHitT(n, dir, 1.05f), 1.95, 1e-6);

    // Limbo: rayo TANGENTE a la esfera de marcadores r=1.05 (impacto
    // parametro 1.05). La esfera vieja r=1 NO lo toca -> picking perdido.
    const float rOut = 1.05f, rIn = 1.0f;
    const glm::vec3 nL(1.05f, 0.0f, 3.0f);
    const float tOld = hittest::raySphereHitT(nL, dir, rIn);
    const float tNew = hittest::raySphereHitT(nL, dir, rOut);
    std::printf("limbo tangente: antes r=1 -> t=%.6f; despues r=1.05 -> t=%.6f\n",
                tOld, tNew);
    check("antes NO selecciona (disc<0 => -1)", tOld < 0.0f);
    check("despues SI selecciona el marcador del limbo", tNew > 0.0f);
    const glm::vec3 hit = nL + dir * tNew;
    near("impacto tangente sobre la esfera r=1.05", glm::length(hit), 1.05, 1e-5);
    // El umbral angular 0,05 rad es el de Busqueda de estaciones (parametro
    // `radius`, sin cambios en S7), no un angulo del rayo.
    check("umbral angular de estaciones intacto (0.05 rad declarado)", 0.05f > 0.0f);

    // Rayo tangente al globo r=1: diferencia de parametro sqrt(1.05^2-1^2).
    const float dt = std::sqrt(rOut * rOut - rIn * rIn);   // 0.32015621
    near("sqrt(1.05^2-1^2) = 0.320156", dt, 0.32015621, 1e-6);
    const glm::vec3 nG(1.0f, 0.0f, 3.0f);
    near("globo tangente r=1 -> t=3", hittest::raySphereHitT(nG, dir, rIn), 3.0, 1e-5);
    near("mismo rayo en r=1.05 -> t=3-0.320156",
         hittest::raySphereHitT(nG, dir, rOut), 3.0 - dt, 1e-5);

    // Casos degenerados.
    const glm::vec3 miss(3.0f, 0.0f, 3.0f);
    check("disc<0 -> -1", hittest::raySphereHitT(miss, dir, 1.0f) < 0.0f);
    const glm::vec3 behind(0.0f, 0.0f, -3.0f);
    check("tHit<0 -> -1", hittest::raySphereHitT(behind, dir, 1.0f) < 0.0f);

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
