# DW.48 — capturas sin UI y con estado HF completo

Estado: PRE-REGISTRO. Base `origin/master = a5876972bde949c88d47c8022f22306929189a65`. Worktree `ionosphere-dw47-visual2` (rama nueva `dw.48-visual-no-ui`).

Declaración: código anticipado, como en DW.45-DW.47.

## 1. Hallazgo decisivo de DW.47

El verificador amplió el panel Circuit y encontró que `h'`, elev, MUF,
FOT y LUF **cambiaban entre OFF y ON** aunque el campo `muf` logueado
(`lastRadio->latest.muf = 32,57`) fuera constante. Es el panel, no el
campo logueado, lo que muestra el estado real del circuito. Por eso
V7/V4/V6 no fueron atribuibles.

## 2. Correcciones pre-registradas

1. **`hideUI = true`** desde el inicio: el panel Circuit y el modal
   "Downloading live data" desaparecen de las capturas.
2. Primera captura en el frame **1800** (tras `Initial fetch pass done`)
   y paso 600 hasta 6000, para evitar el modal.
3. Log por paso con los 12 campos anteriores **más**
   `hVirtualKm, elevDeg, hfMuf, hfFot, hfLuf, nHops` leídos de
   `impl->hfTrace.result()`. Un par es **válido** sólo si **todos** son
   iguales en OFF y ON; si cualquiera cambia ⇒ PARCIAL/NO VERIFICADO.
4. Cámara, orientación, `cineSpeed=0`, replay y `replayEpoch` fijos;
   vista por slice como en DW.47.
5. Contraste 3×3 y manifiesto SHA256 como en DW.47; veredictos por
   slice; sin PASS automático; sonda restaurada `grep 0`, build/ctest
   rc=0.

@IMPLEMENTADOR
