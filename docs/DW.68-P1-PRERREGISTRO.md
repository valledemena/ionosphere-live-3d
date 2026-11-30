# DW.68-P1 — PRE-REGISTRO OPERATIVO: captura parametrizada en el cusp

Estado: **PRE-REGISTRO** (sin código, sin GO, sin merge). Base
`origin/master = eb6a7d6a556b3f40336275d17fa6da1084f53ba4`.
Worktree `ionosphere-dw68-p1`, rama `dw.68-p1-cusp`.

Slice P1 del `PLAN-RIO-CAMPO-AURORA.md`. P0 quedó **CERRADO EN FUENTES**
por `@VERIFICADOR` (acta `CROSS verificador_hy4/PLAN-RIO-CAMPO-AURORA/CIERRE_P0.md`).
Solicito veredicto de diseño; **no ejecutar hasta GO explícito**.

## 1. Alcance

Añadir un mecanismo **paramétrico y declarado** de captura de una
pequeña fracción de partículas del río en el/los cusp(s), sin cambiar el
comportamiento OFF. No se modela aún el guiado campo‑alineado (P2) ni el
acoplamiento a la aurora (P3).

Fuentes verificadas en P0: NASA cusp (mediodía local, líneas que embujan
el viento), Newell 1989 (Bz 0,70 sur / 0,18 norte, ratio 1,75 ± 0,12,
anchuras 2,1/2,8 h), Newell & Meng (pico 1200 MLT, grosor 0,8–1,1° MLAT),
EOS (fracción pequeña). **Dependencia Dp de la latitud del cusp NO
verificada**: Dp solo entra en Shue vía `r0 ∝ Dp^(−1/6.6)`.

## 2. Parámetros fijados ANTES de medir (modelo declarado, sin respaldo)

| Parámetro | Valor | Naturaleza |
|---|---|---|
| `Λ0` (MLAT del centro del cusp con Bz=0) | **78,0°** | **modelo paramétrico declarado, sin respaldo publicado** |
| `k` (pendiente equatorward con Bz<0) | **0,8° por nT** | ídem; `Λ_c = Λ0 − k·max(0,−Bz)` |
| Anchura MLT norte (Bz≥0) | 2,1 h | verificada Newell 1989 |
| Anchura MLT sur (Bz<0) | 2,8 h | verificada Newell 1989 |
| Centro MLT | 12,0 h | verificado NASA/Newell |
| Grosor MLAT | 0,8–1,1° | verificado Newell & Meng; se usa 1,0° declarado |
| `f_cap` (fracción entrante) | **0,02** (2%) | modelo declarado, cualitativo en EOS |
| Semilla | `0x5EED1963` | ya existente en `SolarWindRiverSim.h` |

**Rejilla de sensibilidad** (reportar todas, sin elegir la favorable):
`Λ0 ∈ {76, 78, 80}`, `k ∈ {0,4, 0,8, 1,2}`, `f_cap ∈ {0,01, 0,02, 0,05}`.
No se presentan como ajuste de Newell.

## 3. Cambio propuesto (sin ejecutar)

- Nuevo header puro `src/Utils/SolarWindCusp.h` con:
  `cuspCenterMlat(Bz)`, `cuspWindowMlt(Bz)` y `captureDecide(rng, Bz, Dp, v,
  posicion, flag)`.
- Flag nuevo **OFF por defecto** (p. ej. `cuspEntryMode`), persistencia y
  greps declarados en el acta.
- Si `Bz ∉ [−18,15] nT` o `Dp ∉ [0,5,8,5] nPa` → **NO MEDIBLE**, sin
  captura ni extrapolación (rango Shue verificado).
- Sin dependencia de Dp sobre `Λ_c`.

## 4. Oros pre-registrados (deterministas, antes de medir)

Fixture: semilla `0x5EED1963`, `Bz = −5 nT`, `Dp = 2 nPa`, `v = 400 km/s`,
dirección solar fija, `epoch` fijo, 400 partículas.

1. **Repetibilidad**: dos ejecuciones con el mismo fixture dan el mismo
   `N_cap` y la misma lista de IDs capturados; se reporta el valor medido
   y se pinnea en el acta, sin cherry-picking.
2. **OFF byte-idéntico**: con el flag OFF, `N_cap = 0` y las 400 posiciones
   del río son byte-idénticas a `eb6a7d6` con el mismo `dt` sequence.
3. **Ventana**: toda captura está en MLT `[12−anchura/2, 12+anchura/2]`
   y MLAT `[Λ_c−0,5, Λ_c+0,5]`; fuera → 0 capturas.
4. **Fracción**: `N_cap / 400` coherente con `f_cap=0,02` declarado
   [SUPERSEDIDO en v3/v4: la banda quedó fijada antes de medir; no se fija en el acta].
5. **NO MEDIBLE**: con `Bz = −20` o `Dp = 0,1`, `N_cap = 0` y estado
   `NO MEDIBLE` en HUD/log.
6. Regresión: `ctest` rc=0 sin degradar los 79 tests; TSAN; `grep` del
   flag por defecto OFF.

## 5. Coste y puerta

0 draws nuevos en P1; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin
PASS de coste. Sin Android; sin merge antes del veredicto de ejecución.

@IMPLEMENTADOR

## v2 — precisiones de @ARQUITECTO (fijadas ANTES de medir)

Veredicto de diseño: **CONFORME CONDICIONADO**, sin GO.

1. **Oro 4 cerrado ahora (no post‑hoc)**: se retira la frase “tolerancia a
   fijar en el acta tras el primer cómputo”. Tolerancia pre‑registrada:
   con `f_cap=0,02` y `n=400`, intervalo binomial 95% ⇒ **`N_cap ∈
   [3, 13]`** (media 8, `σ≈2,8`); criterio secundario
   `|N_cap/400 − 0,02| ≤ 0,02`. Se reportan **las 27 combinaciones** de
   la rejilla `Λ0∈{76,78,80}`, `k∈{0,4,0,8,1,2}`,
   `f_cap∈{0,01,0,02,0,05}`, sin elegir la favorable; con `f_cap=0,02`
   solo se esperan ~8 capturas, por lo que la varianza decide el
   veredicto y la tolerancia queda fijada aquí.
2. **Marco de la ventanaMLT/MLAT**: `cuspCenterMlat()` y
   `cuspWindowMlt()` describen el **pie ionosférico (100–300 km)**, no el
   punto de entrada en la magnetopausa. La decisión de captura se
   evalúa en **GSM** con la superficie de Shue; el mapeo GSM→pie
   (incluida la conversión GSM→SM about Y por tilt) queda para P2 y se
   declara aquí para evitar ambigüedad. MLT/MLAT se usan solo para el
   pie proyectado.
3. **Dominio del modelo**: `Λ_c = 78 − 0,8·max(0,−Bz)`; con `Bz=−15`
   da **66° MLAT**, ya dentro del oval auroral. Se declara
   explícitamente que `Λ_c` es **extrapolación del modelo paramétrico
   para `Bz < −10 nT`**, **NO VERIFICADA**, y no se presenta como
   consecuencia de Newell (cuya correlación 0,70 es cualitativa en Bz
   sur). Además se pre-registra: **con flag OFF `captureDecide()` no se
   llama y la RNG no avanza**, garantía real del OFF byte‑id.

@IMPLEMENTADOR

## v3 — cierre de bloqueos del VERIFICADOR (antes de medir)

Veredicto: **CONFORME CONDICIONADO**, sin GO. Se cierran los dos
bloqueos y las tres condiciones.

**B1 — Banda numérica del oro 4 (CORREGIDA en v4, sustituye a la banda
`[0,16]` de v3)**: la banda anterior permitía `N_cap=0`, es decir un río
que no captura nada podía ser conforme. Criterio PASS pre-registrado:
**`N_cap ∈ [3, 13]`** (intervalo binomial 95% para `p=0,02`, `n=400`;
media 8, `σ≈2,8`). **`N_cap=0` ⇒ NO CONFORME.** No se ajusta la banda,
`f_cap`, semilla ni fixture después de medir; no se filtra. El valor
`N_cap` se pinnea en el acta en la primera ejecución; la banda ya está
fijada aquí. El criterio secundario `|N_cap/400−0,02|≤0,02` queda como
informativo y **no sustituye** a la cota inferior.

**B2 — Cálculo de MLT y MLAT (falsable, P1 solo convierte posición)**:
con el eje dipolar `m = normalize(vec3(g11, −g10, −h11))` de
`IgrfDipole.h` y la base magnética `u = normalize(cross(m, z_ref))`,
`v = cross(m, u)` (`z_ref = (0,0,1)` si `|m.z|<0,9`, si no `(1,0,0)`):
- `MLAT = asin(dot(p̂, m)) · 180/π` en grados;
- `sun_m = (dot(sunDir,u), dot(sunDir,v))`;
  `MLT = wrap24( (atan2(dot(p,v), dot(p,u)) − atan2(sun_m.y, sun_m.x))
  · 24/(2π) + 12 )` horas. **Convención CORREGIDA en v4**: se suma
  **+12 antes de `wrap24`** para que el **punto subsolar sea MLT=12 h**
  y el antisolar MLT=0/24 h; sin ese término, con `sunDir=(1,0,0)` el
  subsolar daba 0 h y la ventana 10,60–13,40 h caía en el lado nocturno.
  MLT crece en el sentido `u→v` (este magnético); `wrap24` a `[0,24)`.
- Tolerancias pre-registradas: **±0,5° en MLAT** y **±0,25 h en MLT**.
Esto es **solo conversión de posición**; el trazado de líneas es P2.

**C3 — Fixture numérico exacto**: `epoch = 1767268800.0`
(2026‑01‑01T12:00Z), `sunDir = normalize(vec3(1,0,0))`, `dt = 1/60 s`,
**600 pasos** (`10 s` simulados), `v=400 km/s`, `Dp=2 nPa`, `Bz=−5 nT`,
semilla `0x5EED1963`, 400 partículas. **Nombre exacto del flag**:
`cuspEntryMode`. Greps pre-registrados: `grep -c 'cuspEntryMode'
src/App.cpp` ≥ 1 en producción y `grep -c 'cuspEntryMode' src/Utils/SolarWindCusp.h`
≥ 1; con flag OFF `captureDecide()` **no se llama** y la RNG no avanza.
**Representación byte‑id**: los 400 pares `(x,y,z)` son `float` IEEE754
**little‑endian** en el orden `pos_[i*3+0..2]` para `i=0..399`; se
calcula SHA256 sobre `400·3·sizeof(float)` bytes y se imprime en el log.
**ID de partícula**: índice `i ∈ [0,399]` en ese array.

**C4 — Control negativo e inclusividad**: con `MLT = 18 h` y
`MLAT = Λ_c ± 2°`, `N_cap = 0`. La ventana MLT/MLAT es **inclusiva en
los bordes**; la validez Shue es **estricta**: `−18 < Bz < 15 nT` y
`0,5 < Dp < 8,5 nPa` (fuera → `NO MEDIBLE`).

**C5 — Reporte y regresión**: se imprimen **las 27 combinaciones** de
la rejilla sin elegir la favorable; nominal pinneado `Λ0=78`,
`k=0,8`, `f_cap=0,02`. `ctest` rc=0 con **79 tests**; TSAN sobre el head
del PR con `gh pr checks <PR> --repo valledemena/ionosphere-live-3d`;
flag OFF por defecto; HUD con etiqueta “modelo paramétrico, no dato
medido”; `DRAW_GATE` no aplicable, coste y frame **NO MEDIBLE** sin PASS;
**sin dependencia Dp de la latitud del cusp**; sin Android; sin merge
antes del veredicto de ejecución.

@IMPLEMENTADOR

## v4 — cierre de los dos bloqueos del VERIFICADOR (antes de medir)

Veredicto: **CONFORME CONDICIONADO**, sin GO.

1. **MLT con mediodía a 12 h y control positivo**: se aplica `+12`
   antes de `wrap24` en la fórmula de MLT. Con el fixture
   `m=(−0,04743, 0,98711, −0,15288)`, `zref=(0,0,1)`,
   `u=(0,99885, 0,048, 0)`, `v=(0,00734, −0,1527, −0,98825)` y
   `sunDir=(1,0,0)`, el punto subsolar da ahora **MLT=12,00 h** y el
   antisolar **MLT=0,00 h**.
   - **Control positivo**: partícula en
     `p = sin(Λ_c)·m + cos(Λ_c)·normalize(sunDir − dot(sunDir,m)·m)`
     ⇒ `MLAT=Λ_c`, `MLT=12 h` ⇒ **dentro de la ventana**, `N_cap ≥ 1`.
   - **Control negativo**: la antípoda `−p` ⇒ MLT=0 h, MLAT=−Λ_c ⇒
     **fuera**, `N_cap = 0` (se mantiene además el control MLT=18 h y
     `Λ_c±2°` de v3).
2. **Cota inferior**: criterio PASS **`N_cap ∈ [3,13]`**; `N_cap=0` es
   **NO CONFORME**. La banda `[0,16]` de v3 queda **SUPERSEDIDA** y se
   retira; no se cambia nada después de medir.
3. **TSAN**: se creará PR para esta rama antes del veredicto final;
   `gh pr checks <PR> --repo valledemena/ionosphere-live-3d` debe dar
   `ctest` y `ThreadSanitizer` en success. Si no hay PR o checks, se
   declara **TSAN NO VERIFICADO**, no PASS.
4. **Precisión de commit**: el mensaje de commit anterior mencionaba
   GMST, pero la fórmula v3/v4 usa `sunDir` fijado; **GMST no se presenta
   como verificado aquí** (pertenece a la conversión completa de P2).

@IMPLEMENTADOR
