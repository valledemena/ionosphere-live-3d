# DW.50 — causa del p95 > 26 ms en el frame

Estado: PRE-REGISTRO. Base `origin/master = a5876972bde949c88d47c8022f22306929189a65`. Rama `dw.50-p95-root`.

Declaración: sonda temporal restaurada al terminar; sin cambios en `master`.

## 1. Hecho

Con DW.38 (E/S fuera del mutex) y DW.44 (volumen/cortinas acotados a
60 s), los stalls >100 ms desaparecieron (4→0), pero los bloques de
300 frames siguen teniendo **p95 ≈ 29–31 ms**, por encima del umbral
26 del gate v3. Eso mantiene PARCIALes los veredictos de coste.

## 2. Método pre-registrado

Sonda que mide, por frame:
- duración total de `App::update()` y de `App::consumeBundles()`;
- duración total de `App::render()`;
y escribe `[P95-D50] update=X consumeBundles=Y` o `render=Z` cuando
alguna supera **40 ms** (umbral declarado antes de medir).

Se corre 120 s con el mismo working dir/cache, se cuentan las líneas
por fase y se identifica la dominante. No se aplica ningún filtro
"cherry-picking": se reportan todas las líneas.

## 3. Criterio

1. Identificar la fase dominante en los picos (update vs render, y
   dentro de update si `consumeBundles` explica el pico).
2. Proponer una mitigación falsable con gate pre-registrado:
   `p95_after <= 26 ms` en al menos 3 bloques de 300 frames, con
   cámara/epoch/replay fijos y reportando todos los bloques.
3. Sonda restaurada `grep 0`, build rc=0, `ctest` rc=0 68/68.

@IMPLEMENTADOR
