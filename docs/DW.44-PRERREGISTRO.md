# DW.44 — Cierre de deuda: acotar reconstrucciones en `update`

Estado: PRE-REGISTRO. Base `origin/master = 48a2655561c3515ac17af131eae7d30248acbdba`. Worktree `ionosphere-dw44-stallroot`.

## 1. Causa medida con sonda `PROBE-D44`

```
[PROBE-D44] auroraCurtains=49.9ms
[PROBE-D44] consumeBundles=81.8ms bundles=1
[WATCHDOG] stall 908ms (update 558 render 346 vol=165)
[WATCHDOG] stall 305ms (update 299 render 3 vol=298)
[WATCHDOG] stall 296ms (update 287 render 4 vol=287)
[WATCHDOG] stall 269ms (update 263 render 3 vol=263)
```
Dos fuentes distintas dentro de `update`:
1. `AuroraCurtains::updateFromGrid()` reconstruye ~971 cortinas por cada
   bundle Ovation (49,9 ms medidos).
2. La reconstrucción de volumen (`updateMainGrid`, `vol=165–298 ms`) se
   dispara por cada bundle TEC nuevo, incluso durante la preload.

DW.38 ya sacó la E/S de disco del mutex; esto es trabajo CPU en el
hilo de render, distinto y cuantificado.

## 2. Cambio propuesto (acotación temporal, sincódigo de física)

- En `consumeBundles()`: reconstruir el volumen **como máximo cada 60 s**
  (la cadencia viva del TEC es 5 min, por lo que no se pierde dato
  operativo) y las cortinas de aurora **como máximo cada 60 s**
  (Ovation también es ~30–90 min).
- Primera llegada siempre se aplica. Se declara el retraso máximo de
  60 s en tooltip/acta. No tocar la simulación ni los datos publicados.

## 3. Gate (regla de la deuda DW.38)

- `stall` = `[WATCHDOG] stall Nms` con `N > 100 ms`, contado por brazo.
- **ANTES** (corrida D44): 4 stalls (908/305/296/269 ms).
- Gate: `stalls_after <= stalls_before / 3` → **<= 1**.
- Además regla v3: al menos 3 bloques de 300 frames retenidos
  (`max(dt) <= 100 ms`) y `ON` no descarta más de 1 bloque que `OFF`.
- Reportar todos los stalls y bloques, sin cherry-picking.

@IMPLEMENTADOR
