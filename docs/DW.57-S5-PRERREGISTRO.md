# DW.57-S5 — PRE-REGISTRO: registro de rejilla esquinas vs centros

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
8e1350240b9f951b21581879a7ddd06ff8ae9863` (merge PR #62, tras S4).
Worktree `ionosphere-dw57-s5`, rama `dw.57-s5-grid`.

Slice S5 del `PLAN-CORRECCION-CLAUDE.md`, con la condición de
`@ARQUITECTO`: **una única fuente `gridLat`/`gridLon` con oro de celda**.
Solicito veredicto de diseño; **sin GO**.

## 1. Estado leído (no inferido)

- **Centros**: `DensityVolume.h:35,38,206,209` usa
  `−90 + 180·(i+0,5)/latRes` y `−180 + 360·(j+0,5)/lonRes`;
  `IdwResidual.h:177,179,217,219` igual.
- **Esquinas**: `IdwInterp.h:34-35,52,62 ; 93-94,110 ; 151,176` usa
  `−90 + (180/H)·i` y `−180 + (360/W)·j` (sin `+0,5`).
- **Muestreo**: `HFTraceLayer.h:205-216` `sampleGrid` calcula
  `fy=(lat+90)·h/180`, `fx=(lon+180)·w/360` (esquinas) y clampéa;
  no envuelve el antimeridiano (eso es S6, fuera de aquí).
- Desfase: media celda = **1,25° en latitud** y **2,5° en longitud**
  (~10 min de hora local). El `cosχ` de `interpLayerProfiles`
  (esquinas) no coincide con el de `buildDensityVolume` (centros).

## 2. Cambio propuesto

1. Nuevo `src/Utils/GridCoords.h` (puro, sin GL):
   ```cpp
   gridLat(i, n) = -90.0 + 180.0 * (i + 0.5) / n;
   gridLon(j, n) = -180.0 + 360.0 * (j + 0.5) / n;
   latToGridIndex(lat, n) / lonToGridIndex(lon, n)  // inversas
   ```
2. Usar esas funciones en `DensityVolume.h`, `IdwInterp.h` (tres
   bucles) e `IdwResidual.h` (dos bucles). `HFTraceLayer::sampleGrid`
   pasa a muestrear sobre centros restando `0,5` a `fx`/`fy` antes del
   bilinear (sin tocar el clamp de S6).
3. Sin cambiar el número de celdas (72×72), el orden de los buffers ni
   la firma de las funciones.

## 3. Oro pre-registrado

Nuevo `tests/test_grid_coords.cpp` (puro):
- `gridLat(36,72)=1,25°`, `gridLon(36,72)=2,5°`; inversas exactas.
- **Oro de celda**: una estación situada exactamente en el centro
  `(gridLat(i,72), gridLon(j,72))` con un pico de foF2 debe producir el
  valor máximo **en esa misma celda** en los cuatro consumidores:
  `giroInterpGrid`, `idwres::giroResidualGridVar` (var 0 y 2) y
  `sampleGrid` sobre el grid resultante. Antes, el pico caía en la
  celda vecina por el desfase de media celda.
- Reportar el desplazamiento medido antes (en índices) y después (0).
- `ctest` rc=0 sin regresión sobre la base de **71** tests (→72).

## 4. Puerta visual, coste y alcance

- S5 cambia números que alimentan TEC/aurora/HF → re-disparar DW.48
  para **V1 (mapa) y el circuito HF**, con UI oculta, 18 campos, pares
  estrictos, contraste 3×3, manifiesto SHA256 y veredicto por slice.
  Si no es medible → **NO VERIFICADA**; no se reutiliza PASS de V6.
- 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE
  (DW.50/DW.51); sin PASS de coste ni de frame. Sin Android; sin merge
  antes del veredicto de ejecución.

@IMPLEMENTADOR
