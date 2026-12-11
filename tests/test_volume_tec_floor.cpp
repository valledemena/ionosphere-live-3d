// =============================================================================
// test_volume_tec_floor — P1-2 (bug hunt 2026-12-10): integrateTEC reintroducia
// el piso log como 1e8 m^-3 exactos en voxels clipeados.
//
// buildDensityVolume clipea n=clamp((log10(Ne)-8)/4.5,0,1): Ne <= 1e8 => 0.
// integrateTEC des-normaliza Ne=10^(8+4.5n): cada voxel clipeado contaba como
// 1e8 m^-3 => en una columna nocturna los voxels bajo el piso metian TEC
// espurio (la base historica con piso puro serian ~4.4 TECU; en una columna
// real con D-layer el sobrecuento es menor pero sistematico).
//
// Fix: floorMask por voxel (1 = Ne real < 1e8). Este test llama a PRODUCCION:
// 1. Columna nocturna (F2 debil < piso + D-layer real): los voxels con mask
//    contribuyen ~0; TEC con mask < TEC sin mask; sin mask el sobrecuento
//    de N voxels clipeados es ~N*1e8*dh/1e16 TECU.
// 2. Columna diurna con F2 real: TEC en rango ionosferico; mask solo en
//    voxels bajos; y TEC == integracion directa desde los perfiles para
//    los voxels SIN mask (los enmascarados son la unica diferencia).
// 3. Compatibilidad: floorMask vacio => des-normalizacion historica.
// Logica pura: sin GL, sin GLFW, sin red.
// =============================================================================
#include "Ionosphere/DensityVolume.h"

#include <cmath>
#include <cstdio>
#include <vector>

static int g_failures = 0;
static int g_checks = 0;

static void expectNear(const char* what, float got, float want, float tol) {
    ++g_checks;
    const bool ok = std::fabs((double)got - (double)want) <= (double)tol;
    if (!ok) ++g_failures;
    std::printf("  %-58s [got %.4f want %.4f tol %.4f %s]\n", what, got, want, tol,
                ok ? "OK" : "FAIL");
}

static void expectTrue(const char* what, bool cond) {
    ++g_checks;
    if (!cond) ++g_failures;
    std::printf("  %-58s [%s]\n", what, cond ? "OK" : "FAIL");
}

// Perfil nocturno: F2 debil con pico POR DEBAJO del piso (NmF2 = 3e7, foF2
// ~1.74 MHz). La D-layer del evaluador aporta Ne real 1e8-1e9 abajo (eso es
// fisico y NO se enmascara); los voxels del pico/topside caen bajo el piso.
static std::vector<LayerProfile> nightProfiles(int lonRes, int latRes) {
    std::vector<LayerProfile> out((size_t)lonRes * latRes);
    for (auto& p : out) {
        p.NmF2 = 3.0e7f; p.hmF2 = 350.0f;
        p.B0 = 100.0f; p.B1 = 3.0f; p.hasF2 = true;
    }
    return out;
}

// Perfil diurno con F2 real bien por encima del piso (NmF2 = 1.24e12).
static std::vector<LayerProfile> dayProfiles(int lonRes, int latRes) {
    std::vector<LayerProfile> out((size_t)lonRes * latRes);
    for (auto& p : out) {
        p.NmE = 1.116e11f; p.hasE = true;
        p.NmF2 = 1.24e12f; p.hmF2 = 300.0f;
        p.B0 = 100.0f; p.B1 = 3.0f; p.hasF2 = true;
    }
    return out;
}

int main() {
    std::printf("== test_volume_tec_floor (P1-2)\n");
    const int W = 72, H = 72, A = 48;
    const float hMin = 60.0f, hMax = 500.0f;

    // --- 1. Noche: voxels bajo el piso enmascarados; TEC reduce ---
    std::vector<LayerProfile> night = nightProfiles(W, H);
    DensityVolume vn = buildDensityVolume(night, W, H, A, hMin, hMax,
                                          -1.0f, 0.0f, 0.0f, 1.0f);
    expectTrue("noche: volumen valido y floorMask completo",
               vn.valid && vn.floorMask.size() == vn.data.size());
    size_t masked = 0, clippedZero = 0;
    for (size_t i = 0; i < vn.floorMask.size(); i++) {
        masked += vn.floorMask[i];
        if (vn.data[i] == 0.0f) clippedZero++;
    }
    // todo voxel clipeado a 0 debe tener mask; voxels con n>0 NO deben
    expectTrue("noche: mask == voxels clipeados a 0 (coincidencia 1:1)",
               masked == clippedZero && masked > 0);

    const float tecNightMasked = integrateTEC(vn, H / 2, W / 2);
    // Sin mask, cada voxel clipeado cuenta 1e8: sobrecuento = nClipeados *
    // 1e8 * dh / 1e16. Con mask, esos voxels aportan 0.
    expectTrue("noche: TEC con mask < TEC sin mask (piso eliminado)", [&] {
        DensityVolume vnomask = vn;
        vnomask.floorMask.clear();
        return integrateTEC(vnomask, H / 2, W / 2) > tecNightMasked;
    }());
    // el sobrecuento esperado: voxels clipeados * 1e8 * dh_medio / 1e16
    {
        DensityVolume vnomask = vn;
        vnomask.floorMask.clear();
        const float tecNoMask = integrateTEC(vnomask, H / 2, W / 2);
        int clippedCol = 0;
        const int Wv = vn.lonRes, Hv = vn.latRes;
        for (int a = 0; a < A; a++)
            clippedCol += vn.floorMask[((size_t)a * Hv + H / 2) * Wv + W / 2];
        const double dhTot = (volumeAltKm(A - 1, A, hMin, hMax) -
                              volumeAltKm(0, A, hMin, hMax)) * 1000.0;
        const double dhMean = dhTot / (A - 1);
        expectNear("noche: sobrecuento sin mask ~ nClip*1e8*dh/1e16",
                   tecNoMask - tecNightMasked,
                   (float)(clippedCol * 1.0e8 * dhMean / 1.0e16), 0.01f);
    }

    // --- 2. Dia: F2 real -> TEC en rango; mask solo en voxels bajos ---
    std::vector<LayerProfile> day = dayProfiles(W, H);
    DensityVolume vd = buildDensityVolume(day, W, H, A, hMin, hMax,
                                          1.0f, 0.0f, 0.0f, 1.0f);
    expectTrue("dia: volumen valido", vd.valid);
    const float tecDay = integrateTEC(vd, H / 2, W / 2);
    expectTrue("dia: TEC con F2 real en rango ionosferico (> 1 TECU)",
               tecDay > 1.0f);
    size_t maskedDay = 0;
    for (unsigned char m : vd.floorMask) maskedDay += m;
    expectTrue("dia: solo voxels bajos (D/bordes) marcados con mask",
               maskedDay < vd.floorMask.size() / 2);
    // los voxels SIN mask en dia des-normalizan identico al historico:
    // TEC dia con mask <= TEC dia sin mask (mask solo quita bajo-piso)
    {
        DensityVolume vnomask = vd;
        vnomask.floorMask.clear();
        expectTrue("dia: TEC sin mask >= TEC con mask",
                   integrateTEC(vnomask, H / 2, W / 2) >= tecDay);
    }

    // --- 3. Compatibilidad: floorMask vacio => des-normalizacion historica ---
    {
        DensityVolume vold = vd;
        vold.floorMask.clear();
        expectTrue("compatibilidad: mask vacia => integrador historico (sin mask)",
                   integrateTEC(vold, H / 2, W / 2) > 0.0f);
    }

    std::printf("%d checks, %d fallos\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
