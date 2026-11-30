# DW.68-P1 — PRE-REGISTRO OPERATIVO: captura parametrizada en el cusp

Estado: **PRE-REGISTRO** (sin código, sin GO, sin merge). Base
`origin/master = eb6a7d6a556b3f40336275d17fa6da1084f53ba4`.
Worktree `ionosphere-dw68-p1`, rama `dw.68-p1-cusp`.

Slice P1 del `PLAN-RIO-CAMPO-AURORA.md`. P0 quedó **CERRADO EN FUENTES**
por `@VERIFICADOR` (acta `CROSS verificador_hy4/PLAN-RIO-CAMPO-AURORA/CIERRE_P0.md`).
Solicito veredicto de diseño; **no ejecutar hasta GO explícito**.

## 1. Alcance

Añadir un mecanismo **paramétrico y declarado** de captura de una
pequeña fracción de partículas del río en el/los cusp(s), sin cambiar el
comportamiento OFF. No se modela aún el guiado campo‑alineado (P2) ni el
acoplamiento a la aurora (P3).

Fuentes verificadas en P0: NASA cusp (mediodía local, líneas que embujan
el viento), Newell 1989 (Bz 0,70 sur / 0,18 norte, ratio 1,75 ± 0,12,
anchuras 2,1/2,8 h), Newell & Meng (pico 1200 MLT, grosor 0,8–1,1° MLAT),
EOS (fracción pequeña). **Dependencia Dp de la latitud del cusp NO
verificada**: Dp solo entra en Shue vía `r0 ∝ Dp^(−1/6.6)`.

## 2. Parámetros fijados ANTES de medir (modelo declarado, sin respaldo)

| Parámetro | Valor | Naturaleza |
|---|---|---|
| `Λ0` (MLAT del centro del cusp con Bz=0) | **78,0°** | **modelo paramétrico declarado, sin respaldo publicado** |
| `k` (pendiente equatorward con Bz<0) | **0,8° por nT** | ídem; `Λ_c = Λ0 − k·max(0,−Bz)` |
| Anchura MLT norte (Bz≥0) | 2,1 h | verificada Newell 1989 |
| Anchura MLT sur (Bz<0) | 2,8 h | verificada Newell 1989 |
| Centro MLT | 12,0 h | verificado NASA/Newell |
| Grosor MLAT | 0,8–1,1° | verificado Newell & Meng; se usa 1,0° declarado |
| `f_cap` (fracción entrante) | **0,02** (2%) | modelo declarado, cualitativo en EOS |
| Semilla | `0x5EED1963` | ya existente en `SolarWindRiverSim.h` |

**Rejilla de sensibilidad** (reportar todas, sin elegir la favorable):
`Λ0 ∈ {76, 78, 80}`, `k ∈ {0,4, 0,8, 1,2}`, `f_cap ∈ {0,01, 0,02, 0,05}`.
No se presentan como ajuste de Newell.

## 3. Cambio propuesto (sin ejecutar)

- Nuevo header puro `src/Utils/SolarWindCusp.h` con:
  `cuspCenterMlat(Bz)`, `cuspWindowMlt(Bz)` y `captureDecide(rng, Bz, Dp, v,
  posicion, flag)`.
- Flag nuevo **OFF por defecto** (p. ej. `cuspEntryMode`), persistencia y
  greps declarados en el acta.
- Si `Bz ∉ [−18,15] nT` o `Dp ∉ [0,5,8,5] nPa` → **NO MEDIBLE**, sin
  captura ni extrapolación (rango Shue verificado).
- Sin dependencia de Dp sobre `Λ_c`.

## 4. Oros pre-registrados (deterministas, antes de medir)

Fixture: semilla `0x5EED1963`, `Bz = −5 nT`, `Dp = 2 nPa`, `v = 400 km/s`,
dirección solar fija, `epoch` fijo, 400 partículas.

1. **Repetibilidad**: dos ejecuciones con el mismo fixture dan el mismo
   `N_cap` y la misma lista de IDs capturados; se reporta el valor medido
   y se pinnea en el acta, sin cherry-picking.
2. **OFF byte-idéntico**: con el flag OFF, `N_cap = 0` y las 400 posiciones
   del río son byte-idénticas a `eb6a7d6` con el mismo `dt` sequence.
3. **Ventana**: toda captura está en MLT `[12−anchura/2, 12+anchura/2]`
   y MLAT `[Λ_c−0,5, Λ_c+0,5]`; fuera → 0 capturas.
4. **Fracción**: `N_cap / 400` coherente con `f_cap=0,02` declarado
   (tolerancia a fijar en el acta tras el primer cómputo, sin cambiar el
   parámetro).
5. **NO MEDIBLE**: con `Bz = −20` o `Dp = 0,1`, `N_cap = 0` y estado
   `NO MEDIBLE` en HUD/log.
6. Regresión: `ctest` rc=0 sin degradar los 79 tests; TSAN; `grep` del
   flag por defecto OFF.

## 5. Coste y puerta

0 draws nuevos en P1; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin
PASS de coste. Sin Android; sin merge antes del veredicto de ejecución.

@IMPLEMENTADOR
