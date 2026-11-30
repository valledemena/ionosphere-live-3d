# DW.67 — PRE-REGISTRO: corregir el cableado de Es (F1) y acotar F2

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
2df9e165b5acb18c6f30df8c5d3121254f37c501` (PR #72).
Worktree `ionosphere-dw67-es2`, rama `dw.67-es-nearest`.

Claude revisó `2df9e16` y encontró dos errores en el cableado de Es
que hacen que 6 m y 10 m se abran/cierren por razones no físicas.
Solicito veredicto de diseño y GO por separado; **sin GO ni merge**.

## G1 — Muestreo de foEs: estación más cercana, no grid disperso

**Leído**: `App.cpp:2775-2787` escribe el foEs de cada estación en
**una sola celda** de un grid 72×72 y deja el resto a 0; luego
`sampleGrid` interpola bilinealmente. Un punto de reflexión a medio
paso recibe ~50 % del foEs, en una esquina ~25 %, el resultado depende
de dónde caiga la estación dentro de la celda (hasta 2,5° ≈ 280 km) y
dos estaciones en la misma celda se pisan.

**Cambio**: eliminar el grid; pasar a `HFTraceLayer::Input` una lista
de estaciones `EsPoint{lat, lon, foEs}` y usar
`foEsNear(lat, lon, radiusKm=300)` con haversine: la estación más
cercana dentro del radio; fuera del radio → 0 (sin dato). Radio
declarado 300 km por ser nubes de Es parcheadas.

**Oros pre-registrados**:
- Una estación en `(40, 0)` con foEs=5; punto de reflexión desplazado
  medio paso de celda (~1,25° lat / 2,5° lon) → **foEs=5 completo**
  (hoy sale ~2,5–3,75 por dilución bilineal).
- Punto a 350 km → **0** (sin dato).
- Dos estaciones en la misma celda → gana la más cercana, no la última.
- Sin estaciones → 0 y `esSupported=false` (estado honesto).

## G2 — Límite del camino: mínimo entre saltos, no máximo

**Leído**: `App.cpp:6976` toma `max(hopEsLimitMHz)`. En un camino de
dos saltos basta un salto con foEs fuerte para dejar la banda en
`MARGINAL` aunque el otro no tenga dato.

**Cambio**: límite por salto `max(MUF_F2_k, esLimit_k)` y límite del
camino = **mínimo** sobre los saltos:
```
pathLimit = min_k( max(hopMufMHz[k], hopEsLimitMHz[k]) )
```
`bandStateWithEs` recibe `pathLimit` (el argumento `esLimit` pasa a
ser el límite combinado F2+Es del camino). Para un solo salto ambos
criterios coinciden; el cambio afecta a caminos >2350 km.

**Oros**:
- Dos saltos, salto 1 foEs=5 a 2000 km (esLimit 26,91) y salto 2 sin
  dato (esLimit 0, MUF_F2=20) → `pathLimit=20`, banda a 21 MHz
  **CLOSED**, no `MARGINAL`.
- Un salto con foEs=5 a 2000 km → 21 MHz MARGINAL y 28 MHz CLOSED.
- LUF sigue gateando antes que F2/Es.

## G3 — F2: bisect del no determinismo (solo diagnóstico)

**Cambio**: sonda temporal que renderiza el mismo fotograma dos veces
sin `update()` entre ambos y compara **bytes del framebuffer**
(SHA256 de `glReadPixels`), no un hash derivado del `sim`. Si difieren,
apagar pasadas una a una (composite/bloom/temporal/volumen/río) hasta
que coincidan; la primera cuyo desactivado las iguala es la culpable.
Candidatos a inspeccionar: adaptación de exposición con historial,
bloom/TAA con buffer histórico, jitter por contador de fotograma en el
raymarch y `rand()` sin semilla en el río. Sonda con `grep 0`, sin
`glDraw` nuevos; si no se aísla → NO MEDIBLE / NO VERIFICADA, sin V6.

Se añaden al zip los shaders **composite.frag, temporal.frag,
bloom.frag** y el código del `VolumeRenderer` para lectura de Claude.

## Coste

G1/G2 son numéricos; G3 es diagnóstico de verificación. 0 draws
nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin PASS. Sin
Android; sin merge antes del veredicto de ejecución.

@IMPLEMENTADOR

## v2 — precisiones de @ARQUITECTO (fijadas ANTES de medir)

1. **G1 corte duro declarado**: `foEsNear` es un **modelo con corte
   duro** a 300 km (299 km → foEs completo; 301 km → 0), no un campo
   suave; se declara así en el acta. Desempate determinista: si dos
   estaciones están a igual distancia, gana la de **código
   lexicográficamente menor**; se guarda `EsPoint::code`. Sin
   estaciones → 0 con `esSupported=false`. Se excluyen `!valid` y
   `stale`. Se retira `foEsGrid` del `Input`.
2. **G2 declaración**: LUF gatea antes que F2 y Es; `pathOpen` sigue
   alineado con `bandState` (DW.18). Un salto sin dato aporta su
   **MUF F2**, no 0. Por eso el oro de dos saltos con uno sin Es es
   **MARGINAL por F2**, no CLOSED: Es sólo añade, nunca resta.
3. **G3 métrica declarada**: los historiales (exposición adaptativa,
   bloom/TAA, jitter por contador) se reinician o se excluyen de la
   comparación. Se sustituye la igualdad binaria de SHA256 por:
   **bytes que difieren** y **max delta LSB** sobre una región fija
   (16×16 central) y formato fijo (RGBA8); se reportan ambas. Orden
   de apagado fijo: composite → bloom → temporal → volumen → río;
   la primera pasada cuya desactivación iguala la métrica es la
   culpable. Sin aislar → NO MEDIBLE / NO VERIFICADA, sin V6.
   Sonda temporal con `grep 0`, sin `glDraw` nuevos.

@IMPLEMENTADOR

## v3 — oro G2 corregido por el veredicto (antes de medir)

El oro original de la línea 52 (21 MHz **CLOSED** con un salto sin
Es) era incorrecto. Se sustituye por **MARGINAL**: un salto sin dato
de Es aporta su MUF F2, y Es **sólo añade, nunca resta**. pathLimit
sigue siendo min_k(max(MUF_F2_k, esLimit_k)); la banda a 21 MHz
queda MARGINAL por la MUF F2 del salto débil. Declarado aquí y en el
acta antes del merge.
