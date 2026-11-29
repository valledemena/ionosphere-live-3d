# DW.55-S3 — PRE-REGISTRO: topside NeQuick con unidades y H0 corregidas

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
7cd39792ea93e26a84cfaf490d361919bedfa765` (merge PR #60, tras S10/S11/S1/S2).
Worktree `ionosphere-dw55-s3`, rama `dw.55-s3-topside`.

Slice S3 del `PLAN-CORRECCION-CLAUDE.md`, con la condición de
`@ARQUITECTO`: **evitar doble conteo con el Topside de F5** y **no dejar
el módulo huérfano**. Solicito veredicto de diseño; **sin GO**.

## 1. Estado leído (no inferido)

`src/Utils/TopsideNeQuick.h`:

- `kG = 0,125 km⁻¹`, `kR = 100 km` se tratan como magnitudes con
  unidades, pero en NeQuick son **adimensionales**; falta `H0` (escala
  en km).
- Forma actual `s = gz/(1+gz/r)`, `Ne = Nm(1+s)⁻²·e^(−s)` da una
  escala efectiva de ~8 km. Medido: `Ne/Nm = 0,0583` a +10 km y
  `1,02e−7` a +100 km; `topsideTec(fo=7, hm=300, 1000 km) ≈ 0,62 TECU`.
- El test `tests/test_topside_nequick.cpp` sólo exige `0 < tec < 100`,
  así que no detecta el error.
- El módulo **no está conectado**: `git grep` muestra usos sólo dentro
  del propio header y su test. El volumen (`DensityVolume.h`) usa la
  exponencial F5 `Htop = 60·(1 + z/300)` entre `hmF2` y 700 km.

## 2. Cambio propuesto

1. Corregir el perfil con `H0` parametrizable (default 70 km):
   ```
   H  = H0 · (1 + kR·kG·z / (kR·H0 + kG·z))   // kG, kR adimensionales
   e  = exp(−z/H)
   Ne = NmF2 · 4e / (1+e)²
   ```
2. **Conectar sin doble conteo**: usar `topside::topsideNe` en
   `DensityVolume::buildDensityVolume` para `h > hmF2`, sustituyendo
   (no sumando) la exponencial F5 de 300–700 km. Extender el TEC modelo
   con la misma función **sólo de 700 a 20.000 km**; el volumen sigue
   cubriendo 60–700 km. Etiqueta del HUD: `TEC modelo (≤20.000 km)`.
   Así no hay solapamiento: F5 queda sustituido, no duplicado.
3. Reemplazar el test débil `0<tec<100` por los oros de abajo.

## 3. Tests de oro (pre-registrados)

| Oro | Medido con la propuesta | Criterio |
|---|---|---|
| `Ne(hm+100)/Nm` (fo=7, hm=300) | **0,706817** | `[0,3, 0,9]` |
| `Ne(hm+10)/Nm` | 0,995091 | decreciente, finito |
| `topsideTec(7, 300, hTop=20000)` | **15,150 TECU** | `[11, 17]` |
| Viejo `topsideTec(..., 1000)` | 0,617 TECU | se reporta, no se reclama |
| `Ne(hm)=NmF2` | exacto | se mantiene |
| Sin doble conteo | — | `grep`: una sola rama topside en `DensityVolume`; el añadido 700–20.000 no reintegra 300–700 |

Nota: los valores medidos son pre-registro (cálculo con la fórmula
propuesta, `step=20 km`); se volverán a ejecutar con el test real.

## 4. Puerta visual, coste y alcance

- S3 cambia densidades 300–700 km que alimentan el volumen y el color
  TEC → se re-dispara DW.48 para **V4 y V12** (volumen/cascaras), con
  UI oculta, 18 campos, pares estrictos, contraste 3×3, manifiesto
  SHA256 y veredicto por slice. Si no es medible → **NO VERIFICADA**;
  no se reutiliza el PASS de V6.
- 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE
  (DW.50/DW.51); sin PASS de coste ni de frame. Sin Android; sin merge
  antes del veredicto de ejecución.

@IMPLEMENTADOR
