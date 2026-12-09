# DW.74-CHAIN-MEASURE-P1 — PRERREGISTRO (medición fixture cadena ON, sin cambio producción)

**Estado**: PRERREGISTRO BORRADOR. Requiere V/A+GO antes de implementar. Sin PASS físico/visual/global.

## Objetivo

Medir con fixture determinista la cadena declarada ON (DC-P1 kernel boca + PR3 pEntrySm/transporte + DD-P2 guidance + DE-P1 funnel contadores) vs OFF. Solo test/obs; **sin cambio en código de producción**.

## Alcance

- Añadir test `test_dw74_chain_on_measure.cpp` (solo test). Sin modificar `src/`.
- Fixture: Bz=-5, Dp=2nPa, speed=400, sun=+X, axis IGRF2025, 600 pasos, dt=1/60.
- Casos: OFF todo; ON mouth capture; ON mouth+entrySm transport (implícito); ON + guidance; ON + funnel (contador capa). Reportar métricas.

## Métricas (obs)

- `captured/tested/inWindow` (sim).
- `hasEntrySm==captured` cuando mouth ON.
- footprint measurable count / sample lat/lon ranges (modelo declarado).
- guidance effect: posiciones byte-diff ON vs OFF guidance.
- funnel: contadores smoke existentes (no GL en este test; se referencia smoke).

## Criterios V/A

1. **Sin cambio src/** (diff vacío fuera de tests/docs/CMakeLists test entry).
2. **Determinismo** por caso.
3. **OFF baseline** coincide con default conocido.
4. **ON cadena** produce valores finitos y coherentes con PRs previos (bandas construcción).
5. **ctest/TSAN verde**.

## Honestidad

Medición de modelo declarado. No PASS físico/visual/global. DW.74 pausado como físico.