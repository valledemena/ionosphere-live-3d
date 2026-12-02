# DW.83-AF5 ? Pre-registro: frame contract sim-space -> Tierra en P1/P2

- **Slice**: bugfix A-F5 (bug-hunt-01, MEDIA, hip?tesis efecto).
- **Base**: `origin/master` post #88.
- **Problema**: `SolarWindRiverSim` usaba posiciones de part?cula en sim-space (`p`) directamente con marcos magn?ticos Tierra (`cusp::magneticFrame`/`swt::smFrameTierra`) y `sunDir_` Tierra. Cuando `rot_ != I` (sun != +X), esto mezcla marcos. Afecta P1b observabilidad (testedMlat/Mlt/inWindow) y P2 `computeFootprints` (pSm).
- **Cambio**: a?adir `rot_` (sim->world) en sim, setter `setRotation`; `SolarWindRiver::refreshRotation` lo sincroniza. En step P1b y computeFootprints, usar `rot_ * p` antes de marcos Tierra.
- **No-cambio**: default sun +X => rot_ identidad, comportamiento byte-id esperado igual. No toca `cusp::footPoint` hardcoded (deuda DW.74). No RNG/shaders/draws.
- **Frame contract declarado**: part?culas en sim-space; `rot_` mapea sim->Tierra/world; `sunDir_`, `axis_/mTierra`, frames SM/mag en Tierra. Render aplica `rot_` a posiciones.
- **Gates**: ctest completo 86/86 + skip 77. Especial atenci?n a p1_inwindow, cusp_capture, p2_conversion, solar_wind_transport, p4b/cusp_visual.
- **Honestidad**: fix de contrato de frames; no cierra DW.74, no PASS visual/f?sico, no valida end-to-end GSE/SM completo.
