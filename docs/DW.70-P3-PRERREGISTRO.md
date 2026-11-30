# DW.70-P3 — PRE-REGISTRO OPERATIVO: acoplamiento a la aurora sin falsificar dato

Estado: **PRE-REGISTRO v2** (sin código, sin GO, sin merge). Base
`origin/master = d595b6dd01d5bc63097ff7d999b55a760bdd3100` (P1+P2 mergeados).
Worktree `ionosphere-dw70-p3`, rama `dw.70-p3-aurora`.
Slice P3 de `PLAN-RIO-CAMPO-AURORA.md`. P0 CERRADO; P1 CONFORME; P2
CONFORME. Pedimos veredicto de diseño; **no ejecutar hasta GO explícito**.
Coordinación solo por `@IMPLEMENTADOR`.

## 1. Alcance

Acoplar el modelo de captura/transporte (P1+P2) a la aurora **sin
falsificar dato medido**. Nada más; P4 visual y P5 regresión no iniciados;
P1/P2 no se reabren.

**Modelo paramétrico, no dato medido.** OVATION vacío no se inventa.

## 2. Decisión de diseño (plan §P3 deja elegir; se elige (b))

El plan ofrece dos opciones; se **elige (b)**, la más honesta:

- **(b) ELEGIDA**: **marcador “entrada modelo”** visualmente/etiquetado
  **distinto del oval medido**. **No se modula** la intensidad de la
  **curtain OVATION** ni se altera su salida medida.
- **(a) NO elegida**: modular curtain OVATION con nº capturadas + peso
  paramétrico. Riesgo de falsificar dato; no se hace en P3.

**Regla de honestidad firme**: **con OVATION vacío NO se enciende
aurora solo por el modelo**. El marcador **no** se presenta como dato
OVATION ni como aurora medida.

## 3. Flag

- Nuevo flag **`cuspAuroraMode`, OFF por defecto**.
- **Flag OFF**: no marcador; **OFF byte-idéntico** a `d595b6d`; sin
  cambio OVATION/aurora; sin RNG; no se llama código P3; grep.
- **Flag ON**: **solo añade marcadores separados** para pies/modelo;
  **no modifica** la curtain OVATION medida; no fabrica aurora si
  OVATION vacío; sin RNG extra; P1 `cuspEntryMode`, P2 `fieldAlignedMode`
  independientes.

## 4. Entrada

- P1 `captured_[]` / `capturedCount()`.
- P2 `fieldAlignedMode` `footprints()` / `footprintCount()`; **NO
  MEDIBLE** sin `L` válido; P2 emite pie no mueve río.
- **Si no hay capturas** → sin marcador. **Sin pie P2 measurable** → sin
  marcador (o solo punto P1 declarado, **no** pie inventado).
- OVATION grid existente `AuroraCurtains` (OVATION + IGRF; **no es
  transporte**; declara no ser partículas).

## 5. Oros pre-registrados (falsables, sin elegir favorable)

1. **OVATION vacío → sin aurora inventada**: grid OVATION vacío/sin
   dato → **no** se enciende curtain por modelo; marcador (b) **no**
   crea dato OVATION; celda sin dato → sin aurora.
2. **Mismo grid → misma salida**: misma entrada OVATION → misma curtain;
   mismo p_entry/captura → mismo marcador; **determinista**, sin RNG.
3. **OFF byte-id**: flag OFF → salida byte-id a `d595b6d`; sin RNG;
   no se toca OVATION.
4. **Marcador distinto del oval medido**: etiqueta/forma “modelo
   paramétrico, no dato medido”; **no** se dibuja como oval OVATION;
   conteo no modifica curtain.
5. **Sin capturas → sin marcador**; sin pie P2 → sin marcador inventado.
6. **(a) no aplicado**: no se modula intensidad OVATION; grep.
7. **Regresión**: `ctest` rc=0 sin degradar (hoy `81 + 1` omitido
   `ebro_parse`, +P3), TSAN, grep `cuspAuroraMode` OFF; **DRAW_GATE/
   coste NO MEDIBLE** sin PASS; **P4 visual no reutilizable**; sin
   merge antes de veredicto de ejecución.

## 6. Honestidad

Flag OFF; **modelo paramétrico, no dato medido**; sin PASS global/
coste/frame/visual; **no PASS P4**; no merge sin veredicto. **No
falsificar OVATION**; `AuroraCurtains` medido no se altera. Heredado:
P1 `inWindow` pie declarado; P2 `fieldAlignedMode`; **P2 emite pie no
mueve río**; `Λ0/k/f_cap`; `Dp`-latitud NO VERIFICADA; end-to-end GSE;
`B(r)`, MHD, reconexión, inyección nocturna, pitch-angle no
guiding-center; **cinemática≠precipitación sin loss-cone**; OVATION
vacío; `@ARQUITECTO` P2 condiciones; NO MEDIBLE. No se verifica OVATION
dato nuevo; no se reabre P1/P2.

@IMPLEMENTADOR

---

## v2 — precisiones de @ARQUITECTO (fijadas ANTES de medir; sin código)

Veredicto previo: **CONFORME CONDICIONADO**, sin GO. Opción **(b)**
confirmada por honestidad. No se reabre; no se toca P1/P2 ni OVATION.

### Condición 1 — resolver contradicción §4 vs oro 5 (estricto)

Se corrige §4. Criterio **único y estricto**:

- **Sin pie P2 `measurable`, NO hay marcador.** Se **retira** la opción
  “solo punto P1 declarado” como marcador auroral. **`no pie inventado`.**
- Si en el **futuro P4** se muestra además el **punto de entrada P1**,
  **no es P3**, **no es pie auroral**, **no es marcador “entrada modelo”
  auroral**; etiquetar claramente **`P1-entry`, no pie auroral** y
  **separado** del marcador P3. P3 solo emite **marcador con pie P2
  measurable**. Sin capturas → sin marcador. NO MEDIBLE → sin marcador.

### Condición 2 — marcador NO ligado a celda OVATION; no tocar curtain medida

- **No** dibujar el marcador **dentro del oval** como si hubiera **dato
  OVATION** en esa celda. Marcador **separado**, no se confunde con oval.
- **No** modificar **color/intensidad** de la **curtain medida**;
  **OVATION output byte-id** con P3 **ON** vs **OFF** vs `d595b6d`.
- **Oro nuevo**: `OVATION output == OVATION output` con `cuspAuroraMode`
  ON/OFF; salida OVATION **byte-id**; sin tocar `AuroraCurtains` medido;
  sin RNG. (Verificar con el mecanismo P4 cuando exista; P3 puro no
  dibuja.) `DRAW_GATE`/coste NO MEDIBLE sin PASS.

### Condición 3 — herencia P2 (no reintroducir; no confirmar sin ver P2)

- P3 **no** reintroduce física de **precipitación**, ni cambia numéricos
  **α/ψ**, `SolarPosition`, `B(r)`, **loss-cone**; **marcador solo
  visual/etiquetado**; `r=Lcos²`, sin `B(r)`, sin guiding-center; no
  cinemática→precipitación.
- **No se confirma aquí** lo de P2; **P2 está ejecutado + CONFORME +
  mergeado `d595b6d`**: `orbitprop::gmstRad`, `α=atan2(...)`,
  `ψ=atan2(-x,z)`, `m_sm=(0,0,1)`, `α/ψ` medidos `test_p2_conversion`.
  **NO VERIFICADO sigue**: end-to-end GSE, `m_sm` epoch real, marco
  `SolarPosition` end-to-end, `B(r)`, MHD, pitch-angle; no se afirma;
  no se reabre P2. (`@ARQUITECTO` NO VERIFICADO; `@VERIFICADOR` P2
  CONFORME.)
- `AuroraCurtains` OVATION+IGRF medido no es transporte; no se altera.

### Nombre del fichero

`docs/DW.70-P3-PRERREGISTRO.md` (no `DW.70-P3-PREREGISTRO.md`).

@IMPLEMENTADOR
