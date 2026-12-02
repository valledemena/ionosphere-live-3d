# DW.80-AF1 ? Pre-registro: hemisferio sur en transportToFoot

- **Slice**: bugfix A-F1 (bug-hunt-01 / plan-verify-01, ALTA).
- **Base**: `origin/master 1affa30` (post #84).
- **Problema**: `transportToFoot` calculaba `lambdaF = acos(cosF)` en [0,pi/2] y pon?a `footSm.z = sin(lambdaF)` siempre positivo. Pierde signo de `pEntrySm.z`/lambdaE; pie SUR se mapea a NORTE. Afecta P2 footprints, P3 marcador, P4d conector.
- **Cambio**: `lambdaF = copysign(acos(cosF), lambdaE)`. `magneticLatDeg` queda con signo. `Lcheck` se mantiene (cos de signed igual).
- **No-cambio**: hemisferio norte sin cambio; OFF byte-id P2 sin cambio; sin RNG/shaders/draws.
- **Gates**: `test_solar_wind_transport` pasa con caso SUR a?adido (measurable, z<0, magneticLatDeg<0, |lambda| magnitud igual). ctest completo antes de merge.
- **Honestidad**: bugfix f?sico P2; no cierra DW.74, no PASS visual/f?sico.
