# DW.76-VH1 ? Pre-registro: limpiar estado al desactivar cuspEntry

- **Slice**: bugfix V-H1 (hallazgo verificaci?n independiente 2026-12-02).
- **Base**: `origin/master 61ffacc`.
- **Estado**: pre-registro m?nimo para bugfix de invariante OFF; sin GO externo separado dado permiso general del usuario, pero se mantiene protocolo de veredicto antes de merge.

## Problema
`setCuspEntry(false)` solo pon?a `cuspEnabled_=false`. `captured_/tested_/testedMlat_/testedMlt_/testedInWindow_/footMeas_/footRes_` permanec?an con valores viejos. Con `fieldAligned_` activo, `computeFootprints()` pod?a seguir emitiendo pies/marcadores/planes visuales tras toggle ON->OFF. OFF no se restauraba por toggle.

## Cambio propuesto
- `SolarWindRiverSim::setCuspEntry(false)`: limpiar arrays de estado cusp/P2 (captured, tested, testedMlat/Mlt/InWindow, footMeas, footRes). No tocar posiciones, velocidades, RNG, ni par?metros.
- `step()`: computar footprints solo si `fieldAligned_ && cuspEnabled_`.

## No-cambio
- ON path sin cambios sem?nticos.
- Sin RNG extra. Sin cambio de shaders/draws. Sin cambio de P4b hashes ON/OFF esperados en r?gimen normal (OFF de inicio sigue igual; toggle ahora restaura estado limpio).

## Gates
- Compila Release.
- `test_p1_inwindow` pasa con caso V-H1 nuevo: tras ON->OFF, counts/flags/markers/footprints = 0; tras steps posteriores siguen 0.
- `test_cusp_capture`, `test_cusp_visual`, `test_solar_wind_river` pasan.
- ctest completo antes de PR/merge.

## Honestidad
Bugfix de estado/higiene; no cambia f?sica, no cierra DW.74, no a?ade PASS visual/f?sico.
