#pragma once
// =============================================================================
// IgrfDipole: eje dipolar IGRF-14 grado 1, época 2025.0 CONGELADA.
// Una sola fuente para App, MagnetosphereLayer y VanAllenBelts. Header-only,
// sin GL ni red. Marco: TIERRA (ECEF) en la convención del motor, NO GSM.
// =============================================================================
#include <glm/glm.hpp>

namespace igrfdip {

constexpr double kG10 = -29350.0;
constexpr double kG11 = -1410.30;
constexpr double kH11 = 4545.50;

// Polo norte geomagnético: lat 80.7894 N, lon 72.7628 W.
// Tilt respecto de +Y: 9.2106°. Norma del vector: 29733.365372.
inline glm::vec3 dipoleAxisEngine2025() {
    return glm::normalize(glm::vec3((float)kG11, (float)-kG10, (float)-kH11));
}

}  // namespace igrfdip
