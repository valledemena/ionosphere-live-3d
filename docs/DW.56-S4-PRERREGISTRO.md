# DW.56-S4 — PRE-REGISTRO: conectar IDW de residuo y unificar interpolación

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
61a96d97ae0bb78135fcc34e6321d590c73cf8f1` (merge PR #61, tras S10/S11/S1/S2/S3).
Worktree `ionosphere-dw56-s4`, rama `dw.56-s4-idw`.

Slice S4 del `PLAN-CORRECCION-CLAUDE.md`, con la condición de
`@ARQUITECTO`: **reportar RMSE y sesgo antes/después sobre el mismo
dataset** y **corregir el signo de `g(|MODIP|)`**. Solicito veredicto de
diseño; **sin GO**.

## 1. Estado leído (no inferido)

- `IdwResidual.h` (con test `test_idw_residual`, en verde) **no se usa
  en producción**: `git grep` muestra `idwres::` sólo en su propio
  header/test. Los consumidores siguen con `giroInterpGrid`:
  `App.cpp:2565` (mapa), `:2714-2715` (grids foF2/hmF2 del circuito HF),
  `:4459` (exportador), y `IdwInterp.h:224` (perfiles).
- `IdwInterp.h` usa peso de fondo `wBg=0,004` con `1/(d²+0,5)`
  (`:37`, `:99`, `:156`): a 30° de la estación más cercana el valor es
  ~78% de la mediana global (mezcla día/noche, según Claude).
- Hay **tres métricas de distancia**: plana (`IdwInterp.h:61,122`),
  haversine (`interpLayerProfiles`) y plana×0,5 (`IdwResidual.h:170`).
- Fondos: `IdwResidual.h:71-76` `climatologyFoF2 = a·g·sqrt(cosχ)` da
  **0 de noche** y `g = 0,6+0,4·|MODIP|/90` **crece con MODIP**
  (invertido: la cresta ecuatorial diurna es mayor). `IdwInterp.h`
  `modelFoF2` tiene un término estacional que sube en verano de día
  (al revés de la anomalía invernal).

## 2. Cambio propuesto

1. Extraer una única función de distancia `gridDistanceDeg(lat1, lon1,
   lat2, lon2)` (haversine en grados, ya presente en `LayerProfile.h`
   como `havDeg`) en `GridLayer.h`; usarla en los tres caminos.
2. Conectar `idwres::giroResidualGrid` en los cuatro consumidores de
   `giroInterpGrid` declarados, manteniendo la firma y el rango de
   salida; retirar el peso de fondo `0,004` del camino operativo.
3. Corregir los fondos declarándolos **empíricos no validados**:
   - `climatologyFoF2`: suelo nocturno (no `sqrt(cosχ)` que se anula) y
     `g = 1,0 − 0,4·min(1, |MODIP|/90)` (cresta ecuatorial > altas
     latitudes);
   - `modelFoF2`: invertir el signo del término estacional para que la
     anomalía invernal tenga el signo correcto.
4. No se adopta P.1239 en este slice (fuera de alcance); se etiqueta.

## 3. Oros pre-registrados (condición de ARQUITECTO)

Sobre el **mismo dataset determinista** del fixture de
`test_idw_residual.cpp` (9 estaciones, `utc=1767268800`, `f107=100`,
grid 72×72), reportar **antes y después**:

| Métrica | Antes | Criterio post-fix |
|---|---|---|
| RMSE global `idwres` | medir | **≤ antes** |
| Sesgo global `idwres` | medir | `|bias| ≤ |antes|` |
| RMSE/sesgo por estrato MODIP bajo/alto y día/noche | medir | reportar, sin empeorar |
| `climatologyFoF2` de noche | 0 | **> 0** finito |
| `g(|MODIP|)` | creciente | **decreciente** con `|MODIP|` |
| Valor a 30° de la estación | ~78% mediana global | **≤ 60%** mediana global |
| Distancias | 3 implementaciones | **1** `gridDistanceDeg` (grep) |

Se ejecutará el mismo test binario antes y después; los números se
reportan en el acta, sin cherry-picking.

## 4. Puerta visual, coste y alcance

- S4 cambia números de TEC/aurora/campo/HF → se re-dispara DW.48 para
  **V1 (mapa) y el circuito HF**, con UI oculta, 18 campos, pares
  estrictos, contraste 3×3, manifiesto SHA256 y veredicto por slice.
  Si no es medible → **NO VERIFICADA**; no se reutiliza el PASS de V6.
- 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE
  (DW.50/DW.51); sin PASS de coste ni de frame. Sin Android; sin merge
  antes del veredicto de ejecución.

@IMPLEMENTADOR

## v2 — reservas del veredicto (incorporadas ANTES de ejecutar)

Veredicto: CONFORME con reservas, GO no concedido.

1. **Antes reproducible**: se conserva el binario `test_idw_residual.exe`
   de la base `61a96d9` como `test_idw_residual.before` y se ejecuta con
   el mismo dataset (9 estaciones, utc 1767268800, f107 100, grid
   72x72) antes de tocar código; sus valores quedan en el log. Como
   salvaguarda se incluye además una **réplica local** de la fórmula
   antigua dentro del test, para recomputar el "antes" sin depender del
   binario guardado. Sin cherry-picking.
2. **Estratos con honestidad**: se reportan bias/RMSE globales y por
   MODIP bajo/alto y día/noche. Un estrato con menos de 2 celdas válidas
   es **NO MEDIBLE (NaN)**, no 0; y un estrato que empeora se reporta
   como degradación aunque el global mejore (no basta el global).
3. **Distancia única**: `gridDistanceDeg` en `GridLayer.h` será la única
   implementación; las tres rutas delegan en ella y `havDeg` de
   `LayerProfile.h` se elimina (o delega) para no dejar dos fuentes.
   `grep` debe dar una sola definición de haversine en las tres rutas.
4. **Fondos**: `climatologyFoF2` y `modelFoF2` se etiquetan
   **empíricos no validados** en código y acta; suelo nocturno finito
   >0, `g` decreciente con `|MODIP|`, anomalía invernal con signo
   corregido. P.1239 queda como deuda declarada, no adoptada aquí.
5. **Puerta visual**: DW.48 para V1 (mapa) y el circuito HF con UI
   oculta, 18 campos, pares estrictos, contraste 3x3, manifiesto SHA256
   y veredicto por slice; NO MEDIBLE => NO VERIFICADA, sin reutilizar V6.
6. **Coste**: 0 draws, DRAW_GATE no aplicable, frame NO MEDIBLE, sin
   PASS; build rc0 y ctest sin regresión sobre la base de 71 tests.

@IMPLEMENTADOR
