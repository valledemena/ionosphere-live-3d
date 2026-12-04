# DW.87 PR3 — PRE-REGISTRO (separatriz/cúspide declarada, modelo v2, flag OFF)

**Estado**: PRE-REGISTRO. Sin merge sin V/A+GO. Sin PASS físico/visual/global.

## Objetivo

Extender el overlay `fieldLineV2` (PR2, MagnetosphereLayer) para mostrar **separatriz/cúspide declarada por modelo** usando B_eff sur (-z_SM, C=-1), con clasificación de construcción por color. Objetivo: líneas de campo más coherentes con la topología Dungey-like del modelo de primer orden; no afirmar apertura polar real.

## Modelo y semántica (declarada)

- Usa `flmodel::totalFieldSm` + `traceFieldLine` (PR1).
- `B_eff_z = -C * |g10| / r0(Bz,Dp)^3`, con `C=1.0` declarado. **Signo sur (-z_SM)** = ingrediente de separatriz Dungey-like en este modelo. **B_eff no es IMF**. No hay mapeo automático Bz->signo real.
- Clasificación de construcción (no física medida): `closed` (ambos extremos inner) color naranja cálido; `hitNeutral || openTail || hitTail || (hitOuter && !closed)` color cian/violeta de separatriz-modelo. Etiqueta: “clasificación por trazador de modelo, no topología magnetosférica medida”.
- Semillas fijas declaradas (SM): lats {60,70,75,80,-60,-70,-75,-80}°, r {3,5,7,9,11,13,15} R_E, meridianos noon/midnight. Misma familia que PR2; pueden ajustarse solo si prereg se actualiza antes de implementar.
- Transformación SM->Tierra->engine: `swt::smFrameTierra(m,sun)` + `swt::fromFrame` + `(-x,y,-z)*kEarthRadiusUnits`, igual PR2.

## Flag / comportamiento

- `fieldLineV2` OFF por defecto (existente). OFF: 0 draws v2, byte-id/determinismo baseline preservado por smoke existente.
- ON: dibuja líneas v2 con B_eff sur y color por clasificación. Extra draws contados (`fieldLineV2Count()>0`).
- No altera magnetopausa/dipolo v1, no toca captura/RNG/SolarWindRiver, no reabre DW.86/DW.74.

## Criterios V/A

1. **OFF byte-id/comportamiento**: smoke PR2 existente sigue pasando (OFF v2Count==0, ON v2Count>0, ON!=OFF, determinista).
2. **ON determinista**: misma entrada Bz/Dp/sol/axis => mismo hash/count.
3. **Sin NaN/Inf** en vértices; guards GL/finito existentes.
4. **Clasificación presente**: con fixture Bz=-5,Dp=2, hay >=1 línea closed y >=1 línea no-closed/separatrix-modelo (conteo medido en test/smoke).
5. **B_eff sur efectivo**: `bEff_nT` usado con C=-1 (signo negativo) para v2; test unitario o smoke reporta signo.
6. **ctest/TSAN verde**; sin regresión.
7. **Smoke FBO**: 640x360, OFF/ON determinista, ON!=OFF, v2Count>0.

## Fuera de alcance / honestidad

No afirma líneas abiertas reales, cúspide real, reconexión, IMF, Tsyganenko, corrientes de anillo/cola real. `B_eff` no es IMF. Clasificación es construcción del trazador. No PASS físico/visual/global. No cambia captura/RNG/DW.74.

## Riesgos

- Separatriz visual puede confundirse con cúspide real; mitigar con labels/UI tooltip y prereg.
- Semillas pueden no producir líneas no-closed en algunos estados; test usa fixture fijo.
- Cambio de signo respecto PR2 cambia look ON; cubierto por prereg y smoke determinista (no hash fijo legado).