#pragma once
// =============================================================================
// HitTestMath: interseccion rayo-esfera para picking. Puro (glm matematico,
// sin GLFW/GL). DW.59-S7: la esfera es la de los marcadores, r=1+offset.
// Devuelve -1 si el rayo no toca la esfera o si el impacto queda atras.
// =============================================================================
#include <glm/glm.hpp>

namespace hittest {

inline float raySphereHitT(const glm::vec3& n, const glm::vec3& dir, float r) {
    const float b = glm::dot(n, dir);
    const float cc = glm::dot(n, n) - r * r;
    const float disc = b * b - cc;
    if (disc < 0.0f) return -1.0f;
    const float tHit = -b - sqrtf(disc);
    if (tHit < 0.0f) return -1.0f;
    return tHit;
}

}  // namespace hittest
