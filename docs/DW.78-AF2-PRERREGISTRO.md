# DW.78-AF2 ? Pre-registro: guardas NaN/inf en Shue/obstaclePush

- **Slice**: bugfix A-F2 (plan-verify-01).
- **Base**: `origin/master 61ffacc`.
- **Problema**: `shuemath::radius()` diverge en theta=pi (cola nocturna); `obstaclePush()` devolv?a inf y contaminaba posiciones con NaN/inf. Fuera de validez num?rica no hab?a guardas.
- **Cambio**: en `obstaclePush`, si r/rmp/push no son finitos o rmp<=0, devolver 1.0f (sin empuje). No cambia comportamiento en casos v?lidos finitos.
- **No-cambio**: sin cambio de f?sica Shue v?lida; sin RNG; sin draws.
- **Gates**: `test_solar_wind_river` pasa con casos theta=pi/NaN a?adidos; ctest completo antes de merge.
- **Honestidad**: guardia num?rica, no validaci?n f?sica de cola Shue.
