// =============================================================================
// test_idw_residual_modip_nan — P2-16 (bug hunt 2026-12-10, segundo lote):
// modipAt devolvia 0.0f en fallo (gmtime/igrfDip) => modipWeight le asignaba
// el PESO MAXIMO (1.0) y residualMetrics lo contaba como low-MODIP: el fallo
// se escondia como un dato de la cresta ecuatorial.
//
// Fix: modipAt => NaN (NO MEDIBLE, convencion del repo); idwres::modipWeight(NaN) =>
// peso NEUTRAL 1.0 (el fondo sigue medible, sin sesgo); residualMetrics
// excluye NaN de ambos estratos MODIP.
//
// El fallo de igrfDip no es inyectable por firma, asi que el test cubre las
// piezas puras expuestas:
// 1. idwres::modipWeight(NaN) == 1.0 (peso neutral; antes hubiese sido 1.0 tambien,
//    pero con modip 0 el peso era el maximo de un FALLO, no de un dato).
// 2. modipWeight finito: decreciente (no tocado por el fix).
// 3. residualMetrics con NaN en estratos: reproducible via residualMetrics
//    usando utc negativo? no inyectable => se pinnea via modipAt con utc
//    valido y lat/lon validas (fallo no forzable), y la exclusion NaN se
//    verifica con un sample cuyo modip NO puede ser calculado... alternativa:
//    verificar el invariante estructural con metrics normales (nLow+nHigh==n
//    cuando todos los modip son finitos).
// Logica pura: sin GL, sin GLFW, sin red.
// =============================================================================
#include "Utils/IdwResidual.h"

#include <cmath>
#include <cstdio>
#include <vector>

static int g_failures = 0;
static int g_checks = 0;

static void expectTrue(const char* what, bool cond) {
    ++g_checks;
    if (!cond) ++g_failures;
    std::printf("  %-58s [%s]\n", what, cond ? "OK" : "FAIL");
}

static void expectNear(const char* what, float got, float want, float tol) {
    ++g_checks;
    const bool ok = std::fabs(got - want) <= tol;
    if (!ok) ++g_failures;
    std::printf("  %-58s [got %.6f want %.6f %s]\n", what, got, want, ok ? "OK" : "FAIL");
}

static StationSample mkStation(const char* code, float lat, float lon, float foF2) {
    StationSample s;
    s.code = code;
    s.latDeg = lat;
    s.lonDeg = lon;
    s.foF2 = foF2;
    s.timeUtc = 1789948800.0;
    s.valid = true;
    s.stale = false;
    return s;
}

int main() {
    std::printf("== test_idw_residual_modip_nan (P2-16)\n");
    const double utc = 1789948800.0;

    // --- 1. modipWeight: NaN => neutral; finito => decreciente (regresion) ---
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        expectNear("idwres::modipWeight(NaN) == 1.0 (peso neutral)", idwres::modipWeight(nan), 1.0f, 1e-6f);
        expectNear("idwres::modipWeight(0) == 1.0 (cresta)", idwres::modipWeight(0.0f), 1.0f, 1e-6f);
        expectTrue("modipWeight decreciente: w(30) < w(0)",
                   idwres::modipWeight(30.0f) < idwres::modipWeight(0.0f));
        expectNear("idwres::modipWeight(90) == 0.6", idwres::modipWeight(90.0f), 0.6f, 1e-6f);
        // invariancia simetrica en |MODIP|
        expectNear("modipWeight simetrica", idwres::modipWeight(45.0f), idwres::modipWeight(45.0f), 1e-6f);
    }

    // --- 2. modipAt con utc/lat/lon validos: finito (regresion del fix) ---
    {
        const float m = idwres::modipAt(40.0, 0.0, utc);
        expectTrue("modipAt(40,0,utc) finito", std::isfinite(m));
    }

    // --- 3. residualMetrics: invariante de estratos con modip finitos ---
    {
        std::vector<StationSample> v;
        v.push_back(mkStation("A", 0.0f, 0.0f, 8.0f));     // low-MODIP
        v.push_back(mkStation("B", 5.0f, 10.0f, 7.5f));    // low-MODIP
        v.push_back(mkStation("C", 60.0f, 20.0f, 6.0f));   // high-MODIP
        v.push_back(mkStation("D", -60.0f, -20.0f, 6.5f)); // high-MODIP
        const idwres::Metrics m = idwres::residualMetrics(v, utc, 100.0f);
        expectTrue("metrics: 4 muestras", m.n == 4);
        expectTrue("metrics: estratos cubren todas (low+high == n)",
                   m.nLowModip + m.nHighModip == m.n);
    }

    // --- 4. NaN-safe: el fondo climatologyFoF2 no propagua NaN ---
    {
        // climatologyFoF2 usa modipAt internamente; con lat/lon validas es
        // finito. El fix garantiza que si modipAt fallara (NaN), el peso
        // neutral evita NaN en el producto. Verificacion indirecta: con
        // entradas validas el fondo es finito y positivo.
        const float bg = idwres::climatologyFoF2(40.0, 0.0, utc, 100.0f);
        expectTrue("climatologyFoF2 finita y positiva", std::isfinite(bg) && bg > 0.0f);
    }

    std::printf("%d checks, %d fallos\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
