# DW.60-S8 — PRE-REGISTRO: estado `stale` del viento y epoch de replay

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
123958a6740417554eb18e64717ab43e66c4f7aa` (merge PR #65, tras S7).
Worktree `ionosphere-dw60-s8`, rama `dw.60-s8-wind`.

Slice S8 del `PLAN-CORRECCION-CLAUDE.md`. Solicito veredicto de diseño;
**sin GO**.

## 1. Estado leído (no inferido)

`src/App.cpp`:

- `:2845-2849` `nowWall = std::time(nullptr)` y
  `dw = swdelay::sampleAt(lastWind->fullHist, nowWall)`. Es reloj de
  pared aunque índices/TEC sigan `replayEpoch`.
- `:2908-2910` y `:2922-2924`: si `dw.available` es falso, las capas
  magnetosfera y `swRiver` **no llaman** a `setSolarWind`, conservando
  el último valor indefinidamente (violación de estados honestos). Las
  flechas (`:2865`) sí usan defaults declarados.
- El flag `windStateMode` (`:260`, flag OFF por defecto) ya existe para
  el modo de visualización del viento en `swRiver`.

## 2. Cambio propuesto

1. Helper puro `src/Utils/WindFreshness.h`:
   `windStatus(double nowEpoch, double lastEpoch, double maxAgeSec)`
   → `{NoData, Fresh, Stale}` y `ageSec`. **Sin GL**.
2. En `App::Impl`: `double lastWindEpoch = 0.0` (epoch de la última
   muestra aplicada). Época efectiva: `replayMode && replayEpoch>0 ?
   replayEpoch : nowWall` para `sampleAt`.
3. Si no hay muestra válida o su edad > `maxAgeSec` (fijado a
   **1800 s**, 30 min), marcar `stale` y **dejar de empujar** el último
   valor; el HUD muestra `viento stale (+N min)` con la edad real. El
   modo `windStateMode` debe reflejarlo sin cambiar su significado.
4. Sin tocar `swdelay::sampleAt` ni el retardo L1 (x/v).

## 3. Oros pre-registrados

Nuevo `tests/test_wind_freshness.cpp` (puro):

| Caso | Oro |
|---|---|
| `lastEpoch=0` | `NoData` |
| edad 0 | `Fresh` |
| edad 1799 s | `Fresh` |
| edad 1801 s | `Stale`, `ageSec=1801` |
| `nowEpoch < lastEpoch` (reloj atrás) | `Stale`, sin edad negativa |
| Replay 2024‑05‑10 | `sampleAt` recibe el epoch de replay, no `nowWall`; se reporta el standoff de Shue antes/después con el mismo viento |

`ctest` rc=0 sin regresión sobre la base de **74** tests (→75).

## 4. Puerta visual, coste y alcance

- S8 cambia el estado del HUD y la alimentación de magnetosfera/río;
  se re-dispara DW.48 para **V12 (geospace)** con UI visible para leer
  el texto `stale`, 18 campos, pares estrictos, contraste 3×3,
  manifiesto SHA256 y veredicto por slice. Si no es medible →
  **NO VERIFICADA**; no se reutiliza PASS de V6. Log y PNG conservados
  con ruta citada (lección de S4).
- 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE
  (DW.50/DW.51); sin PASS de coste ni de frame. Sin Android; sin merge
  antes del veredicto de ejecución.

@IMPLEMENTADOR
