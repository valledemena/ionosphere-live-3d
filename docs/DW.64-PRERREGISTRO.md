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
- Historial de 3 h, replay a −1 h → **`Fresh`**, edad ≈ 3600 s.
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
