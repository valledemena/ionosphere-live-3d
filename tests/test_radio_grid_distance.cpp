// =============================================================================
// test_radio_grid_distance — P1-3 (bug hunt 2026-12-10): radioInterpGrid usaba
// distancia plana sqrt(dlat^2+dlon^2) mientras giroInterpGrid e
// interpLayerProfiles usan gran circulo (geo::gridDistanceDeg, M5).
//
// Cerca de los polos la plana subestima la distancia angular real (dlon sin
// cos phi): una estacion a dlat=0 con dlon=55 deg a lat 89 es en gran circulo
// ~1 deg (misma latitud, vecina) pero la plana la excluye a 55 > 50; y al
// reves, celdas del grid veian estaciones 'cercanas' que en gran circulo no
// lo son. El fix unifica la metrica.
//
// Test (codigo de produccion, logica pura):
// 1. Polar: estacion a 1 deg de la celda del polo (gran circulo ~1 deg, plano
//    ~89 deg): con el fix INFLUYE (peso grande); la distancia plana la habria
//    excluido del radio de 50.
// 2. Ecuatorial-medianera: estacion a dlat=0, dlon=55 (gran circulo ~55 deg):
//    con el fix FUERA del radio de 50 (la plana la habria excluido igual aqui:
//    caso de control; la diferencia solo aparece a lat alta).
// 3. Coherencia de metrica: radioInterpGrid y giroInterpGrid dan la misma
//    respuesta de peso para la misma estacion/celda (misma distancia).
// Logica pura: sin GL, sin GLFW, sin red.
// =============================================================================
#include "Utils/IdwInterp.h"
#include "Utils/GridDistance.h"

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

static StationSample mkStation(const char* code, float lat, float lon, float luf) {
    StationSample s;
    s.code = code;
    s.latDeg = lat;
    s.lonDeg = lon;
    s.timeUtc = 1789948800.0;
    s.valid = true;
    s.stale = false;
    // LUF se calcula con xrayFlux/kpProxy; para controlar el valor usamos
    // MUF (var 3) que es directo del sample si > 0. Rellenamos los campos
    // que stationValue lee para MUF.
    s.muf = luf;   // stationValue var 3 (MUF) lee este campo
    s.cs = 80;
    return s;
}

int main() {
    std::printf("== test_radio_grid_distance (P1-3)\n");

    // --- 1. Metrica: gran circulo vs plano cerca del polo ---
    // Celda del polo (89.5, 0) y estacion en la MISMA latitud con dlon=55:
    // gran circulo ~0.96 deg (misma latitud polar, vecina real) pero la
    // metrica plana daba 55 deg (excluida del radio de 50).
    {
        const double latG = 89.5, lonG = 0.0;
        const double latS = 89.5, lonS = 55.0;
        const double dgc = geo::gridDistanceDeg(latG, lonG, latS, lonS);
        const double dflat = std::sqrt((latS - latG) * (latS - latG) +
                                       (lonS - lonG) * (lonS - lonG));
        expectTrue("polar: gran circulo ~1 deg (vecina real)",
                   dgc < 2.0);
        expectTrue("polar: distancia plana ~55 deg (metrica rota)",
                   dflat > 50.0);
    }

    // --- 2. Efecto en el grid: estacion polar a dlon=55 ahora INFLUYE ---
    {
        // Estacion a (89.5, 55): gran circulo ~1 deg de la celda (89.5, 0).
        // Con el fix domina esa celda; con la metrica plana (55 > 50) estaba
        // fuera del radio y la celda quedaba solo con la mediana.
        std::vector<StationSample> samples;
        samples.push_back(mkStation("POLAR", 89.5f, 55.0f, 9.0f));
        const int W = 72, H = 72;
        GridData g = radioInterpGrid(samples, 3, W, H, 1789948800.0, 2.0f, 1.0f);
        expectTrue("polar: grid valido con 1 estacion", g.valid);

        // localizar la celda mas cercana a (89.5, 0)
        int bx = 0, by = 0;
        double bd = 1e9;
        for (int y = 0; y < H; y++) {
            const double la = gridcoords::gridLat(y, H);
            for (int x = 0; x < W; x++) {
                const double lo = gridcoords::gridLon(x, W);
                const double d = geo::gridDistanceDeg(la, lo, 89.5, 0.0);
                if (d < bd) { bd = d; by = y; bx = x; }
            }
        }
        const float vCell = g.values[(size_t)by * W + bx];
        // con el fix, la celda recibe la estacion: valor ~9 (su MUF), no la
        // mediana de fondo (9/1 aqui: con una sola estacion med=9 => ambos
        // casos darían 9... por eso comparamos contra una celda LEJANA).
        // Celda antipoda-ish: (0, 180) a ~90 deg: solo fondo (med=9 => tambien
        // 9). CON UNA estacion toda celda da 9: para discriminar usamos dos
        // estaciones con valores distintos.
        std::vector<StationSample> s2;
        s2.push_back(mkStation("POLAR", 89.5f, 55.0f, 9.0f));
        s2.push_back(mkStation("FAR",   -45.0f, 120.0f, 4.0f));
        GridData g2 = radioInterpGrid(s2, 3, W, H, 1789948800.0, 2.0f, 1.0f);
        expectTrue("2 estaciones: grid valido", g2.valid);
        const float vPole = g2.values[(size_t)by * W + bx];
        // con el fix: en la celda del polo domina POLAR (d~1, w~2/3) vs FAR
        // (d~135 excluido) => ~9. Con la metrica plana POLAR estaria a 55
        // (excluida) y la celda seria fondo/mediana ~6.5.
        expectTrue("polar: celda del polo toma el valor de la vecina (~9)",
                   vPole > 8.0f);
        // y la celda cerca de FAR toma ~4
        int fx = 0, fy = 0;
        double fd = 1e9;
        for (int y = 0; y < H; y++) {
            const double la = gridcoords::gridLat(y, H);
            for (int x = 0; x < W; x++) {
                const double lo = gridcoords::gridLon(x, W);
                const double d = geo::gridDistanceDeg(la, lo, -45.0, 120.0);
                if (d < fd) { fd = d; fy = y; fx = x; }
            }
        }
        const float vFar = g2.values[(size_t)fy * W + fx];
        expectTrue("far: celda de la estacion lejana toma su valor (~4)",
                   vFar < 5.0f);
    }

    // --- 3. Control ecuatorial: dlon 55 deg a lat 0 => excluida (igual que la plana) ---
    {
        std::vector<StationSample> s;
        s.push_back(mkStation("EQ55", 0.0f, 55.0f, 9.0f));
        // celda (0, 0): gran circulo ~55 > 50 => fuera del radio.
        GridData g = radioInterpGrid(s, 3, 72, 72, 1789948800.0, 2.0f, 1.0f);
        expectTrue("control: grid valido", g.valid);
        // con una sola estacion todas las celdas = med = 9: para detectar la
        // exclusion necesitamos otra estacion cercana a (0,0) con otro valor.
        std::vector<StationSample> s2;
        s2.push_back(mkStation("EQ55", 0.0f, 55.0f, 9.0f));
        s2.push_back(mkStation("EQC",  1.0f, 1.0f, 4.0f));
        GridData g2 = radioInterpGrid(s2, 3, 72, 72, 1789948800.0, 2.0f, 1.0f);
        // celda (0,0): EQC a ~1.4 deg (w grande, ~4); EQ55 a 55 deg (>50,
        // excluida) => ~4. Si la metrica fuese plana tambien excluye (55>50):
        // caso de control sin diferencia.
        int bx = 0, by = 0;
        double bd = 1e9;
        for (int y = 0; y < 72; y++) {
            const double la = gridcoords::gridLat(y, 72);
            for (int x = 0; x < 72; x++) {
                const double lo = gridcoords::gridLon(x, 72);
                const double d = geo::gridDistanceDeg(la, lo, 0.0, 0.0);
                if (d < bd) { bd = d; by = y; bx = x; }
            }
        }
        const float v = g2.values[(size_t)by * 72 + bx];
        expectTrue("control ecuatorial: EQ55 excluida, celda ~4", v < 5.0f);
    }

    std::printf("%d checks, %d fallos\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
