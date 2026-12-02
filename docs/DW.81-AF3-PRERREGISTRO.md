# DW.81-AF3 ? Pre-registro: propagar sunDir a sim

- **Slice**: bugfix A-F3 (bug-hunt-01, MEDIA-ALTA).
- **Base**: `origin/master` post #86.
- **Problema**: `SolarWindRiver::setSunDirection` actualizaba `sun_` y `refreshRotation()` pero no `sim_.setSunDirection(sun_)`. La f?sica P1/P2 (magnetic coords, smFrameTierra) usaba sunDir_ stale (default 1,0,0) mientras render rotaba.
- **Cambio**: llamar `sim_.setSunDirection(s)` en cada setSunDirection v?lido (antes del threshold de rotaci?n). Render rotation threshold sin cambio.
- **Frame contract**: `sunDir_`/`mTierra_` en sim son frame Tierra/world; part?culas en sim-space con `rot_` solo para render. Consistente con App.cpp que pasa world dirs.
- **No-cambio**: sin RNG/shaders/draws. Comportamiento cambia solo cuando sun != (1,0,0) - corrige f?sica.
- **Gates**: ctest completo 86/86 + skip 77. Test GL de wiring no headless; verificaci?n por inspecci?n + no-regresi?n ctest.
- **Honestidad**: bugfix wiring f?sico; no cierra DW.74, no PASS visual/f?sico.
