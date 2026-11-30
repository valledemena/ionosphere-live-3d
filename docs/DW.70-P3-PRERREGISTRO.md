# DW.70-P3 — PRE-REGISTRO OPERATIVO: acoplamiento a la aurora sin falsificar dato

Estado: **PRE-REGISTRO** (sin código, sin GO, sin merge). Base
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
