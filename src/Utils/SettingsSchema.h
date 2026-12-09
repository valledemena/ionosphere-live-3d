#pragma once
// M-10c/d: esquema tipado de settings.cfg (capa DECLARATIVA de validacion).
//
// NO cambia el valor que la app aplica hoy: los branches de loadSettings
// siguen haciendo su normalizacion/clamp. coerce() reproduce exactamente esa
// normalizacion (clB = !=0, (int) = trunc, clamp) y ademas EXPLICA por stderr
// cuando el valor es raro. hasRange = (lo < hi): un rango de ancho cero no se
// declara.
#include <cmath>
#include <cstddef>
#include <string>

namespace schemastg {

enum class Type { Bool, Int, Float };

struct Spec {
    const char* key;
    Type type;
    double lo, hi;   // rango [lo,hi] solo si lo < hi
};

inline constexpr Spec kSpecs[] = {
    {"altKm", Type::Float, 100.0, 800.0},
    {"anomalyEnabled", Type::Bool, 0.0, 0.0},
    {"atmoIntensity", Type::Float, 0.25, 2.0},
    {"atmoQuality", Type::Int, 0.0, 1.0},
    {"aurOpacity", Type::Float, 0.0, 1.5},
    {"auroraCurtainsEnabled", Type::Bool, 0.0, 0.0},
    {"auroraVisible", Type::Bool, 0.0, 0.0},
    {"bloomEnabled", Type::Bool, 0.0, 0.0},
    {"bloomIntensity", Type::Float, 0.0, 3.0},
    {"bloomMipEnabled", Type::Bool, 0.0, 0.0},
    {"bloomStrength", Type::Float, 0.0, 2.0},
    {"bloomThreshold", Type::Float, 0.0, 1.0},
    {"camDist", Type::Float, 0.0, 0.0},
    {"camRX", Type::Float, -1.5, 1.5},
    {"camRY", Type::Float, 0.0, 0.0},
    {"cineSpeed", Type::Float, 0.005, 0.3},
    {"cinematicGrade", Type::Bool, 0.0, 0.0},
    {"cloudAmt", Type::Float, 0.0, 1.0},
    {"cmeLayerVisible", Type::Bool, 0.0, 0.0},
    {"colormapOverride", Type::Bool, 0.0, 0.0},
    {"dLayerEnabled", Type::Bool, 0.0, 0.0},
    {"dofEnabled", Type::Bool, 0.0, 0.0},
    {"dofStrength", Type::Float, 0.0, 12.0},
    {"dstRingVisible", Type::Bool, 0.0, 0.0},
    {"electrojetVisible", Type::Bool, 0.0, 0.0},
    {"es3dEnabled", Type::Bool, 0.0, 0.0},
    {"explodeFactor", Type::Float, 1.0, 5.0},
    {"exposure", Type::Float, 0.2, 2.5},
    {"faradayMode", Type::Int, 0.0, 1.0},
    {"faradayScale", Type::Float, 0.2, 4.0},
    {"faradayVisible", Type::Bool, 0.0, 0.0},
    {"frameStats", Type::Bool, 0.0, 0.0},
    {"geoPanelOpen", Type::Bool, 0.0, 0.0},
    {"geoWinH", Type::Float, 260.0, 900.0},
    {"geoWinW", Type::Float, 260.0, 700.0},
    {"geoWinX", Type::Float, -100.0, 3840.0},
    {"geoWinY", Type::Float, 0.0, 2160.0},
    {"giroMode", Type::Int, 0.0, 3.0},
    {"giroPointSize", Type::Float, 3.0, 30.0},
    {"giroStationsVisible", Type::Bool, 0.0, 0.0},
    {"godraysEnabled", Type::Bool, 0.0, 0.0},
    {"gradeCA", Type::Float, 0.0, 0.02},
    {"gradeGrain", Type::Float, 0.0, 0.15},
    {"gradeVignette", Type::Float, 0.0, 1.0},
    {"greylineVisible", Type::Bool, 0.0, 0.0},
    {"heliosphereView", Type::Bool, 0.0, 0.0},
    {"hfFreqMHz", Type::Float, 1.0, 30.0},
    {"hfTraceVisible", Type::Bool, 0.0, 0.0},
    {"instancedParticles", Type::Bool, 0.0, 0.0},
    {"isoBands", Type::Bool, 0.0, 0.0},
    {"labelsVisible", Type::Bool, 0.0, 0.0},
    {"lut3dEnabled", Type::Bool, 0.0, 0.0},
    {"lutContrast", Type::Float, 0.5, 2.0},
    {"lutLift", Type::Float, 0.0, 0.25},
    {"lutSaturation", Type::Float, 0.0, 2.0},
    {"magnetosphereFieldLineV2", Type::Bool, 0.0, 0.0},
    {"magnetosphereMouthFunnel", Type::Bool, 0.0, 0.0},
    {"magnetosphereVisible", Type::Bool, 0.0, 0.0},
    {"manualColormap", Type::Int, 0.0, 3.0},
    {"moonCrossingEnabled", Type::Bool, 0.0, 0.0},
    {"nightLevel", Type::Float, 0.05, 1.0},
    {"outerShell", Type::Bool, 0.0, 0.0},
    {"parkWinH", Type::Float, 240.0, 1000.0},
    {"parkWinW", Type::Float, 380.0, 1400.0},
    {"parkWinX", Type::Float, -100.0, 3840.0},
    {"parkWinY", Type::Float, 0.0, 2160.0},
    {"parkerPanelOpen", Type::Bool, 0.0, 0.0},
    {"peakShellVisible", Type::Bool, 0.0, 0.0},
    {"physicalSkyEnabled", Type::Bool, 0.0, 0.0},
    {"pipVisible", Type::Bool, 0.0, 0.0},
    {"plasmaEnabled", Type::Bool, 0.0, 0.0},
    {"probeMarkersEnabled", Type::Bool, 0.0, 0.0},
    {"refShellsVisible", Type::Bool, 0.0, 0.0},
    {"reliefAmp", Type::Float, 0.0, 0.1},
    {"reliefOn", Type::Bool, 0.0, 0.0},
    {"replaySpeed", Type::Float, 0.5, 8.0},
    {"satellitesVisible", Type::Bool, 0.0, 0.0},
    {"shellColormap", Type::Int, 0.0, 3.0},
    {"shellOpacity", Type::Float, 0.0, 2.0},
    {"showAtmosphere", Type::Bool, 0.0, 0.0},
    {"showEarth", Type::Bool, 0.0, 0.0},
    {"showStars", Type::Bool, 0.0, 0.0},
    {"showTerminator", Type::Bool, 0.0, 0.0},
    {"sliceLatA", Type::Float, -90.0, 90.0},
    {"sliceLatB", Type::Float, -90.0, 90.0},
    {"sliceLonA", Type::Float, -180.0, 180.0},
    {"sliceLonB", Type::Float, -180.0, 180.0},
    {"sliceOn", Type::Bool, 0.0, 0.0},
    {"sliceSrc", Type::Int, 0.0, 2.0},
    {"solWinH", Type::Float, 260.0, 1000.0},
    {"solWinW", Type::Float, 420.0, 1400.0},
    {"solWinX", Type::Float, -100.0, 3840.0},
    {"solWinY", Type::Float, 0.0, 2160.0},
    {"solarPanelOpen", Type::Bool, 0.0, 0.0},
    {"stormSwell", Type::Bool, 0.0, 0.0},
    {"sunProduct", Type::Int, 0.0, 1.0},
    {"sunVisible", Type::Bool, 0.0, 0.0},
    {"sunWinH", Type::Float, 200.0, 700.0},
    {"sunWinW", Type::Float, 200.0, 700.0},
    {"sunWinX", Type::Float, -100.0, 3840.0},
    {"sunWinY", Type::Float, 0.0, 2160.0},
    {"swArrowMode", Type::Int, 0.0, 1.0},
    {"swArrowScale", Type::Float, 0.2, 4.0},
    {"swArrowsVisible", Type::Bool, 0.0, 0.0},
    {"swRiverVisible", Type::Bool, 0.0, 0.0},
    {"tecCacheEnabled", Type::Bool, 0.0, 0.0},
    {"tecCacheMaxAgeH", Type::Float, 1.0, 168.0},
    {"tecColVisible", Type::Bool, 0.0, 0.0},
    {"tecOpacity", Type::Float, 0.0, 2.0},
    {"tecVisible", Type::Bool, 0.0, 0.0},
    {"temporalAccum", Type::Bool, 0.0, 0.0},
    {"tfSimulation", Type::Bool, 0.0, 0.0},
    {"thickFieldLines", Type::Bool, 0.0, 0.0},
    {"toiEnabled", Type::Bool, 0.0, 0.0},
    {"toneMap", Type::Bool, 0.0, 0.0},
    {"vanAllenVisible", Type::Bool, 0.0, 0.0},
    {"volumeMode", Type::Int, 0.0, 1.0},
    {"volumeOpacity", Type::Float, 0.0, 2.5},
    {"volumeVisible", Type::Bool, 0.0, 0.0},
    {"voyWinH", Type::Float, 220.0, 1000.0},
    {"voyWinW", Type::Float, 380.0, 1400.0},
    {"voyWinX", Type::Float, -100.0, 3840.0},
    {"voyWinY", Type::Float, 0.0, 2160.0},
    {"voyagerPanelOpen", Type::Bool, 0.0, 0.0},
    {"westFordVisible", Type::Bool, 0.0, 0.0},
    {"whistlerVisible", Type::Bool, 0.0, 0.0},
    {"windStateMode", Type::Bool, 0.0, 0.0},
    {"wsprArcsVisible", Type::Bool, 0.0, 0.0},
};

inline constexpr std::size_t kSpecCount = sizeof(kSpecs) / sizeof(kSpecs[0]);

inline const Spec* find(const std::string& key) {
    for (const Spec& s : kSpecs)
        if (key == s.key) return &s;
    return nullptr;
}

inline bool hasRange(const Spec& s) { return s.lo < s.hi; }

// Ajusta v EXACTAMENTE como lo haria la app hoy y, si hubo ajuste, lo explica.
inline double coerce(const Spec& s, double v, std::string& why) {
    if (s.type == Type::Bool) {
        const double norm = (v != 0.0) ? 1.0 : 0.0;   // identico a clB(v)
        if (!(v == 0.0 || v == 1.0)) why = "booleano fuera de {0,1} (normalizado)";
        return norm;
    }
    if (s.type == Type::Int) {
        const double t = std::trunc(v);
        if (t != v) why = "entero no exacto (truncado)";
        return t;
    }
    if (hasRange(s)) {
        if (v < s.lo) { why = "por debajo del rango (clamp)"; return s.lo; }
        if (v > s.hi) { why = "por encima del rango (clamp)"; return s.hi; }
    }
    return v;
}

}  // namespace schemastg
