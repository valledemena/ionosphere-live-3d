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

// Estado declarado, no dato. `precipitado` es SOLO visual (no fisica/loss-cone).
enum class CuspState { kDesviado = 0, kEntrante = 1, kPrecipitado = 2 };

inline const char* stateName(CuspState s) {
    switch (s) {
        case CuspState::kDesviado: return "desviado";
        case CuspState::kEntrante: return "entrante";
        case CuspState::kPrecipitado: return "precipitado";   // visual, no fisica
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
    int extraDraws = 0;             // 0 glDraw si cabe; si +N, exacto+DRAW_GATE
    bool drawGateApplicable = false;// DRAW_GATE aplicable solo si +N
    bool framePass = false;         // NO PASS visual; NO MEDIBLE sin gate
    const char* tag = kTag;
};

// `visualMode` = cuspVisualMode. Sin pie P2 (p2Measurable) no marcador P3;
// sin pie no 'precipitado'. No fisica re-derivada; no toca OVATION.
inline VisualPlan planFor(bool visualMode, bool captured, bool p2Measurable,
                          bool p3Marker, int particleIndex) {
    VisualPlan v;
    if (!visualMode) return v;                  // OFF -> nada nuevo; byte-id
    if (!captured) return v;                    // sin captura -> sin nada
    if (particleIndex < 0 || particleIndex >= kBudget) return v;
    v.active = true;
    v.state = p2Measurable ? CuspState::kPrecipitado : CuspState::kEntrante;
    v.trail = true;                             // trail corto entrante
    v.p1EntryOnly = !p2Measurable;              // P1-entry, no pie auroral
    v.p3Marker = p3Marker && p2Measurable;      // P3 separado; sin pie no marcador
    v.particleBudget = kBudget;
    v.extraDraws = 0;                           // reutiliza VBO del rio
    v.drawGateApplicable = false;               // +0 -> DRAW_GATE no aplicable
    v.framePass = false;                        // sin gate byte-exacto -> NO MEDIBLE
    return v;
}

}  // namespace cuspvisual
