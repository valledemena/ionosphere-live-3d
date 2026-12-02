# DW.85-AF5 ? Pre-registro: cobertura rot_!=I

- **Slice**: cobertura de test para A-F5 (condici?n V/A DW.83).
- **Base**: `origin/master` post #90.
- **Cambio**: a?adir caso en `tests/test_p1_inwindow.cpp` que compara sim identidad vs rot_ 90deg alrededor de Y + sunDir rotado; verifica finitud y diferencia en mlat/mlt observada (rot_ aplicada).
- **No-cambio**: sin cambio de producci?n.
- **Gates**: ctest completo.
- **Honestidad**: cobertura de wiring; no PASS visual/f?sico.
