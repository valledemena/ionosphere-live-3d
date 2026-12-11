// =============================================================================
// test_idw_zero_valid — P2-14 (bug hunt 2026-12-10, segundo lote):
// giroInterpGrid/radioInterpGrid con estaciones presentes pero NINGUN valor
// > 0 producian un grid todo-ceros con valid=true: downstream lo trataba
// como dato medido.
//
// Fix: early return con valid=false cuando mvals esta vacio.
//
// Casos (codigo de produccion, logica pura):
// 1. giroInterpGrid: estacion valida con foF2=0 (sin valor) => valid=false,
//    grid vacio (values all 0, width/height correctos).
// 2. radioInterpGrid: estacion valida con muf=0 => valid=false.
// 3. Control: estacion con valor > 0 => valid=true (sin regresion).
// Logica pura: sin GL, sin GLFW, sin red.
// =============================================================================
#include "Utils/IdwInterp.h"

#include <cstdio>
#include <vector>

static int g_failures = 0;
static int g_checks = 0;

static void expectTrue(const char* what, bool cond) {
    ++g_checks;
    if (!cond) ++g_failures;
    std::printf("  %-58s [%s]\n", what, cond ? "OK" : "FAIL");
}

static StationSample mkStation(const char* code, float lat, float lon, float foF2, float muf) {
    StationSample s;
    s.code = code;
    s.latDeg = lat;
    s.lonDeg = lon;
    s.foF2 = foF2;
    s.muf = muf;
    s.timeUtc = 1789948800.0;
    s.valid = true;
    s.stale = false;
    return s;
}

static bool allZero(const GridData& g) {
    for (float v : g.values) if (v != 0.0f) return false;
    return true;
}

int main() {
    std::printf("== test_idw_zero_valid (P2-14)\n");

    // --- 1. giroInterpGrid: estacion sin valor (foF2=0) => invalid ---
    {
        std::vector<StationSample> s;
        s.push_back(mkStation("ZERO", 40.0f, 0.0f, 0.0f, 9.0f));
        GridData g = giroInterpGrid(s, 0, 72, 72);   // var 0 = foF2
        expectTrue("giro: estacion con foF2=0 => valid=false", !g.valid);
        expectTrue("giro: dims correctas en el grid invalido", g.width == 72 && g.height == 72);
        expectTrue("giro: values todo ceros", allZero(g));
    }

    // --- 2. radioInterpGrid: estacion con muf=0 (stationValue<=0) => invalid ---
    {
        std::vector<StationSample> s;
        s.push_back(mkStation("ZEROMUF", 40.0f, 0.0f, 7.0f, 0.0f));
        GridData g = radioInterpGrid(s, 3, 72, 72, 1789948800.0, 2.0f, 1.0f);   // var 3 = MUF
        expectTrue("radio: estacion con muf=0 => valid=false", !g.valid);
        expectTrue("radio: values todo ceros", allZero(g));
    }

    // --- 3. Control: estacion con valor > 0 => valid=true (sin regresion) ---
    {
        std::vector<StationSample> s;
        s.push_back(mkStation("OK", 40.0f, 0.0f, 7.0f, 9.0f));
        GridData gg = giroInterpGrid(s, 0, 72, 72);
        expectTrue("control giro: valor > 0 => valid=true", gg.valid);
        GridData gr = radioInterpGrid(s, 3, 72, 72, 1789948800.0, 2.0f, 1.0f);
        expectTrue("control radio: valor > 0 => valid=true", gr.valid);
        // y el grid NO es todo ceros (el valor llego)
        expectTrue("control giro: values con dato", !allZero(gg));
    }

    std::printf("%d checks, %d fallos\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
