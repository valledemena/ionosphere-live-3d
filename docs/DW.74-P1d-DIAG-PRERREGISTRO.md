# DW.74-P1d — PRE-REGISTRO (diagnóstico, sin cambio de captura)

**Estado**: PRE-REGISTRO. Sin merge sin V/A+GO. Sin PASS físico/visual/global.

## Objetivo
Medir, con fixture pinneado, dónde caen los pies P2 campo-alineados (`footTierra` medible) respecto a la ventana cusp declarada, para informar un futuro slice. **No cambia captura, no cambia RNG, no cambia física.**

## Contexto
- P1: captura paramétrica declarada sobre `cusp::footPoint(Λ_c, MLT=12)`. 
- P1c (PR #80, NO CONFORME, cerrado): captura per-partícula real dio `N_cap DESPUES=0`.
- Probe 2026-12-03 (fixture P1, 600 pasos, Dp=2, Bz=-5, IGRF 2025, sun+X): `captured=9, footMeas=9, footInWin=0, tested=376, inWinDeclared=0`.

## Métrica (solo observabilidad)
Para partículas con `footprintMeasurable(i)==true` en fixture pinneado:
- `footMeas`, `footInWin` (|dMlat|<=kMlatHalf && |dMlt-12h|<=wMlt/2), distribución mlat/mlt (min/max/mean) reportada.
- Invariantes: `0 <= footInWin <= footMeas <= kCount`. `captured/tested/inWinDeclared` reportados.
- **No criterio de aceptación [3,13]**. No PASS. Si footInWin==0, se registra como medición, no como FAIL de producto.

## Fixture pinneado
seed 0x5EED1963, 600 pasos, dt=1/60, speed=400, bz=-5, density Dp=2 nPa, dipoleAxis engine2025, sun=(1,0,0), cuspEntry=1, fieldAligned=1.

## Entregables
- `tests/test_p1d_foot_window_diag.cpp` (pure logic, sin GL) — reporta métricas, asserts invariantes.
- Este doc.

## Fuera de alcance
Sin cambio a captura/RNG/física/render. Sin merge sin V/A+GO.
