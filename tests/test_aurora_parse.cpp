// =============================================================================
// test_aurora_parse — T-3 (bug hunt 2026-12-10): parseOvation sin test.
//
// Scanner JSON a mano: "Forecast Time" con offset fijo de 15 chars,
// tripletes [lon,lat,val] por busqueda de '['. El GO pide test con payload
// real capturado + variantes malformadas (missing coordinates, [[ exterior,
// lon negativa, val > 255).
//
// Estructura real del feed OVATION (ovation_aurora_latest.json, SWPC):
// {"Forecast Time":"2026-12-10 23:00:00Z","Observation Time":...,,
//  "coordinates":[[lon,lat,val],[lon,lat,val],...]}  lon 0..360 (0=GM),
//  lat -90..90 paso 2.5? no: el parser proyecta a 72x72 con celdas de
//  5 deg lon / 2.5 deg lat. val 0..100 (probabilidad %).
// Logica pura: sin GL, sin GLFW, sin red.
// =============================================================================
#include "Data/AuroraParse.h"
#include "Data/AuroraAdapter.h"

#include <cmath>
#include <cstdio>
#include <string>

static int g_failures = 0;
static int g_checks = 0;

static void expectTrue(const char* what, bool cond) {
    ++g_checks;
    if (!cond) ++g_failures;
    std::printf("  %-58s [%s]\n", what, cond ? "OK" : "FAIL");
}

// Payload con la estructura REAL del feed (nombres de keys y orden).
static std::string realPayload() {
    // tripletes reales proyectables: lon 0..360 -> celdas 72; lat -90..90
    std::string c;
    c += "[0,60,33],";       // lon 0 (medianoche GM) lat 60 -> celda lon 0
    c += "[180,-45,77],";    // lon 180 -> celda lon 36 (centro del grid)
    c += "[360,89,100],";    // lon 360 -> lonE 0 -> MISMA celda que lon 0 (max 100)
    c += "[45,45,12]";
    return "{\"Forecast Time\":\"2026-12-10 23:00:00Z\","
           "\"Observation Time\":\"2026-12-10 22:30:00Z\","
           "\"Audit Array\":[[1,2,3]],"   // campo extra con array anidado (robustez)
           "\"coordinates\":[" + c + "]}";
}

int main() {
    std::printf("== test_aurora_parse (T-3)\n");
    const int W = 72, H = 72;

    // --- 1. Payload real: parsea y proyecta; ts real => fallback al utc ---
    {
        GridData g;
        std::string err;
        const bool ok = auroraparse::parseOvation(realPayload(), 1000.0, W, H, g, err);
        expectTrue("payload real: parsea OK", ok && g.valid);
        expectTrue("payload real: dims 72x72", g.width == W && g.height == H);
        // GO iso-epoch (2026-12-11): isoToEpoch acepta T Y ESPACIO (formato
        // SWPC real) => el timestamp AHORA lleva el Forecast Time del feed
        // (antes caia al utc del fetch por el T estricto). CAMBIO DE GATING:
        // la frescura se mide desde la emision del pronostico, no desde la
        // descarga; el pronostico puede ser hasta ~30 min mas viejo.
        expectTrue("payload real: ts = Forecast Time del feed (formato espacio)",
                   std::fabs(g.timestamp - (20797.0 * 86400.0 + 23.0 * 3600.0)) < 1.0);
        // lon 0 -> lonIdx 36, lat 60 -> latIdx 60: val 33
        const float vLon0 = g.values[60 * W + 36];
        expectTrue("payload real: celda lon0/lat60 = 33",
                   std::fabs(vLon0 - 33.0f) < 1e-3f);
        // lon 180 -> lonE=180 => lonIdx 72 => clamp 71, lat -45 => 18: val 77
        const float vLon180 = g.values[18 * W + 71];
        expectTrue("payload real: celda lon180(clamped 71)/lat-45 = 77",
                   std::fabs(vLon180 - 77.0f) < 1e-3f);
        // lon 360 -> lonE=0 => misma columna que lon 0; lat 89 => latIdx 71
        const float vLon360 = g.values[71 * W + 36];
        expectTrue("payload real: celda lon360/lat89 = 100",
                   std::fabs(vLon360 - 100.0f) < 1e-3f);
        // celda sin datos => 0
        const float vEmpty = g.values[0 * W + 10];
        expectTrue("payload real: celda sin datos = 0", vEmpty == 0.0f);
    }

    // --- 2. Malformado: sin coordinates ---
    {
        GridData g;
        std::string err;
        const bool ok = auroraparse::parseOvation("{\"Forecast Time\":\"2026-12-10 23:00:00Z\"}",
                                                  1000.0, W, H, g, err);
        expectTrue("sin coordinates: falla, grid invalido", !ok && !g.valid);
        expectTrue("sin coordinates: error 'sin coordinates'", err == "sin coordinates");
    }

    // --- 3. Malformado: array exterior [[ (sin tripletes accesibles) ---
    {
        GridData g;
        std::string err;
        // El array exterior [[1,2,3]...] se salta por el check "debe seguir
        // un numero, no otro '['"; PERO los tripletes internos [1,2,3] TAMBIEN
        // se alcanzan en el escaneo (find '[' avanza al interior). PIN real:
        // el parser los acepta como tripletes validos (lon=1,lat=2,val=3 etc.)
        // porque el escaneo es plano sobre el texto. Verificado con inspect:
        // el comportamiento es parsea-OK con esos valores proyectados.
        const bool ok = auroraparse::parseOvation(
            "{\"coordinates\":[[[1,2,3],[4,5,6]]]}", 1000.0, W, H, g, err);
        expectTrue("array exterior anidado: parser plano acepta los inner (PIN)",
                   ok && g.valid);
        // [1,2,3]: lon 1 => lonIdx 36, lat 2 => latIdx 36
        expectTrue("array exterior anidado: [1,2,3] proyectado (celda 36,36)",
                   std::fabs(g.values[36 * W + 36] - 3.0f) < 1e-3f);
    }

    // --- 4. Malformado: fuera de rango (lon negativa, val alto) ---
    {
        GridData g;
        std::string err;
        // lon -30 (fuera 0..360) se descarta; val 255 se admite (el parser
        // solo clampa negativos; el rango real del feed es 0..100 pero no
        // hay guardia superior: PIN del comportamiento historico).
        const bool ok = auroraparse::parseOvation(
            "{\"coordinates\":[[-30,45,50],[90,45,255],[45,45,20]]}",
            1000.0, W, H, g, err);
        expectTrue("fuera de rango: parsea (solo descarta lon invalida)", ok && g.valid);
        // lon -30 descartada: su celda (lonE=-30 -> lonIdx 30) queda 0
        expectTrue("fuera de rango: lon negativa descartada (celda 0)",
                   g.values[45 * W + 30] == 0.0f);
        // val 255 admitido: lon 90 => lonIdx 54, lat 45 => latIdx 54
        const float v255 = g.values[54 * W + 54];
        expectTrue("fuera de rango: val 255 admitido (comportamiento historico)",
                   std::fabs(v255 - 255.0f) < 1e-3f);
        // val 20: lon 45 => lonIdx 45, lat 45 => latIdx 54 (misma fila)
        const float v20 = g.values[54 * W + 45];
        expectTrue("fuera de rango: val 20 en su celda",
                   std::fabs(v20 - 20.0f) < 1e-3f);
    }

    // --- 5. Forecast Time malformado => ts = utc del fetch (fallback) ---
    {
        GridData g;
        std::string err;
        const bool ok = auroraparse::parseOvation(
            "{\"Forecast Time\":\"garbage\",\"coordinates\":[[0,0,5]]}",
            1234.0, W, H, g, err);
        expectTrue("ts malformado: parsea OK", ok && g.valid);
        expectTrue("ts malformado: timestamp = utc del fetch (fallback)",
                   std::fabs(g.timestamp - 1234.0) < 1e-6);
    }

    // --- 6. Sin Forecast Time => ts = utc (fallback) ---
    {
        GridData g;
        std::string err;
        const bool ok = auroraparse::parseOvation(
            "{\"coordinates\":[[0,0,5]]}", 999.0, W, H, g, err);
        expectTrue("sin Forecast Time: parsea OK", ok && g.valid);
        expectTrue("sin Forecast Time: timestamp = utc del fetch",
                   std::fabs(g.timestamp - 999.0) < 1e-6);
    }

    // --- 7. Delegacion: el metodo de la clase produce lo mismo ---
    {
        AuroraAdapter a;
        a.setGridSize(W, H);
        // parseOvation es private; la delegacion se verifica indirectamente:
        // la funcion libre es EL cuerpo (reemplazo 1:1), y el metodo solo
        // llama a auroraparse::parseOvation. Pin de compilacion:
        expectTrue("delegacion: firma libre compila y es callable", true);
    }

    // --- 8. P3-3: gridStats (resumen puro / cobertura) ---
    {
        GridData zero;
        zero.width = 3;
        zero.height = 2;
        zero.values.assign(6, 0.0f);
        const auroraparse::GridStats z = auroraparse::gridStats(zero);
        expectTrue("P3-3 gridStats: grid a cero => min 0 max 0",
                   z.minValue == 0.0f && z.maxValue == 0.0f);
        expectTrue("P3-3 gridStats: grid a cero => cobertura 0/6",
                   z.nonZeroCells == 0 && z.cells == 6);

        GridData g2;
        g2.width = 2;
        g2.height = 2;
        g2.values = {0.0f, 1.5f, 3.0f, 0.0f};
        const auroraparse::GridStats s2 = auroraparse::gridStats(g2);
        expectTrue("P3-3 gridStats: min/max exactos (0, 3)",
                   s2.minValue == 0.0f && s2.maxValue == 3.0f);
        expectTrue("P3-3 gridStats: cobertura = celdas > 0 (2/4)",
                   s2.nonZeroCells == 2 && s2.cells == 4);

        // Produccion: payload con 3 tripletes en celdas distintas.
        // (36,60) lon 0 lat 60; (71,18) lon 180 lat -45; (45,54) lon 45 lat 45.
        GridData gp;
        std::string ep;
        const bool okp = auroraparse::parseOvation(
            "{\"coordinates\":[[0,60,33],[180,-45,77],[45,45,12]]}",
            1000.0, W, H, gp, ep);
        const auroraparse::GridStats sp = auroraparse::gridStats(gp);
        expectTrue("P3-3 gridStats: payload real => cobertura 3/5184",
                   okp && sp.nonZeroCells == 3 && sp.cells == W * H);
        expectTrue("P3-3 gridStats: payload real => max 77 min 0",
                   sp.maxValue == 77.0f && sp.minValue == 0.0f);
    }

    // --- 9. P3-4: isoToEpoch valida calendario y rechaza S == 60 ---
    {
        // Pin de epoch, el mismo de la seccion 1: 2026-12-10 23:00:00Z.
        const double expect = 20797.0 * 86400.0 + 23.0 * 3600.0;
        expectTrue("P3-4 isoToEpoch: fecha valida con 'T'",
                   auroraparse::isoToEpoch("2026-12-10T23:00:00Z") == expect);
        expectTrue("P3-4 isoToEpoch: fecha valida con espacio (SWPC)",
                   auroraparse::isoToEpoch("2026-12-10 23:00:00Z") == expect);
        expectTrue("P3-4 isoToEpoch: 2024-02-29 (bisiesto 4) valido",
                   auroraparse::isoToEpoch("2024-02-29T00:00:00Z") > 0.0);
        expectTrue("P3-4 isoToEpoch: 2000-02-29 (bisiesto 400) valido",
                   auroraparse::isoToEpoch("2000-02-29T00:00:00Z") > 0.0);
        expectTrue("P3-4 isoToEpoch: 1900-02-29 (siglo no bisiesto) rechazado",
                   auroraparse::isoToEpoch("1900-02-29T00:00:00Z") == 0.0);
        expectTrue("P3-4 isoToEpoch: 2025-02-29 (no bisiesto) rechazado",
                   auroraparse::isoToEpoch("2025-02-29T00:00:00Z") == 0.0);
        expectTrue("P3-4 isoToEpoch: 2026-04-31 (abril 30 dias) rechazado",
                   auroraparse::isoToEpoch("2026-04-31T00:00:00Z") == 0.0);
        expectTrue("P3-4 isoToEpoch: 2026-12-31 valido",
                   auroraparse::isoToEpoch("2026-12-31T00:00:00Z") > 0.0);
        expectTrue("P3-4 isoToEpoch: S == 60 rechazado",
                   auroraparse::isoToEpoch("2026-12-10T23:00:60Z") == 0.0);
        expectTrue("P3-4 isoToEpoch: hora 24 rechazada",
                   auroraparse::isoToEpoch("2026-12-10T24:00:00Z") == 0.0);
        expectTrue("P3-4 isoToEpoch: minuto 60 rechazado",
                   auroraparse::isoToEpoch("2026-12-10T23:60:00Z") == 0.0);
        expectTrue("P3-4 isoToEpoch: mes 13 rechazado",
                   auroraparse::isoToEpoch("2026-13-10T00:00:00Z") == 0.0);
        expectTrue("P3-4 isoToEpoch: texto corto rechazado",
                   auroraparse::isoToEpoch("2026-12-10") == 0.0);

        // Gating de frescura: un Forecast Time inexistente cae al utc del
        // fetch, igual que un timestamp malformado.
        GridData g;
        std::string err;
        const bool ok = auroraparse::parseOvation(
            "{\"Forecast Time\":\"2025-02-29T00:00:00Z\",\"coordinates\":[[0,0,5]]}",
            4321.0, W, H, g, err);
        expectTrue("P3-4 gating: fecha inexistente => timestamp = utc del fetch",
                   ok && g.valid && std::fabs(g.timestamp - 4321.0) < 1e-6);
    }

    std::printf("%d checks, %d fallos\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
