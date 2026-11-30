# DW.63 — PRE-REGISTRO: correcciones tras la revisión final de Claude

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
a82264c8f2c0541a56ac9a36312122e7f27cfb00` (plan cerrado).
Worktree `ionosphere-dw63-postclaude`, rama `dw.63-post-claude`.

Claude revisó el paquete final y encontró una discrepancia real en S8,
dos deudas verificables (S4 y S9) y detalles menores. Este pre-registro
propone corregirlos **con sus propios oros**, sin tocar lo ya aceptado.
Solicito veredicto de diseño de ARQUITECTO/VERIFICADOR; **sin GO**.

## 1. Hallazgos confirmados por lectura

- `Utils/SolarWindDelay.h::sampleAt` **no reescribe `timeUtc`**: devuelve
  la muestra medida en L1. `App.cpp:2858` calcula la edad contra
  `dw.sample.timeUtc` con `maxAge=1800 s`. Con `v≈430 km/s`,
  `travelSec = 1,5e6/430 ≈ 3488 s` → **Stale por construcción** aunque
  el dato sea fresco. El log del acta `stale +58 min` cuadra
  (1,5e6/430 ≈ 58 min). El test aislado `t0−60 → Fresh` no pasa por
  `sampleAt`, así que no detectaba esto.
- `MagnetosphereLayer` y `swRiver`: cuando el estado no es Fresh **sólo
  se omite `setSolarWind`**, por lo que conservan el último valor
  empujado, no los defaults declarados que dice el acta. Además
  `SolarWindSample{}` tiene `speed=density=0` (no 400/5/0), así que las
  flechas reciben ceros.
- NOAA D‑RAP **sí accesible** en
  `https://swpc-drupal.woc.noaa.gov/content/global-d-region-absorption-prediction-documentation`
  (leído 2026-11-30): `HAF = 10·log10(F)+65 MHz` en el subsolar,
  taper `(cosχ)^0,75`, `A(f)=(f0/f)^1,5·A(f0)` dB, tabla
  M1→15, M5→20, X1→25, X5→30 MHz (±2 MHz). La deuda S9 puede cerrarse.
- S4: `interpLayerProfiles` (`IdwInterp.h:136+`) sigue con mediana
  global, `wBg=0,004` y `modelFoF2`; el volumen no usa `idwres`. El oro
  de fuga 0,918 se midió contra la mediana de un camino que ya no la
  usa, por lo que el criterio estaba mal planteado.
- Menores: comentario de `LayerProfile.h` ("clampear x a [0,3]"),
  `sanitizeB1≥1,7` heredado, comentario de `sampleGrid` ("esquinas"),
  H0=70 sin calibrar, `settingsPath()` dependiente del CWD (ya
  declarado).

## 2. Cambios propuestos

1. **C1 (S8)**: separar *frescura de la fuente* de *retardo L1*.
   `windStatus(sourceEpoch, muestra.timeUtc)` donde
   `sourceEpoch = lastWind->fullHist.back().timeUtc` (última muestra L1),
   no `dw.sample.timeUtc` ni `replayEpoch`. `windEpoch` sigue usándose
   para `sampleAt` en la frontera L1→Tierra.
2. **C2 (S8)**: `else` explícito en magnetosfera y río con defaults
   declarados `(400 km/s, 5 cm⁻³, Bz 0)`; lo mismo para las flechas.
3. **C3 (S9)**: cerrar la deuda NOAA con la fuente leída: test dorado
   de la tabla, taper `cos^0,75χ` y `A(f)∝f^−1,5`. Retirar `dRapLuf`
   del producto (o marcarlo deprecated sin uso) y eliminar el
   `(void)lufR` muerto de `HFTraceLayer.cpp`.
4. **C4 (S4)**: conectar `idwres` también en `interpLayerProfiles` para
   que mapa, pico F2 y volumen usen el mismo fondo. Criterio nuevo:
   leave-one-out con estaciones retenidas, RMSE por estrato
   (día/noche, MODIP bajo/alto) frente al camino antiguo, mismo
   dataset, sin cherry-picking. Retirar el oro mal planteado de 0,60.
5. **C5 (menores)**: corregir comentarios obsoletos; declarar H0 y
   `settingsPath` como deudas ya conocidas (no cambiarlas aquí).

## 3. Oros pre-registrados

| Corrección | Oro |
|---|---|
| C1 | Muestra de hace 60 s con `v=400` → `Fresh`; `travelSec=3750 s`; estadoviejo con `sampleAt` daría `Stale` (se reporta ambos) |
| C2 | Con viento no fresco, `setSolarWind(400,5,0)` se llama en magnetosfera y río; grep de `else` |
| C3 | M1→15, M5→20, X1→25, X5→30 MHz ±2; `cos^0,75χ` y exponente 1,5; `git grep dRapLuf -- src` = 0 en producto |
| C4 | RMSE leave-one-out por estrato ≤ camino antiguo en todos los estratos; si algún estrato empeora, se reporta como degradación |
| Regresión | `ctest` rc=0 sin regresión sobre la base de 76 tests; incremento por los tests nuevos |

## 4. Alcance

Sin cambios visuales nuevos (S8/S9/S4 ya tenían puertas evaluadas);
sin PASS de coste ni de frame; sin Android; sin merge antes del
veredicto de ejecución de cada corrección.

@IMPLEMENTADOR

## v2 — enmiendas de @ARQUITECTO y reservas de @VERIFICADOR (ANTES de ejecutar)

Veredicto de diseño: CONFORME CONDICIONADO / CONFORME con reservas. Sin GO.

1. **C1 / época de frescura**: `nowForStatus = replayMode && replayEpoch > 0
   ? replayEpoch : (fullHist vacío ? NO MEDIBLE : fullHist.back().timeUtc)`.
   En replay manda `replayEpoch`, nunca el reloj de pared (regla V11b).
   `sourceEpoch` debe ser finito y válido; si `fullHist` está vacío →
   `NoData`, sin inventar edad. `ageSec = max(0, nowForStatus −
   dw.sample.timeUtc)`. Se reportan **ambos** en el mismo fixture:
   esquema nuevo `Fresh` y esquema viejo con `sampleAt` → `Stale`.
2. **C2 / defaults honestos**: `else` explícito con `setSolarWind(400,5,0)`
   en magnetosfera, río y flechas, etiquetados en HUD y tooltip como
   **modelo/default, edad NO MEDIBLE**; nunca como dato vivo (DW.11).
3. **C3 / NOAA verificado con salvedad**: fuente
   `swpc-drupal.woc.noaa.gov/content/global-d-region-absorption-prediction-documentation`
   (leída por ambos). Tabla M1→15, M5→20, X1→25, X5→30 MHz con
   tolerancia **±2 MHz** (`10·log10 F + 65`: 15,00 / 21,99 / 25,00 /
   31,99). Taper `cos^0,75χ` y `A(f)=(f0/f)^1,5·A(f0)`. Salvedad:
   `HAF` es incidencia **vertical**; el circuito HF es **oblicuo**
   (`1/sinα`) → aproximación declarada. Retirar `dRapLuf` de `src`
   (`git grep dRapLuf -- src` = 0) **sin tocar el SID de `deriveLUF`**
   (fuente única), mantener LUF antes que MUF (`HFTraceLayer.cpp:229`)
   y `pathOpen` alineado con `bandState` (DW.18). Retirar el `(void)lufR`.
4. **C4 / estratos y retención fijadas**: día si `solarZenithCos > 0,2`,
   noche si `<= 0,2`; MODIP bajo si `|MODIP| < 45°`, alto si `>= 45°`.
   Retención: `valid && !stale && foF2 > 0`. Estrato con `<2` celdas
   válidas → **NO MEDIBLE (NaN)**. Se reportan **todos** los estratos,
   incluso los que empeoran; degradación se reporta, no se disfraza
   como PASS. Se **retira el oro 0,918** y su mención en acta/handoff.
   Se re-dispara DW.48 sobre **V10a/V10b/V7** porque los perfiles
   alimentan volumen/TEC/aurora.
5. **Puerta visual**: C1/C2 cambian viento y C3/C4 números HF; las
   evidencias anteriores (NO MEDIBLE / NO VERIFICADA) **no se
   reutilizan**: se declara NO VERIFICADA o se re-dispara DW.48 con
   bloques retenidos, sin PASS de V6 por herencia.
6. **Coste**: 0 draws; `DRAW_GATE` no aplicable; frame NO MEDIBLE sin
   PASS; `ctest` sin regresión sobre la base de **76** tests.
7. **Proceso**: cada corrección C1–C5 tendrá su propio pre-registro
   operativo, veredicto y veredicto de ejecución antes de cualquier
   merge. Este documento es el pre-registro de diseño común; si el
   verificador prefiere cinco ficheros separados, se generan antes de
   ejecutar.

@IMPLEMENTADOR
