# DW.87-DF PR1 — PRE-REGISTRO (modelo campo v2 dipolo + B_eff, puro, sin GL)

**Estado**: PRE-REGISTRO. Sin merge sin V/A+GO. Sin PASS físico/visual/global.

## Objetivo

Implementar PR1 (puro, sin GL, sin wiring) del slice D-F (GLM 2026-12-04): módulo de campo magnético analítico de primer orden `B(r) = B_dip(IGRF g1, SM) + B_eff * z_SM`, con `B_eff` calibrado a `r0(Bz,Dp)` de Shue, y trazado RK2 determinista de líneas de campo. Sirve como base verificable para un futuro overlay visual (PR2) que haga coherentes las líneas con el estado Bz/Dp.

## Modelo (declarado)

- **Dipolo**: grado 1 IGRF (g10/g11/h11), en marco SM, igual convención que código actual.
- **Campo uniforme efectivo**: `B_eff = C * m / r0(Bz,Dp)^3`, `m=29350 nT*R_E^3` (magnitud dipolar |g10|). C es parámetro declarado de calibración (C=1 por defecto en PR1; se puede ajustar en prereg PR2 tras dry-run). **B_eff no es el IMF**; representa de forma agregada la compresión de corrientes de magnetopausa (Chapman-Ferraro 1er orden). Etiqueta obligatoria: "modelo analítico de primer orden, no dato medido, no Tsyganenko".
- **Nota dry-run (2026-12-04)**: B_eff norte (+z, compresión) dio 0 openTail en barrido simple (closed/outer). B_eff sur (-z, Dungey-like) produjo puntos neutros en eje ~12.3 R_E para bEff=31.12 nT (consistente con (2*B0/Be)^(1/3)); semillas bajo neutral point cerraban, sobre él salían a límite/neutral. Clasificación mejorada con `hitNeutral`. **No afirmar apertura polar en PR1**; semántica/signo/semillas/dominio requieren V/A y bandas de construcción medidas antes de PR2.
- **Trazado**: RK2 (midpoint) determinista, paso fijo ds declarado, integración en ambas direcciones desde semilla. Parada: `r < rMin`, `r > rMax`, `x_sm < xTail`, o `nSteps` max. Clasificación: cerrada si ambos extremos tocan esfera interna; abierta si un extremo alcanza cola/límite lejano.
- **Dominio**: SM. Conversión a Tierra/world solo en PR2 (wiring), usando marco existente A-F5.

## Fuera de alcance PR1

Sin GL, sin shaders, sin cambios en MagnetosphereLayer render, sin captura, sin RNG, sin cambio de comportamiento por defecto. No reabre DW.74. No PASS físico/visual/global.

## Entregables PR1

- `src/Utils/FieldLineModel.h` (o nombre equivalente): `dipoleFieldSm(...)`, `uniformEffFieldSm(...)`, `totalFieldSm(...)`, `traceFieldLine(...)`, tipos resultado (puntos, closed/open, stop reason).
- `tests/test_fieldline_model_df.cpp`: tests puros.

## Criterios V/A (PR1)

1. **Sin NaN/Inf** en dominio válido declarado (r en [1.02,25], Bz/Dp en rango Shue válido usado por proyecto).
2. **Determinismo**: mismas entradas => mismos puntos/clasificación bit a bit.
3. **Cerrada dipolo puro (B_eff=0)**: línea sembrada en día ecuatorial con L moderado cierra (ambos extremos en rMin). Consistencia con `sampleDipoleFieldLine` existente para caso dipolo puro (tolerancia declarada).
4. **Abierta con compresión**: para Bz sur / Dp que dé r0 pequeño y C=1, existe al menos K líneas sembradas en altas latitudes que clasifican como abiertas hacia cola (K fijado tras dry-run; si dry-run da 0, se registra y no se afirma apertura). **Banda de construcción, no física.**
5. **Coherencia r0**: B_eff crece cuando r0 decrece (monotonía por construcción).
6. **Sin cambio de comportamiento**: no se toca código existente; solo añade archivos nuevos + CMake test.

## Riesgos

- Calibración C y semillas pueden dar topología pobre; PR1 solo expone modelo y métricas, no visual.
- Marco SM/Tierra: PR1 queda en SM; PR2 debe usar conversión A-F5 única.
- No afirmar Tsyganenko, corrientes de anillo, cola real, ni física medida.

## Addendum V/A — semántica B_eff (2026-12-04, propuesta)

- `B_eff` es escalar con signo en el eje z_SM: `B = B_dip + (0,0,B_eff_z)`.
- **+B_eff_z (norte)**: compresión Chapman-Ferraro declarada (no IMF).
- **-B_eff_z (sur)**: superposición uniforme sur tipo Dungey declarada (no IMF medido). Permite estudiar separatriz/topología abierta en modelo 1er orden.
- PR1 no selecciona signo por Bz automáticamente; el signo es parámetro explícito. PR2 podrá mapear Bz->signo solo con prereg separado.
- **Bandas de construcción PR1** (no físicas): bEff magnitud monotónica con compresión; dipolo puro cerrado en seed moderada; determinismo; sin NaN/Inf; para B_eff sur, punto neutro de eje cerca de `(2*B0/|B_eff|)^(1/3)` (tolerancia declarada en test); semillas bajo/sobre separatriz muestran comportamiento esperado de modelo (inner+neutral/outer+neutral o equivalente por maxSteps).
- **No afirmar**: apertura polar real, cúspide medida, IMF, Tsyganenko, corrientes de anillo/cola real.

## Siguiente

PR2 (pre-registro separado): overlay GL flag OFF por defecto, wiring a estado vivo Bz/Dp/sol, smoke FBO, gates OFF byte-id/draws.