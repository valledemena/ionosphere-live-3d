#pragma once
// =============================================================================
// AuroraCuspMarker (DW.70-P3): marcador "entrada modelo" SEPARADO.
// PURO, sin GL, NO dibuja. MODELO PARAMETRICO DECLARADO, no dato medido.
// Opcion (b): no modula la curtain OVATION ni su salida medida; no se
// dibuja dentro del oval como dato OVATION; no setIntensity; sin RNG.
// P3 no reintroduce fisica de precipitacion ni cambia P1/P2.
// =============================================================================
#include <glm/glm.hpp>
#include <cmath>
#include <string>

#include "Utils/SolarWindTransport.h"   // swt::FootResult (P2)

namespace cuspaurora {

constexpr const char* kLabel = "entrada modelo";        // etiqueta honesta
constexpr const char* kTag = "modelo parametrico, no dato medido";
// OVATION: kThreshold=8 (AuroraCurtains.cpp). P3 NO toca OVATION.
constexpr float kOvationThreshold = 8.0f;

struct CuspMarker {
    bool active = false;          // solo con captura P1 + pie P2 measurable
    int particleId = -1;          // ID de particula P1
    // pie auroral P2 (Tierra + geografico + magnetica separadas)
    glm::dvec3 footTierra = glm::dvec3(0.0);
    double geoLatDeg = 0.0;
    double geoLonDeg = 0.0;
    double geoAltKm = 0.0;
    double magneticLatDeg = 0.0;
    double L = 0.0;
    double hFootKm = swt::kHFootKm;
    // honestidad explicita
    bool ovationDerived = false;      // NUNCA dato OVATION
    bool insideOvalOvation = false;   // no se liga a celda OVATION
    bool modulatesCurtain = false;    // (a) no aplicada
    bool measured = false;            // no es aurora medida
    const char* label = kLabel;
    const char* tag = kTag;
};

// C1 estricto: marcador SOLO si capturada + pie P2 measurable; sin pie no
// inventa; sin capturas no marcador; NO MEDIBLE no marcador.
inline CuspMarker markerFromFoot(bool captured, const swt::FootResult& fr, int particleId) {
    CuspMarker m;
    m.particleId = particleId;
    if (!captured) return m;          // sin captura -> sin marcador
    if (!fr.measurable) return m;     // sin pie P2 measurable -> sin marcador
    m.active = true;
    m.footTierra = fr.footTierra;
    m.geoLatDeg = fr.geoLatDeg;
    m.geoLonDeg = fr.geoLonDeg;
    m.geoAltKm = fr.geoAltKm;
    m.magneticLatDeg = fr.magneticLatDeg;
    m.L = fr.L;
    m.hFootKm = fr.hFootKm;
    // ovationDerived=false; insideOvalOvation=false; modulatesCurtain=false;
    // measured=false (valores por defecto, no se cambian).
    return m;
}

}  // namespace cuspaurora
