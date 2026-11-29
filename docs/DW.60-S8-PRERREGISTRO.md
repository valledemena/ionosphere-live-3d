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

## v2 — reservas fijadas ANTES de medir (incluye la decisiva)

Veredicto: CONFORME con reservas, GO no concedido.

1. **Época de referencia de la edad (decisiva)**: se define una sola
   época efectiva `epochEff = replayMode && replayEpoch>0 ? replayEpoch
   : std::time(nullptr)`. Esa misma época se pasa a
   `swdelay::sampleAt` y contra ella se mide
   `ageSec = max(0, epochEff − muestra.timestamp)`. Así en replay con
   muestra de 2024‑05‑10 la edad es 0 (Fresh), no años; en vivo se mide
   contra el reloj de pared. **No se usa `nowWall` para la edad en
   replay.**
2. **`windStateMode`**: sigue siendo **sólo preferencia del usuario**
   (flag OFF por defecto) para la visualización del río. El estado
   Fresh/Stale es independiente: se muestra en el HUD y se empuja a las
   capas, pero **no fuerza ni cambia** el flag.
3. **Puerta visual sin contaminar HUD**: los pares A_OFF/B_ON se capturan
   con **UI oculta**, como en los slices anteriores. La línea `stale`
   se verifica por **log stderr** (`[Wind] stale +N min`), no por píxeles
   ni OCR. Por tanto no se reintroduce el HUD dinámico que invalidó
   V7/V4/V6 en DW.47; si el verificador exigiera comparación visual del
   texto, se declararía **NO VERIFICADA** sin reutilizar V6.
4. **Reloj atrás**: `ageSec = max(0, epochEff − lastEpoch)` (nunca
   negativo) y el estado es **Stale** cuando `epochEff < lastEpoch`
   (anomalía de reloj declarada), con `ageSec=0`.
5. **Standoff de Shue**: se reporta **antes y después** con el **mismo
   viento** y la época de replay, indicando la entrada al rayo usada por
   el cálculo; sin cambiar el viento para forzar el resultado.
6. **Coste**: 0 draws; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin
   PASS; `ctest` de 74 a **75** sin regresión.

**Precisión de estado**: el código actual usa un `SolarWindSample{}`
por defecto (400 km/s, 5 cm⁻³, Bz 0) para las flechas cuando no hay
dato; las capas que no reciben `setSolarWind` **conservan su último
valor**. S8 **marca ese caso como Stale y deja de empujar** el último
valor; **no inventa un valor nuevo**.

@IMPLEMENTADOR
