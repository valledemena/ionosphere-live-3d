# DW.38 — Bug de 90,8 MB: E/S de disco dentro de `tecHistMutex`

Estado: PRE-REGISTRO (sin código). Base `origin/master` =
`3f5f41ac8fcd955040ad456e3dcac5f22654fde2`. Worktree `ionosphere-dw41-stall`,
rama `dw.41-update-stall`.

## 1. Hallazgo (leído, no inferido)

`App::pushHistoryFrame()` (`App.cpp:4129`) hace, **dentro de
`std::lock_guard<tecHistMutex>`**:

- `teccache::saveFrame(...)` → escritura de disco por frame;
- `teccache::removeFrame(...)` al expulsar el más viejo por el cap 432.

El preload de arranque (`App.cpp:1441-1451`) llama a
`pushHistoryFrame` desde el hilo de precarga para cada frame
(`History preload: 391 cached + 38 fetched, 90,8 MB red`), manteniendo
el mutex durante la E/S. Mientras tanto el hilo de render entra en
`consumeBundles()` (`App.cpp:2188`), que también llama a
`pushHistoryFrame` (`:3910`) y **se bloquea en el mutex**.

Evidencia observada en múltiples sesiones: `[WATCHDOG] stall 23094ms
(poll 0 update 23094 render 88 swap 2 ... bundles=7)`, y con ello el
gate de frame completo became NO MEDIBLE en DW.27/DW.30 y siguiente.

## 2. Cambio propuesto (mínimo, sin redesign)

En `pushHistoryFrame()`:

1. Bajo el mutex: dedup, copiar el frame, insertar en `tecHist`,
   calcular el `dropTs` si se supera el cap. **Sin E/S**.
2. Fuera del mutex: `saveFrame(frame)` y `removeFrame(dropTs)`.
3. Nada más cambia: mismo cap 432, mismo dedup ~240 s, mismos archivos.

`restoreTecCache()` y el resto del pipeline quedan intactos.

## 3. Criterio binario (falsable)

1. `cmake --build` rc=0; `ctest` rc=0 con 68 tests; diff limitado a
   `App.cpp` (y doc); tests sin cambios.
2. **Antes** (medido en la sesión actual, con sonda): número de
   `[WATCHDOG] stall > 100 ms` con `update` dominando durante los
   primeros 120 s; y bloques de `dt` con max > 100 ms.
3. **Después**: mismos 120 s, mismo working dir y estado de red;
   gate = `stalls_after <= stalls_before / 3` y, además, al menos
   **3 bloques de 300 frames con max(dt) <= 100 ms** (regla v3 de
   DW.30), de modo que el gate de frame completo vuelva a ser medible.
4. Se reportan todos los bloques y stalls, sin cherry-picking.
5. Visual NO APLICABLE (no toca render).

@IMPLEMENTADOR
