#pragma once
// =============================================================================
// CuspVisual (DW.71-P4): presentacion visual OPCIONAL, pura, sin GL.
// Flag `cuspVisualMode` OFF por defecto. MODELO PARAMETRICO, no dato medido.
// Esta capa NO dibuja ni concluye PASS visual; solo computa un plan honesto.
// Gate byte-exacto real (glReadPixels + SHA256 + 3 bloques/brazo) va aparte;
// sin el, el resultado visual es NO MEDIBLE / NO VERIFICADA.
// =============================================================================
#include <glm/glm.hpp>

namespace cuspvisual {

constexpr int kBudget = 400;            // presupuesto P1 kCount (<=400 o declarado)
constexpr const char* kTag = "modelo parametrico, no dato medido";

// Estado declarado, no dato. K3 (v5): `precipitado-modelo` es SOLO visual:
// NO es loss-cone, NO es fisica de precipitacion, NO es dato medido.
enum class CuspState { kDesviado = 0, kEntrante = 1, kPieModelo = 2 };

inline const char* stateName(CuspState s) {
    switch (s) {
        case CuspState::kDesviado: return "desviado";
        case CuspState::kEntrante: return "entrante";
        case CuspState::kPieModelo:
            return "precipitado-modelo (modelo, no fisico)";
        default: return "desviado";
    }
}

struct VisualPlan {
    bool active = false;
    CuspState state = CuspState::kDesviado;
    bool trail = false;             // trail corto para entrantes
    bool p1EntryOnly = false;       // P1-entry, no pie auroral
    bool p3Marker = false;          // marcador P3 separado; no dato
    int particleBudget = kBudget;   // <=400
    int extraDraws = 0;             // contribucion DECLARADA por particula:
                                    // 1 (trail) + 1 si marcador P3. NO son
                                    // draws GL por particula; el frame agrega
                                    // hasta +2 draws (1 GL_LINES trails + 1
                                    // GL_POINTS markers) solo si hay ambos;
                                    // conteo real medido: lastFrameDrawCalls().
    bool drawGateApplicable = false;// DRAW_GATE aplicable solo si +N
    bool framePass = false;         // NO PASS visual; NO MEDIBLE sin gate
    const char* tag = kTag;
};

// `visualMode` = cuspVisualMode. Sin pie P2 (p2Measurable) no marcador P3;
// sin pie no 'precipitado-modelo'. No fisica re-derivada; no toca OVATION.
inline VisualPlan planFor(bool visualMode, bool captured, bool p2Measurable,
                          bool p3Marker, int particleIndex) {
    VisualPlan v;
    if (!visualMode) return v;                  // OFF -> nada nuevo; byte-id
    if (!captured) return v;                    // sin captura -> sin nada
    if (particleIndex < 0 || particleIndex >= kBudget) return v;
    v.active = true;
    v.state = p2Measurable ? CuspState::kPieModelo : CuspState::kEntrante;
    v.trail = true;                             // trail corto entrante
    v.p1EntryOnly = !p2Measurable;              // P1-entry, no pie auroral
    v.p3Marker = p3Marker && p2Measurable;      // P3 separado; sin pie no marcador
    v.particleBudget = kBudget;
    // R4: contribucion declarada por particula activa: 1 (trail) + 1 si
    // marcador. El frame NO multiplica por particula: kBudget=400 comparte
    // draws overlay; frame agrega hasta +2 (GL_LINES+GL_POINTS) segun haya
    // trails/marcadores; conteo real medido por lastFrameDrawCalls().
    v.extraDraws = 1 + (v.p3Marker ? 1 : 0);
    v.drawGateApplicable = true;                // +N -> DRAW_GATE aplicable
    v.framePass = false;                        // sin gate byte-exacto -> NO MEDIBLE
    return v;
}

}  // namespace cuspvisual
