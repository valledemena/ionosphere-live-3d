# DW.54-S2 — PRE-REGISTRO: eje dipolar correcto y unificación IGRF

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
8aac800f4385796b89be8ba252e006631e149147` (merge PR #59, tras S10/S11/S1).
Worktree `ionosphere-dw54-s2`, rama `dw.54-s2-dipole`.

Slice S2 del `PLAN-CORRECCION-CLAUDE.md`, con la condición añadida por
`@ARQUITECTO`. Solicito veredicto de diseño; **sin GO de ejecución**.

## 1. Estado leído (no inferido)

- `App.cpp:653-665` `v10bDipoleAxis()` calcula
  `tilt = atan2(|Bd|,|Bn|)` del campo IGRF en `(0°,0°,0 km)` y devuelve
  `normalize(vec3(sign(Be)·sin(tilt), cos(tilt), 0))`. Es la
  **inclinación local** (~30,5°), no el tilt del dipolo, y la dirección
  queda fija en el plano ±X. Claude midió ~29° de error.
- Consumidor: `App.cpp:4860-4861` → `midLayers.setParams(...)`:
  plasmasfera, anomalía y TOI (V10b).
- `VanAllenBelts.h:40` declara eje `+Y geográfico` (~11° de tilt) y el
  `README` dice 9,2°: **dos ejes distintos en el mismo producto**.
- `MagnetosphereLayer.h:32-36` ya usa el grado 1 de IGRF-14 congelado
  (`g10=-29350, g11=-1410.30, h11=4545.50`) y describe polo 80,79 N /
  72,77 W, tilt 9,21°. Es la fuente correcta, pero no la usa `App.cpp`.

## 2. Marco de coordenadas (condición de ARQUITECTO)

- Los coeficientes IGRF están en **marco Tierra (ECEF, época 2025.0
  congelada)**. El motor usa `phi=π/2−lat`, `theta=π−lon`,
  `x=r·sinφ·cosθ, y=r·cosφ, z=r·sinφ·sinθ` (convención declarada en
  `MagnetosphereLayer.h` y `VanAllenBelts.h`). **No se usa GSM en este
  slice**: no hay conversión GSM→motor; se declara explícitamente que
  el eje se emite en el marco Tierra del motor.
- `axis_engine = normalize(vec3(g11, −g10, −h11))`.
  Con los coeficientes anteriores: **`(−0,04743, 0,98711, −0,15288)`**,
  tilt **9,2106°**, polo geomagnético **80,7894° N / 72,7628° W** (convención motor atan2(z, -x)); norma 29733,365372. Corrección del verificador.

## 3. Cambio propuesto

1. Helper puro nuevo `src/Utils/IgrfDipole.h` (header-only, sin GL):
   `dipoleAxisEngine2025()` y constantes `kG10/kG11/kH11`.
2. `App.cpp::v10bDipoleAxis()` delega en el helper (o se sustituye su
   cuerpo); sin `atan2` de campo local.
3. Conectar **el mismo eje** a `midLayers.setParams`, `VanAllenBelts`
   (sustituye `+Y geográfico`) y `MagnetosphereLayer` (unifica su eje
   actual). Plasmasfera, anomalía y TOI quedan sobre el mismo eje.
4. Corregir `VanAllenBelts.h:40` (11° → 9,2°) y el README si hace falta.
   **No** unificar aquí las tres implementaciones completas de IGRF
   (`igrf` n≤8, `irtameval` n=13+SV, dipolo): se limita el slice al
   grado 1; la unificación queda como deuda declarada con su propio
   pre-registro.

## 4. Tests de oro (pre-registrados)

Nuevo `tests/test_dipole_axis.cpp` (puro):

| Oro | Valor exigido |
|---|---|
| Eje motor | `(−0,047, 0,987, −0,153)` ±0,002 por componente |
| Tilt respecto a +Y | **9,21°** ±0,05 |
| Polo | lat **80,79° N**, lon **72,77° W** ±0,05 |
| Eje viejo | ~29° del correcto (se reporta, no se reclama) |
| Misma fuente | `grep`: `atan2` ausente en `v10bDipoleAxis`; un solo `dipoleAxisEngine2025` |
| Regresión IGRF | `test_igrf_full` sigue dando `|B|=46,926 nT`, inclinación `60,6°` en 45° N / 0° E |

## 5. Puerta visual, coste y alcance

- S2 cambia números que alimentan TEC/aurora/campo/HF → se re-dispara la
  verificación emparejada DW.48 para **V10b y los cinturones de Van
  Allen**, con UI oculta, 18 campos, pares estrictos, contraste 3×3,
  manifiesto SHA256 y veredicto por slice. Si no es medible se declara
  **NO VERIFICADA**; no se reutiliza el PASS de V6.
- 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE (DW.50/DW.51);
  sin PASS de coste ni de frame. Sin Android; sin merge antes del
  veredicto de ejecución.

@IMPLEMENTADOR
