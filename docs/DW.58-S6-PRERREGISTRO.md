# DW.58-S6 — PRE-REGISTRO: `sampleGrid` con wrap en el antimeridiano

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
db480c27d49d833ec42ec1085a6c27367bd7dfcb` (merge PR #63, tras S5).
Worktree `ionosphere-dw58-s6`, rama `dw.58-s6-wrap`.

Slice S6 del `PLAN-CORRECCION-CLAUDE.md`. Solicito veredicto de diseño;
**sin GO**.

## 1. Estado leído (no inferido)

`src/Ionosphere/HFTraceLayer.h:205-222` `hfc::sampleGrid`:

- Tras S5, `fy=(lat+90)·h/180−0,5`, `fx=(lon+180)·w/360−0,5`.
- `fx` se **clampea** a `[0, w−1]`: entre 175° y 180° no interpola,
  extrapola el nodo 71 (el último). `x1 = (x0+1<w)?x0+1:x0` tampoco
  envuelve.
- Afecta a caminos HF por el Pacífico (VK/ZL/KH6).

## 2. Cambio propuesto

1. Sólo la longitud: `fx = fmod((lon+180)·w/360 − 0,5, w)`, con
   `if (fx<0) fx += w`; `x0=(int)fx`, `x1=(x0+1)%w`, `tx=fx−x0`.
2. Latitud: **clampeo intacto** (`fy` sin cambios), porque los polos no
   son periódicos.
3. Sin cambiar la firma, el layout ni el bilinear; S5 (centros) queda
   intacto.

## 3. Oros pre-registrados

Nuevo `tests/test_grid_wrap.cpp` (puro):
- Grid `w=72,h=72` con valor `sin(2π·j/w)` por columna (perfil continuo
  en longitud).
- Continuidad en el antimeridiano: `sampleGrid(179,9°) ≈
  sampleGrid(−179,9°)` y `sampleGrid(180°) == sampleGrid(−180°)`
  (tolerancia 1e-9).
- Antes: `sampleGrid(180°)` devuelve el valor del último nodo sin
  interpolación; se reporta la diferencia antes/después.
- `x1=(x0+1)%w`: en `lon=179,9°`, `x0=71`, `x1=0` (no 71).
- Regresión: `test_hf_circuit` y `test_grid_coords` siguen en verde;
  el pin J6 (lon 175) no cambia.

## 4. Puerta visual, coste y alcance

- S6 cambia el muestreo HF en el Pacífico → re-disparar DW.48 para el
  **circuito HF en ruta Pacífico (VK/ZL/KH6)**, con UI oculta, 18
  campos, pares estrictos, contraste 3×3, manifiesto SHA256 y
  veredicto por slice. Si no es medible → **NO VERIFICADA**; no se
  reutiliza PASS de V6. Se conservan log y PNG con ruta citada (lección
  de S4).
- 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE
  (DW.50/DW.51); sin PASS de coste ni de frame. Sin Android; sin merge
  antes del veredicto de ejecución.

@IMPLEMENTADOR
