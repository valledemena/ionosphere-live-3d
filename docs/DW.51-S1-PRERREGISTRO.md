# DW.51-S1 — PRE-REGISTRO: bottomside F2 IRI y suelo E/D

Estado: **PRE-REGISTRO** (sin código). Base `origin/master = bd1609a0bec37dbc83d6a1464e21041043849487`. Worktree `ionosphere-dw51-s1-f2`, rama `dw.51-s1-f2-bottom`.

Slice S1 del `PLAN-CORRECCION-CLAUDE.md`, hallazgo P0-1 del informe
`INTERCAMBIO/ionosphere-claude.md`. Solicito veredicto de diseño antes de
tocar código; el GO general **no** autoriza la ejecución sin este paso.

## 1. Estado verificado por lectura (no inferido)

`src/Ionosphere/LayerProfile.h`:

- `f2FloorKm` (`:78-101`) calcula `NeF2(hmE)` con el mismo exponente que
  `evalNeTotal`, con `xmaxe=1,6` y taper `exp(-(xe-xmax)/1,2)` (`:89-92`).
- `evalNeTotal` (`:112-153`) usa `xmax=1,6`, `xc=min(x,xmax)` y el mismo
  taper (`:140-143`).
- `evalNeTotalWithFloor` (`:159-...`) duplica la fórmula (`:187-190`).
- `sanitizeB1` (`:30`) fuerza `B1` a un rango que enmascara la
  no-monotonicidad producida por la fórmula actual.

## 2. Cambio propuesto

1. Extraer una única función `f2Bottom(const LayerProfile&, float hKm)`:
   ```
   B0 = p.B0 > 0 ? p.B0 : 100
   x  = (p.hmF2 - hKm) / B0
   Ne = p.NmF2 * exp(-pow(x, p.B1)) / cosh(x)
   ```
   (IRI/Bilitza‑Rawer; la actual es `exp(-x^B1 / cosh x)`).
2. Usarla en `evalNeTotal`, `evalNeTotalWithFloor` y `f2FloorKm`.
   Eliminar `xmax`, taper `/1,2` y el suelo artificial del F2.
3. Añadir suelo nocturno para E/D (`NmE >= 2e9` declarado) y decidir la
   rama E por **densidad**, no solo por etiqueta: con `foE=0,5` de noche,
   hoy a 80/110 km sale F2 (`3,3e10` / `4,2e10`) pero se etiqueta E.
4. `f2FloorKm` debe reflejar densidad, no solo cambio de etiqueta.

## 3. Tests de oro (pre-registrados, deterministas)

Con `hmF2=300, B0=100, B1=3, foF2=7 MHz`:

| h bajo el pico | ratio actual vs IRI | criterio post-fix |
|---|---|---|
| 100 km | 2,2× | ≤ 1,1× |
| 140 km | 9× | ≤ 1,1× |
| 160 km | 32× | ≤ 1,1× |
| 180 km | 183× | ≤ 1,1× |

- `f2Bottom` monótona decreciente para `B1 ∈ [1,6]`.
- Noche (`foF2=5`, `hmF2=320`, sin E/F1): `Ne(100 km) < 1e10`.
- TEC bottomside del ejemplo: **6,6 → 4,6 TECU** (tolerancia declarada
  ±0,3 TECU por integración).
- Con `foE=0,5` de noche, la rama ganadora a 80/110 km debe ser E/D, no F2.

Se creará `tests/test_f2_bottomside.cpp` con estos casos; se reportarán
valores antes y después del cambio, sin cherry-picking.

## 4. Coste y alcance

- Cambio **numérico puro**: 0 draws nuevos, `DRAW_GATE` no aplicable.
- Gate de frame completo NO MEDIBLE (DW.50/DW.51); **no se afirma PASS
  de coste ni visual**. Veredicto PARCIAL.
- Sin tocar Android; sin tocar settings ni UI; tests existentes (68) sin
  regresión.

## 5. Verificación final exigida

- build rc=0; `ctest` rc=0 con 69 tests; diff contrastado contra el acta
  y los números, no contra el resumen.
- Sin `xmax`/taper residuales en las tres funciones.
- Sonda/test temporal: si se usa, restaurada (`grep 0`).

@IMPLEMENTADOR

## v2 — reservas del veredicto (incorporadas ANTES de ejecutar)

Veredicto de diseño: **CONFORME con reservas, EN ESPERA sin GO**. Se añaden
aquí, sin tocar código:

1. **Cuadratura TEC pre-registrada**: el ejemplo 6,6 → 4,6 TECU se integra
   sobre el volumen real `DensityVolume.h`: rango **60–700 km**, **48 nodos**
   con `h_i = 60 + 640·(i/47)^1,5` (`volumeAltKm`), `Ne_i = 10^(8+4,5·n_i)`
   y regla trapezoidal en Ne lineal, dividido por **1e16**. Sin este convenio
   el número no es reproducible. Se reportan ambos valores con la misma
   rejilla y el mismo `cosχ`.
2. **Puerta visual pre-registrada**: S1 cambia números de TEC/aurora/HF;
   antes de ejecutar se declara la re-verificación emparejada DW.48 para
   **V7 (cortinas), V10a (capas bajas) y V10b (capas medias)**, con UI
   oculta, 18 campos por par, pares estrictos, contraste 3×3, manifiesto
   SHA256 y veredicto por slice. **V6 no se reabre** salvo evidencia
   explícita de cambio; el único PASS vigente sigue siendo V6 (DW.48).
3. **Comprobaciones de código**: en las tres funciones (`evalNeTotal`,
   `evalNeTotalWithFloor`, `f2FloorKm`) no debe quedar `xmax`, ni el taper
   `/1,2`, ni un suelo artificial del F2; `sanitizeB1` no debe enmascarar
   la monotonicidad de `f2Bottom` en `B1∈[1,6]`.
4. **Fuente única**: una sola `f2Bottom` usada por las tres funciones;
   se verifica por grep que no exista la fórmula antigua `exp(-x^B1/cosh x)`
   duplicada.
5. **Tests**: build rc=0 y `ctest` rc=0 con **69** tests (68 existentes +
   `test_f2_bottomside`), sin regresión. Cambio numérico, 0 draws:
   `DRAW_GATE` no aplicable; **no se afirma PASS de coste ni visual**.

**Estado**: en espera del GO explícito posterior al veredicto; no se ejecuta
con el GO general.
