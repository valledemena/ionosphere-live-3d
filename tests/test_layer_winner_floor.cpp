// =============================================================================
// test_layer_winner_floor — P1-4 (bug hunt 2026-12-10): label obsoleto cuando
// F2 gana densidad con hKm <= floorKm.
//
// Antes: `if (NeF2 > best) { best = NeF2; if (hKm > floorKm) win = 3; }` —
// si NeF2 dominaba numericamente pero hKm <= floorKm, `best` se actualizaba
// a la densidad F2 mientras `win` conservaba el label de la capa anterior:
// voxel con densidad F2 etiquetado E/F1/D. El caso es alcanzable en
// evalNeTotalWithFloor (el caller pasa floorKm externo: p.ej. floorMemo de
// buildDensityVolume) y defensivamente en evalNeTotal.
//
// Fix: el label sigue al max de densidad (win = 3 si NeF2 > best,
// independiente del floor). El floor solo vive en f2FloorKm (validez del
// modo Chapman), no en el etiquetado.
//
// Test (codigo de produccion, logica pura):
// 1. Caso borde WithFloor: floor externo 260 > hmE, hKm=250 con NeF2 que
//    domina a E => valor F2 y label 3 (antes: label 1).
// 2. best == NeF2 en el caso borde (label y densidad coherentes).
// 3. Regresion: nominal hKm > floor F2 => 3; E gana bajo su pico => 1;
//    noche suelo E/D => 0.
// Logica pura: sin GL, sin GLFW, sin red.
// =============================================================================
#include "Ionosphere/LayerProfile.h"

#include <cmath>
#include <cstdio>

static int g_failures = 0;
static int g_checks = 0;

static void expectTrue(const char* what, bool cond) {
    ++g_checks;
    if (!cond) ++g_failures;
    std::printf("  %-58s [%s]\n", what, cond ? "OK" : "FAIL");
}

static void expectSame(const char* what, float a, float b) {
    ++g_checks;
    const bool ok = (a == b);
    if (!ok) ++g_failures;
    std::printf("  %-58s [%s]\n", what, ok ? "OK" : "FAIL");
}

// F2 fuerte cerca de su pico + E moderada: a hKm=250 NeF2 >> NeE.
static LayerProfile edgeProfile() {
    LayerProfile p;
    p.NmE = 1.0e10f; p.hmE = 110.0f; p.hasE = true;
    p.NmF2 = 1.24e12f; p.hmF2 = 300.0f;
    p.B0 = 100.0f; p.B1 = 3.0f; p.hasF2 = true;
    return p;
}

int main() {
    std::printf("== test_layer_winner_floor (P1-4)\n");
    LayerProfile p = edgeProfile();
    const float floorKm = f2FloorKm(p);
    expectTrue("suelo natural del perfil en (hmE, hmF2]",
               floorKm > p.hmE && floorKm <= p.hmF2);

    // --- 1. Caso borde WithFloor: floor externo 260, hKm=250, F2 domina ---
    {
        const float hKm = 250.0f;
        const float extFloor = 260.0f;   // > hKm: el caller puede pasarlo
        int w = -9;
        const float v = evalNeTotalWithFloor(p, hKm, 0.9f, 1.0f, extFloor, &w);
        const float neE = chapmanAlpha(p.NmE, p.hmE, 10.0f, hKm);
        const float neF2 = f2Bottom(p, hKm);
        expectTrue("caso borde: hKm <= floor externo (250 <= 260)", hKm <= extFloor);
        expectTrue("caso borde: NeF2 > NeE a 250 km", neF2 > neE);
        expectSame("caso borde: best == NeF2 bottomside", v, neF2);
        expectTrue("caso borde: winner == 3 (F2) con hKm <= floor", w == 3);
        // sin el fix el label habria sido 1 (E ganaba antes de la linea F2)
        int wE = -9;
        const float vE = chapmanAlpha(p.NmE, p.hmE, 10.0f, hKm);
        expectTrue("caso borde: NeE < best (el label viejo era E)",
                   vE < v);
    }

    // --- 2. evalNeTotal (floor natural): bajo el cruce gana E (regresion) ---
    {
        // el suelo natural es el cruce F2/E: bajo el floor, NeE >= NeF2 y
        // F2 no puede dominar => label E (1) intacto.
        const float hKm = floorKm - 5.0f;
        int w = -9;
        const float v = evalNeTotal(p, hKm, 0.9f, 1.0f, &w);
        const float neE = chapmanAlpha(p.NmE, p.hmE, 10.0f, hKm);
        expectTrue("natural: bajo el suelo E >= F2", neE >= v);
        expectTrue("natural: bajo el suelo label E (1)", w == 1);
        // sobre el floor: F2 domina => 3
        evalNeTotal(p, floorKm + 20.0f, 0.9f, 1.0f, &w);
        expectTrue("natural: sobre el suelo F2 (3)", w == 3);
    }

    // --- 3. Regresion: nominales sin cambio ---
    {
        int w = -9;
        evalNeTotal(p, 300.0f, 0.9f, 1.0f, &w);
        expectTrue("nominal: 300 km (pico F2) -> 3", w == 3);
        LayerProfile pN;
        pN.NmF2 = 3e11f; pN.hmF2 = 350.0f; pN.B0 = 120.0f; pN.B1 = 3.0f; pN.hasF2 = true;
        int w2 = -9;
        // el suelo E/D nocturno (2e9, hm=110) domina a 100-120 km => label 0
        evalNeTotal(pN, 110.0f, -0.5f, 1.0f, &w2);
        expectTrue("regresion: noche suelo E/D a 110 km -> D (0)", w2 == 0);
        // variante WithFloor: mismo caso, mismo label
        int w3 = -9;
        evalNeTotalWithFloor(pN, 110.0f, -0.5f, 1.0f, f2FloorKm(pN), &w3);
        expectTrue("regresion: WithFloor noche 110 km -> D (0)", w3 == 0);
    }

    std::printf("%d checks, %d fallos\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
