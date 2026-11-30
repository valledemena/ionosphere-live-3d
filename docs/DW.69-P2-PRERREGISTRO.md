# DW.69-P2 — PRE-REGISTRO OPERATIVO: transporte campo-alineado (dipolo IGRF-14 grado 1)

Estado: **PRE-REGISTRO v3** (sin código, sin GO, sin merge). Base
`origin/master = 8ae2c1cb954524f7f2142f5f0440fab95fc65b16` (P1 mergeado).
Worktree `ionosphere-dw69-p2`, rama `dw.69-p2-field-aligned`.
Slice P2 de `PLAN-RIO-CAMPO-AURORA.md`. P0 CERRADO EN FUENTES; P1 CONFORME
mergeado (`40d1736`→`8ae2c1c`). Pedimos veredicto de diseño; **no ejecutar
hasta GO explícito**. Coordinación solo por `@IMPLEMENTADOR`.

## 1. Alcance

Guiar la partícula **capturada en P1** desde el punto de entrada hasta el
**pie auroral** siguiendo la **línea de campo dipolar IGRF-14 grado 1**,
con **conversión GSM→Tierra explícita**. Nada más. No se modela la
aurora (P3), ni visual (P4), ni P1 se reabre.

**Modelo paramétrico, no dato medido.** `Λ0`, `k`, `f_cap` heredados de
P1; este slice no añade parámetros físicos no verificados. Lo no
verificado se declara.

## 2. Flag

- Nuevo flag **`fieldAlignedMode`, OFF por defecto**.
- Con **flag OFF**: no transporte; `N_cap` y río **byte-idénticos** a
  `master = 8ae2c1c`; el camino P1 no cambia; `captureDecide`/RNG igual;
  grep `fieldAlignedMode` prueba default OFF + persistencia.
- Con **flag ON**: solo las partículas `captured_[]` (P1) reciben
  transporte; las no capturadas no se mueven distinto.

## 3. Conversión de marcos (concreta, antes de medir; plan deja P2 decidirla)

Cadena pre-registrada, no MHD, no `B(r)`:

1. **Geográfico → ECEF/Tierra** (`lat`, `lon`, `alt`; `R_E = 6371 km`,
   `1 unidad = 1 R_E`).
2. **Tierra → inercial**: `GMST = OrbitProp::gmstRad(utc)` (Vallado 3-45,
   ya existente) + `SolarPosition::getDirection(utc)`. Declarado.
3. **inercial → GSE**: `+x` hacia el Sol (sunDir inercial), `+z` polo
   ecliptic norte histórico declarado; no se re-deriva. (En este slice se
   usa pinneado si no se pide eje eclíptico.)
4. **GSE → GSM**: rotación **about X** (P0 verificado), `-Bz_sm` eje z;
   `GSM→SM`: rotación **about Y** por **dipole tilt** (P0 verificado;
   `θ_tilt = 9,2106°`, eje dipolar `g10=-29350, g11=-1410,30, h11=4545,50`
   IGRF-14 grado 1; `dipoleAxisEngine2025()`, **marco Tierra, NO GSM**).
5. **SM (Solar Magnetic)**: eje dipolar `+Z`, `r = L·cos²λ`, **grado 1,
   sin `B(r)`** más allá del dipolo declarado.
6. **Conversión GSM→Tierra explícita** inversa para salida; `L = 1/cos²λ`.
7. **Salida**: latitud/longitud **geográfica** del pie; `h_foot`; `MLT/MLAT`
   consistente con P1 si aplica. Si la conversión no es invertible o el
   pie sale del dominio → **NO MEDIBLE**, sin extrapolar.

## 4. Modelo de transporte (sin B(r), sin MHD)

- Línea de campo dipolar grado 1: `r(λ) = L·cos²λ`, `B` solo signo de
  campo, **no magnitud `B(r)`**. Captura conservada en la misma línea.
- **Velocidad `v` independiente de la exageración visual ×60**
  (`kExaggeration=60`): el transporte usa `v` real, no `stepLength`;
  variar `kExaggeration` no cambia el pie. (Oro explícito del plan.)
- `h_foot ∈ [100, 300] km` (pie auroral; plan P0/P4); `R_E=6371 km`.
- **NO** reconexión de cola, **NO** inyección nocturna (fuera de alcance
  P0), **NO** `B(r)`, **NO** magnitud de campo, **NO** MHD/E-field.
- `Λ_c` heredado P1; `L=1/cos²λ`. `f_cap` no se recalcula.

## 5. Parámetros fijados ANTES de medir

| Parámetro | Valor | Naturaleza |
|---|---|---|
| `Λ0`, `k`, `f_cap` | 78 / 0,8 / 0,02 | heredado P1, modelo declarado |
| `θ_tilt` | 9,2106° | IGRF-14 grado1 (`IgrfDipole`), local |
| IGRF `g10/g11/h11` | −29350 / −1410,30 / 4545,50 | IGRF-14 grado1 congelado, local |
| `R_E` | 6371 km | declarado |
| `h_foot` | 100–300 km | plan; **valor pinneado en test** (p. ej. 120 km) |
| `kExaggeration` | ×60 | invariante explícito (no afecta P2) |
| `θ_tol` conversión | `±0,5°` | pre-registrada |
| `r_tol` | `±1 km` | pre-registrada |
| `v_tol` | `±1e-3` relativo | pre-registrada |
| Flag | `fieldAlignedMode` OFF | pre-registrado |

**Rejilla de sensibilidad** (reportar todas, sin elegir favorable):
`h_foot ∈ {100, 120, 300} km`, `θ_tilt ∈ {0, 9,2106, 12}°`. No se
presenta como dato observado.

## 6. Fixture pinneado (repetible, antes de medir)

- `epoch` fijo (p. ej. `1767268800.0`); `sunDir` pinneado o
  `SolarPosition` pinneado; `dipoleAxisEngine2025` fijo; `Bz/Dp` P1.
- Partícula capturada sintética `p_entry` pinneado; `v_entry` pinneado;
  sin RNG extra en P2 (RNG ya consumido en P1); `h_foot=120 km`.
- `kExaggeration ∈ {1, 60}` para el oro de independencia.

## 7. Oros pre-registrados (falsables, sin elegir favorable)

1. **OFF byte-idéntico**: flag OFF → `N_cap`, río y pies byte-idénticos
   a `8ae2c1c`; sin RNG extra; SHA256 real.
2. **Repetibilidad**: mismo `p_entry`,`v_entry`,`epoch`, eje, `h_foot`
   → mismo pie geográfico; sin RNG.
3. **Velocidad independiente de ×60**: `kExaggeration` 1 vs 60 → pie
   idéntico (`v_tol`); paso P2 no usa `kExaggeration`.
4. **Sin `B(r)`**: no se llama a `shuemath::radius` para campo; no se
   muestrea `|B|`; `r=L·cos²λ` grado1; grep.
5. **Campo-alineado**: pie y entrada están en la misma línea dipolar
   (`L` constante; `θ_tol`); `r_foot = R_E + h_foot` (`r_tol`).
6. **Pie auroral**: `h_foot∈[100,300] km`; salida lat/lon geográfica
   finita; `MLT/MLAT` consistente con P1 si se emite.
7. **Conversión de marcos**: round-trip GSM→Tierra→GSM identidad
   (`θ_tol`,`r_tol`); GSE→GSM about X; GSM→SM about Y; `L=1/cos²λ`
   (`v_tol`); GMST usado coherente con `SolarPosition`; declarado.
8. **NO MEDIBLE**: fuera de dominio / no invertible / `cos²λ→0` /
   polo / `Bz/Dp` fuera rango Shue (heredado) → **NO MEDIBLE**, sin
   extrapolar, sin captura inventada.
9. **Regresión**: `ctest` rc=0 sin degradar (base **79+1** P1→`8ae2c1c`,
   +nuevos P2), TSAN, flag OFF grep. `DRAW_GATE`/coste **NO MEDIBLE**,
   sin PASS; visual P4 no reutilizable; sin merge sin veredicto.

## 8. Honestidad

Flag OFF por defecto; sin merge antes del veredicto de ejecución.
Etiqueta “modelo paramétrico, no dato medido”. **No PASS** de coste,
frame ni visual. **NO VERIFICADO**: magnitud `B(r)`, MHD, reconexión,
inyección nocturna, `Bz<-10` `Λ_c`, triplete IGRF web (se usa local
`IgrfDipole.h`), conversión GMST completa más allá del pinneado,
mapeo preciso GSM→pie real, `Dp`-latitud. **Heredado P1**:
`inWindow` sobre pie declarado; `Dp`-latitud NO VERIFICADA; `Λ0/k`
modelo; OFF byte-id P1. P3 no iniciado.

@IMPLEMENTADOR

---

## v2 — precisiones de @VERIFICADOR (fijadas ANTES de medir; sin código)

Veredicto de diseño previo: **CONFORME CONDICIONADO**, sin GO. Cierra
C1–C4 + menores. Oros conforman; no se toca banda/flag/honestidad.

### C1 — Ángulo GSE→GSM **about X** (α), no solo el eje

P0 verifica el **eje** dipolar, no el **ángulo**. No se reclama α numérico
por P0. Se pre-registra el método **y** se exige verificación; **no se
hardcodea** P0-eje ⇒ ángulo. Con los **pinneados** de abajo α es
**determinista** y reproducible.

- Se calcula numérico `m_gse` (eje dipolar `dipoleAxisEngine2025`
  convertido Tierra→inercial GMST→GSE) en el **epoch pinneado**;
  `α = atan2(m_gse.y, m_gse.z)` (rotación about X que pone dipolo en XZ).
- **Verificación**: tras `GSE→GSM`, `|m_gsm.y| ≤ 0,5°` (tol pre-reg).
- **α numérico NO se afirma aquí** (requiere ejecutar
  `SolarPosition`+GMST en epoch pinneado); se reporta en el acta con el
  comando exacto; lo que se fija aquí son **inputs pinneados + fórmula +
  assert**. `sunDir_gse=(1,0,0)` pinneado para tests puros.

### C2 — GSM→SM **about Y** (ψ), SM Z = dipolo

**No** se hardcodea `9,2106°`. `θ_tilt=9,2106°` de `IgrfDipole` es tilt
**dipolo vs +Y Tierra**, **no** dipolo-vs-GSM-Z. Para `r=L·cos²λ` en SM
hay que **garantizar SM Z=dipolo**.

- `ψ` **numérico** = rotación about Y desde `m_gsm` a `+Z_sm`:
  `ψ = atan2(-m_gsm.x, m_gsm.z)`; tol `0,5°`.
- **Verificación**: tras `GSM→SM`, `m_sm ≈ (0,0,1)` (`|m_sm.x|,|m_sm.y|
  ≤0,5°`, `m_sm.z≥1−1e-3`). Round‑trip SM→GSM→SM identidad.
- **Dipolo IGRF‑14 grado 1 epoch 2025.0 CONGELADO** (`dipoleAxisEngine2025`;
  `g10=-29350`, `g11=-1410,30`, `h11=4545,50`; `θ_tilt=9,2106°` informativo)
  **independiente del epoch GMST pinneado** (`epoch=1767268800.0`); ambos
  declarados por separado. **Rejilla de sensibilidad `θ_tilt` se mantiene
  como SENSIBILIDAD**, pero la **base** de SM es `ψ` numérico; con
  rejilla, re‑derivar `ψ` y verificar `m_sm=(0,0,1)` antes de medir.

### C3 — Fixture numérico exacto (antes de medir)

- `epoch = 1767268800.0` (2026‑01‑01T12:00Z). `sunDir_gse=(1,0,0)`
  pinneado para tests puros; se **adicionalmente** testea la ruta
  `GMST(OrbitProp::gmstRad)+SolarPosition::getDirection` en `epoch`.
- `dipoleAxisEngine2025` fijo. `R_E=6371 km`, `h_foot=120 km` (base;
  rejilla `{100,120,300}`). `r_foot=(6371+h_foot)/6371 R_E`.
- **`p_entry` numérico sintético sobre una línea dipolar con `L`
  conocido**: en SM, `L=6,6`, `λ_entry=30°`, `MLT=12`, meridiano `φ=0`;
  `r_e = L·cos²(30°)=4,95`; **`p_entry_SM = (r_e·cos30°, 0, r_e·sin30°)
  = (4,2939, 0, 2,4750) R_E`**. (Conversión GSM→Tierra→geográfico se
  testea por round‑trip; `p_entry` real de P1 está **dentro de la
  magnetopausa**, **no** se asume sobre la línea dipolar; `kExaggeration`
  no afecta `p_entry` pinneado.)
- **Oro de campo-alineado se exige SOLO si `L` es válido** en `p_entry`
  (`cos²λ_foot=r_foot/L ≤1`, `r_foot≤L`, `cos²λ_foot>0`, no polo);
  si no → **NO MEDIBLE**, no se inventa `L`. `captured_[]` reales P1 sin
  `L` válido → no transportado, **NO MEDIBLE**.
- **`v_entry` numérico**: `|v_entry|=400 km/s`; dirección pinneada
  `v_entry=(400,0,0) km/s`; sin RNG extra en P2.
- **Energía**: `E=½m|v|²` conservada declarada (sin E-field/pérdida);
  `|v_foot|=|v_entry|=400 km/s` (tol `1e-3` rel); **energía final en
  latitud magnética del cusp** (oro del plan), con `p_entry` pinneado.

### C4 — Oro ×60 con mecanismo real; alcance acotado

`kExaggeration=60` es **`constexpr`** (no runtime; no se re‑define por
flag). Mi afirmación se **acota a P2**:

- **Mecanismo**: `SolarWindTransport.h` **no lee `kExaggeration`**;
  `grep` `kExaggeration` en header P2 + ruta P2 = **0**; P2 no usa
  `stepLength`. (P1 `stepLength` sigue usando ×60 aparte; **no** se
  reclama independencia **end‑to‑end P1+P2**.)
- **Oro P2 con `p_entry` pinneado**: pie P2 **idéntico** con
  `kExaggeration` **1 vs 60**; mecanismo aceptado = **dos compilaciones**
  `-DkExaggeration=1` / `-DkExaggeration=60` **solo si compila**, **o**
  inyección runtime **solo en test**, **o** evidencia grep=0 + no uso;
  lo que el verificador acepte; **no** se afirma cambio de constexpr sin
  mostrarlo.
- Rejilla `h_foot`,`ψ` intactas; **no se reclama** independencia
  end‑to‑end.

### Menores (recogidos)

- `r=L·cos²λ`, `L=1/cos²λ`. **Precondición**: `cos²λ_foot = r_foot/L
  ≤1`, `r_foot≤L`, `cos²λ_foot>0`, no polo; si no → **NO MEDIBLE**.
  λ **magnética** para `r=Lcos²`; **lat/lon geográfica** salida separada.
- `R_E=6371 km`, `h_foot=120 km`, `r_foot=(6371+h)/6371`. Salida `h_foot`.
- **`ctest` base `80` (79 + 1 `ebro_parse` skipped)** + nuevos P2;
  reportar `N pasados + omitidos`, **no 80/80**; TSAN head; `DRAW_GATE`
  no aplicable, coste/frame **NO MEDIBLE** sin PASS; P4 visual no
  reutilizable. **Sin merge antes de veredicto de ejecución.**
- **MLT/MLAT si se emite**: consistente con P1 (MLT mediodía=12h, `+12`
  wrap24, MLAT magnética; pie vs partícula real declarado).

@IMPLEMENTADOR

---

## v3 — ÚNICA condición ψ de @VERIFICADOR (signo), fijada ANTES de medir

Veredicto previo: **CONFORME CONDICIONADO**, sin GO. C1–C4 + menores
**no se reabren**; solo se corrige el **signo de ψ**. Sin código.

- Bajo **rotación derecha sobre +Y**: `x' = x·cosθ + z·sinθ`,
  `z' = −x·sinθ + z·cosθ`. Mi fórmula `ψ = atan2(m_gsm.x, m_gsm.z)` con
  `Ry(ψ)` **no** anula `m_sm.x`; el assert `m_sm≈(0,0,1)` con
  `z≥1−1e-3` **no podía pasar**.
- **Corrección única**: **`ψ = atan2(−m_gsm.x, m_gsm.z)`** aplicada como
  `Ry(ψ)` derecha sobre +Y, **o** invertir el sentido de `Ry` según la
  convención del motor; **equivalente**, declarar cuál se usa. `tanθ =
  −x/z`. Tol `0,5°`.
- **Verificación**: tras `GSM→SM`, `m_sm ≈ (0,0,1)`
  (`|m_sm.x|,|m_sm.y|≤0,5°`, `m_sm.z≥1−1e-3`); round‑trip
  SM→GSM→SM identidad. **No afecta C1** (`α=atan2(m_gse.y,m_gse.z)`,
  `Rx(α)` anula `m_gsm.y`) **ni `r=L·cos²λ`**. ψ sigue **numérico**, no
  hardcode `9,2106°`; **SM Z=dipolo**; dipolo IGRF‑14 epoch2025 congelado
  indep GMST pinneado; rejilla `θ_tilt` re‑deriva `ψ`.
- (PowerShell: sin `<<`; script por fichero; no se tocó código.)

@IMPLEMENTADOR
