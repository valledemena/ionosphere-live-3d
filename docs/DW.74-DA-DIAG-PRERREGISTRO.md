# DW.74-DA — PRE-REGISTRO (diagnóstico observabilidad D1, sin cambio de captura)

**Estado**: PRE-REGISTRO. Sin merge sin V/A+GO. Sin PASS físico/visual/global.

## Objetivo

Confirmar con evidencia reproducible la hipótesis D1 (GLM 2026-12-04): el pie declarado usado por la puerta de captura se construye con sol hardcodeado (+X) en `cusp::footPoint`, por lo que su MLT evaluada en marco magnético con sol vivo se desplaza fuera de la ventana cusp, volviendo `inWindow` declarado falso y bloqueando capturas en app viva.

Diagnóstico puro. **No cambia captura, no cambia RNG, no cambia física, no cambia render.**

## Contexto

- `cusp::footPoint(float mlatDeg)` (`src/Utils/SolarWindCusp.h`) usa `sun=(1,0,0)` hardcodeado y dipolo hardcodeado; devuelve punto fijo en mundo dado `mlat`.
- `RiverSim::step()` (`src/Ionosphere/SolarWindRiverSim.h:235-241`) calcula `foot=footPoint(...)`, luego evalúa `magneticCoords(foot, frame, sunDir_, ...)` con `sunDir_` vivo para decidir `inWindow` y gatear captura RNG.
- P1c: `realInWindow=0` (NO CONFORME, PR #80 cerrado). P1d: `captured=9, footMeas=9, footInWin=0, inWinDeclared=0` en fixture sun=+X.
- Observación app viva reportada: `tested~386, inWinDecl=0, captured=0`.

## Métricas (solo observabilidad)

1. **D1 declarado-vs-sol**: para fixture pinneado (Bz=-5, Dp=2, IGRF 2025), calcular `foot=footPoint(Lambda_c)` y evaluar su `(mlat,mlt)` con `sunDir=(1,0,0)` y con al menos 3 direcciones de sol no-+X representativas (rotaciones). Reportar `inWindow` declarado por cada sunDir.
2. **D1 en sim**: ejecutar `RiverSim` con `sunDir=(1,0,0)` y con sunDir rotado; reportar `captured, tested, inWindowCount()` (inWindow real de partículas). Comparar declared-foot inWindow vs capturas.
3. **D4 distancia a boca** (observabilidad, no criterio): histograma mínimo de distancia 3D de partículas testeadas a boca cusp norte/sur (Shue θ_cusp, plano mediodía SM) en fixture; reportar cuántas pasan a d<2 R_E. Sin banda de aceptación.

## Invariantes / criterios

- No cambio de comportamiento: test es nuevo, no modifica código de producto.
- Invariantes: `0 <= inWindowCount <= tested <= kCount`; determinismo con fixture pinneado.
- **No criterio de aceptación [3,13]**. No PASS físico/visual/global.
- Si D1 se confirma (inWindow declarado false con sol rotado), se registra como evidencia diagnóstica; no implica fix en este slice.

## Fixture pinneado

seed 0x5EED1963, 600 pasos, dt=1/60, speed=400, bz=-5, density Dp=2 nPa, dipoleAxis IGRF 2025 engine, sun=(1,0,0) baseline; sun rotados para diagnóstico D1.

## Entregables

- `tests/test_dw74_da_diag.cpp` (pure logic, sin GL) — reporta métricas, asserts invariantes.
- Este doc.

## Fuera de alcance

Sin cambio a captura/RNG/física/render. Sin fix D1 en este slice. Sin PASS. Siguiente slice (si GO): D-B pre-registro fix marco pie, con V/A.