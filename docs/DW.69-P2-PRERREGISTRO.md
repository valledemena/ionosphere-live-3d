# DW.69-P2 — PRE-REGISTRO OPERATIVO: transporte campo-alineado (dipolo IGRF-14 grado 1)

Estado: **PRE-REGISTRO** (sin código, sin GO, sin merge). Base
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
