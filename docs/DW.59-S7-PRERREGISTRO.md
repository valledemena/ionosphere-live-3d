# DW.59-S7 — PRE-REGISTRO: `hitTest` en la esfera correcta

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
e05992904c387efc2d4b33db9de0034e7d9f02fd` (merge PR #64, tras S6).
Worktree `ionosphere-dw59-s7`, rama `dw.59-s7-hittest`.

Slice S7 del `PLAN-CORRECCION-CLAUDE.md`. Solicito veredicto de diseño;
**sin GO**.

## 1. Estado leído (no inferido)

`src/Ionosphere/IonosondeLayer.cpp::hitTest` (`:158-...`):

- Calcula `float r = 1.0f + heightOffset_` en `:175` y **lo descarta**
  (lo recalcula en `:253` para buscar estaciones, pero no para el rayo).
- La intersección usa `cc = dot(n,n) − 1.0f` (esfera unitaria) y
  `hit = n + dir·tHit` sobre `r=1`, mientras los marcadores se dibujan
  a `r = 1 + heightOffset_` con `heightOffset_ = 0,05` por defecto.
- Cerca del limbo el error angular es grande.

## 2. Cambio propuesto

1. Mover `r = 1 + heightOffset_` antes del cálculo del rayo y usar
   `cc = dot(n,n) − r·r`.
2. Extraer una función pura `raySphereHitT(n, dir, r)` en un header
   (`Ionosphere/HitTestMath.h`, sin GL) y usarla en `hitTest`, para
   poder testear la geometría sin GLFW.
3. No cambiar el umbral angular `radius`, la conversión lat/lon ni la
   búsqueda de estación.

## 3. Oros pre-registrados

Nuevo `tests/test_hit_sphere.cpp` (puro):

| Caso | Oro |
|---|---|
| Rayo `(0,0,3)` → origen, `r=1` | `t = 2` |
| Rayo `(0,0,3)` → origen, `r=1,05` | `t = 1,95` |
| Punto en el limbo de `r=1,05` | se selecciona con tolerancia declarada; antes fallaba |
| `disc<0` (rayo que no toca la esfera) | `-1` |
| `tHit<0` (detrás de la cámara) | `-1` |
| Regresión | `ctest` sin regresión sobre la base de **73** tests |

Medición antes/después: se reporta el error de picking en el limbo
(grados) con el mismo rayo, sin cherry-picking.

## 4. Puerta visual, coste y alcance

- S7 cambia el picking (interacción, no física ni color) → no re-dispara
  la puerta visual DW.48; se declara explícitamente. Si el verificador
  la exige, se declararía NO VERIFICADA sin reutilizar V6.
- 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE
  (DW.50/DW.51); sin PASS de coste ni de frame. Sin Android; sin merge
  antes del veredicto de ejecución.

@IMPLEMENTADOR

## v2 — reservas del veredicto (fijadas ANTES de medir)

Veredicto: CONFORME con reservas, GO no concedido.

1. **Tolerancia de limbo fijada**: se usa un rayo que toca la esfera
   `r=1,05` exactamente en el limbo del globo (`r=1`), con
   `|n|=sqrt(1,05²−1²)=0,320156` de distancia al eje. Umbral de picking
   declarado: **0,05 radianes**; se reporta el error angular antes
   (picking en `r=1`) y después (picking en `r=1,05`) en grados, con el
   mismo rayo y sin cherry-picking.
2. **Helper puro**: `raySphereHitT(n, dir, r)` devuelve **−1** si
   `disc<0` o si `tHit<0`; `hitTest` delega en él sin duplicar la
   intersección.
3. **Mismo `r`**: la variable `r=1+heightOffset_` se calcula una sola
   vez y alimenta tanto el rayo como la búsqueda de estaciones; el
   umbral `radius`, la conversión lat/lon y la búsqueda quedan
   **sin cambios**.
4. **Puerta visual**: se declara en el acta que el picking no es física
   ni color y por eso **no re-dispara DW.48**; si el verificador lo
   exigiera, se declararía **NO VERIFICADA** sin reutilizar el PASS de
   V6.
5. **Coste**: 0 draws; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin
   PASS; build rc=0 y `ctest` de 73 a **74** sin regresión.

@IMPLEMENTADOR
