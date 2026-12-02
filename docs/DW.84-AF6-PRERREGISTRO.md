# DW.84-AF6 ? Pre-registro: magneticFrame zref sin discontinuidad

- **Slice**: bugfix A-F6 (bug-hunt-01, BAJA).
- **Base**: `origin/master` post #89.
- **Problema**: `cusp::magneticFrame` eleg?a `zref=(0,0,1)` si `|m.z|<0.9` else `(1,0,0)`, causando discontinuidad en |m.z|==0.9 y posible degeneraci?n.
- **Cambio**: usar `zref=(0,0,1)` por defecto; si `cross(m,zref)` es degenerado, fallback a (1,0,0) y luego (0,1,0). Preserva caso normal IGRF; elimina salto en 0.9.
- **No-cambio**: eje dipolo normal sin cambio; sin RNG/shaders/draws.
- **Gates**: `test_cusp_capture` con casos A-F6 (ortonormalidad/finito alrededor de 0.9 y polo). ctest completo.
- **Honestidad**: fix de robustez; no PASS visual/f?sico.
