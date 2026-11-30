# DW.64 — PRE-REGISTRO: segunda ronda tras la revisión de Claude

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
77fadbffb0cd54bb27343ef4ac7161ae062d28b2` (PR #69).
Worktree `ionosphere-dw64-claude2`, rama `dw.64-claude2`.

Claude revisó el zip corregido y planteó tres puntos nuevos. Solicito
veredicto de diseño y GO por separado para cada corrección; **sin GO
ni merge**.

## R1 — C1 en replay: edad contra la última muestra válida en el cursor

**Diagnóstico (confirmado por lectura)**: `windStatus(replayEpoch,
fullHist.back().timeUtc)` cae en "reloj atrás" cuando el replay cae
dentro del historial, aunque existan muestras con `timeUtc <=
replayEpoch` que `sampleAt` sí usaría. El test actual sólo cubre un
replay de 2024 sin historial.

**Cambio**: `sourceEpoch = max{ s.timeUtc : s en fullHist, s.timeUtc
<= nowForStatus }` (válida y finita). Si el conjunto está vacío →
`NoData` (no `Stale` por reloj atrás). `nowForStatus` sigue siendo
`replayEpoch` en replay y reloj de pared en vivo (regla V11b).
La edad se mide como `max(0, nowForStatus − sourceEpoch)`.

**Oros pre-registrados** (antes de medir):
- [SUPERSEDIDO/RETIRADO] Historial de 3 h, replay a -1 h: el oro de edad ~3600 s Fresh era imposible (maxAge=1800 s) y queda RETIRADO; oro vigente en v3 con timestamps exactos (0 s / 300 s / NoData).
- Replay anterior a la primera muestra → **`NoData`**.
- Sin historial → `NoData` (ya cubierto).
- Reportar el valor anterior (`Stale`, edad 0) a lado, sin cherry-picking.

## R2 — Experimento de fondo (a–e) para S4/C4

**Motivo**: la medición de C4 mostró degradación en todos los estratos;
Claude apunta al fondo ad hoc de `climatologyFoF2`, no al IDW. C4 está
revertido; esto es un experimento de diagnóstico, **no una reactivación**.

**Mismo dataset** (12 estaciones, `utc` y `f107` del fixture),
leave-one-out real (retener la estación predicha), RMSE global y por
estratos fijados (día `cosχ>0,2`, MODIP `<45°`/`>=45°`), `<2` celdas →
NaN:
- (a) mediana global;
- (b) fondo solo;
- (c) fondo + residuo;
- (d) mediana + residuo sobre la mediana;
- (e) persistencia de la misma estación a la misma hora local en las
  últimas 24–72 h.

Se reportan **las cinco** variantes y todos los estratos aunque
empeoren. Criterio: identificar si (b) peor que (a) ⇒ problema de
climatología; no se adopta ninguna variante sin nuevo veredicto.

**Comprobación de producción**: el mismo harness sobre
`giroResidualGridVar` frente a `giroInterpGrid` (S4 dejó `idwres` en el
mapa y los grids HF var 0/2), reportando RMSE por estrato. Declarar
explícitamente si esos consumidores quedaron peor que antes.

**Nota**: `residualMetrics` no es leave-one-out; mide el error del
fondo en las propias estaciones. Se declara como tal.

## R3 — Verificación visual determinista

**Motivo**: los últimos slices acabaron 37/37, 30/30, 33/33 bloques
descartados por `dt_max` (320 ms–1,6 s), con la deuda DW.38‑bundles.

**Cambio propuesto**: modo de verificación con `dt` fijo (1/60)
inyectado en el `now` que alimenta Van Allen, río y flechas, con
replay congelado; o, alternativamente, descartar **sólo la ventana de
calentamiento** en vez de bloques sueltos. Se pre-registra la primera
opción; la segunda se usaría si el verificador la prefiere.

**Oros**: al menos **3 bloques retenidos** consecutivos por brazo,
pares A_OFF/B_ON estrictos, 18 campos, contraste 3×3, manifiesto
SHA256 y veredicto por slice. Si no se retiene ningún bloque →
**NO MEDIBLE / NO VERIFICADA**, sin reutilizar V6.

## Coste y alcance

R1/R2 son numéricos y de diagnóstico; R3 sólo añade un modo de
verificación. 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO
MEDIBLE; sin PASS de coste. Sin Android; sin merge antes del veredicto
de ejecución de cada corrección.

@IMPLEMENTADOR

## v2 — precisiones de @ARQUITECTO (fijadas ANTES de medir)

Veredicto: CONFORME CONDICIONADO, sin GO.

1. **R1 / oro coherente con la fórmula**: `sourceEpoch = max{s.timeUtc
   : s válida y finita, s.timeUtc <= nowForStatus}`; si el conjunto
   está vacío → `NoData`. Se declaran dos fixtures distintos:
   - **A (cursor DENTRO del historial)**: historial continuo de 3 h
     `[now−3h, now]`, replay a `now−1h` → la muestra más reciente
     `<= cursor` está en el cursor, luego **edad ≈ 0 s → `Fresh`**
     (no 3600 s; el oro anterior era inconsistente).
   - **B (cursor ANTERIOR a la primera muestra)**: replay a
     `now−4h` → **`NoData`**.
   - Sin historial → `NoData`. El esquema anterior se reporta a lado
     (`Stale` por reloj atrás), sin cherry-picking.
2. **R2 / ventana exacta de (e) y campos de R3**: la persistencia
   (e) usa muestras con antigüedad en **[24 h, 72 h]** inclusive
   respecto de cada observación, y la **misma hora local ±1 h**;
   fuera de eso no se considera persistencia. La lista de los **18
   campos** de R3 es: `block, arm, cpu_p50, cpu_p95, dt_max,
   discarded, replayEpoch, auroraEpoch, dist, rx, ry, kp, speed, h,
   elev, mapVar, muf, luf`. Contraste 3×3: nueve celdas de la imagen
   (3×3 sobre el área central) con `|A−B| > 0` declaradas como
   diferencia apreciable; se reportan las nueve, no se eligen las
   favorables. Se mantiene declarado que `residualMetrics` **no es
   leave-one-out**; no se adopta variante (a–e) sin veredicto nuevo.
3. **R3 / modo de verificación, no producción**: el `dt` fijo `1/60`
   y el replay congelado se declaran **modo de verificación**; la app
   en vivo no los produce. Si el veredicto visual se diera sobre un
   estado que la app nunca produce, **no sería evidencia útil** y se
   declararía NO MEDIBLE/NO VERIFICADA. La alternativa de descartar
   sólo la ventana de calentamiento queda pre-registrada aquí y debe
   ser **simétrica entre brazos** (misma ventana A_OFF y B_ON), no
   filtrado a posteriori. Con 0 draws, `DRAW_GATE` no aplica; sin
   bloques retenidos → NO MEDIBLE / NO VERIFICADA, sin reutilizar V6.

@IMPLEMENTADOR

## v3 — oro R1 con timestamps exactos (verificado por el verificador)

Fixture: `t0 = now − 10800`; **19 muestras** con `timeUtc = t0 + i·600`
para `i = 0..18` (3 h, paso 600 s); `maxAge = 1800 s` sin cambios.
Regla: `sourceEpoch = max{s.timeUtc válida y finita : s.timeUtc <=
nowForStatus}`; si el conjunto está vacío → `NoData`.

| Cursor | `nowForStatus` | Última muestra ≤ cursor | Edad | Estado |
|---|---|---|---|---|
| A `t0+7200` (`now−3600`) | cursor | `t0+7200` | **0 s** | `Fresh` |
| A2 `t0+7500` (`now−3300`) | cursor | `t0+7200` | **300 s** | `Fresh` |
| B `t0−600` (`now−11400`) | cursor | ninguna | — | `NoData` |

Con el esquema anterior (`windStatus(cursor, hist.back().timeUtc)`),
A y A2 dan `Stale` con `ageSec=0` por reloj atrás; se reportan a lado.
Sin historial → `NoData`. `nowForStatus = replayEpoch` en replay y
reloj de pared en vivo (regla V11b).

@IMPLEMENTADOR
