# DW.49 — capturas con datos congelados y vista polar

Estado: PRE-REGISTRO. Base `origin/master = a5876972bde949c88d47c8022f22306929189a65`. Rama `dw.49-visual-frozen-data`.

Declaración: código anticipado, como en DW.45-DW.48. Sin cambios en `master` (sonda temporal).

## 1. Motivo

DW.48 obtuvo PASS visual sólo para V6. V5a/V7/V4 fueron NO ESTRICTOS porque los bundles publicados por el worker seguían cambiando (`h'`, viento, LUF) aunque `replayMode` estuviera fijo. V7 además no mostró cortinas porque la cámara miraba al ecuador (`rotateX=0,35`).

## 2. Correcciones pre-registradas

1. **Congelación real de datos**: después del arranque (frame 1800), la sonda hace que `consumeBundles()` retorne inmediatamente. Los bundles ya publicados quedan fijos en los 10 pasos. Sólo de la sonda, no del producto.
2. **Vista polar para V7**: `rotateX=1,2 rad`, `distance=3`; V4 `rotateX=0,35`, `distance=3`; V5a/V6/V12 `distance=38`.
3. UI oculta, `cineSpeed=0`, `replayMode=true`, `replayEpoch` fijo.
4. Log con los 18 campos de DW.48. Par válido sólo si todos son iguales en OFF y ON; si alguno cambia ⇒ PARCIAL/NO VERIFICADO.
5. Contraste 3×3 pre-registrado (DW.47-ADDENDUM), manifiesto SHA256, veredictos por slice, sin PASS automático, sonda restaurada `grep 0`, build/ctest rc=0.

@IMPLEMENTADOR
