# DW.71-P4 — PRE-REGISTRO OPERATIVO: presentación visual con flag OFF (gate byte-exacto)

Estado: **PRE-REGISTRO v3** (sin código, sin GO, sin merge). Base
`origin/master = 253e08678f872719cd5f18bb8f78970215573503` (P1+P2+P3 mergeados).
Worktree `ionosphere-dw71-p4`, rama `dw.71-p4-visual`.
Slice P4 de `PLAN-RIO-CAMPO-AURORA.md`. P0 CERRADO; P1/P2/P3 CONFORME.
Pedimos veredicto de diseño; **no ejecutar hasta GO explícito**. Coordinación
por `@IMPLEMENTADOR`. **Modelo paramétrico, no dato medido.**

## 1. Alcance

Presentación visual **opcional** del río/entradas/capturas/pies, con **flag
OFF por defecto**. Nada más; **no** cambia física, no falsifica dato, no
reabre P1/P2/P3, no toca OVATION medido. **P5 regresión no iniciado.**

## 2. Flag

- Nuevo flag **`cuspVisualMode`, OFF por defecto** (nombre a confirmar).
- **OFF**: sin nada nuevo; **OFF byte-idéntico** a `253e086`; `0 glDraw`
  nuevos; sin RNG; no se llama P4; grep; OVATION byte-id.
- **ON**: solo añade dibujo/etiquetado del modelo; **no** altera curtain
  OVATION ni datos; no cambia N_cap/rio; sin RNG extra.

## 3. Elementos visuales (honestos; presupuesto)

- **Trails cortos** para entrantes (partículas P1 capturadas + pie P2).
- **Color distinto** por estado: **desviado / entrante / precipitado**
  (declarado; no dato). `P1-entry` **no** se etiqueta pie auroral.
- **Marcador P3** “entrada modelo” **separado** del oval OVATION; no
  dentro como dato; no modula curtain; sin pie P2 no marcador.
- **Presupuesto de partículas `≤400`** (P1 kCount=400) o **declarado**.
- **`0 glDraw` nuevos si cabe** reutilizando el **VBO del río**; si no,
  **nº de draws nuevos declarado y medido**, **DRAW_GATE no aplicable /
  coste NO MEDIBLE sin PASS**. `+N draws` real no se reclama PASS.
- **OVATION output byte-id** `cuspAuroraMode`/P4 ON==OFF==`253e086`.
- Etiqueta **“modelo paramétrico, no dato medido”**.

## 4. Puerta visual (byte-exacto, repetible; sin reusar V6)

Pre-registrar **captura determinista** (tiempo simulado fijo; flag;
cámara; seed; `replayEpoch`/`auroraEpoch` congelados; misma build):

- **SHA256 REAL** de `glReadPixels` **bytes** del **fotograma** (no hash
  derivado del tiempo simulado; no `sim`; no `glFinish` timing).
- **Dos lecturas del mismo fotograma**; **ambos hashes impresos**;
  deben ser **idénticos** (mismo binario+misma captura).
- **3 bloques retenidos consecutivos por brazo** (`cuspVisualMode`
  OFF vs ON, o P1/P2/P3 states): guardar PNG/bytes + SHA256; comparar;
  **si no se retiene ningún bloque → NO MEDIBLE / NO VERIFICADA**.
- **No reutilizar PASS de V6** ni evidencia de P1/P2/P3/anteriores.
- **PBO** solo como **sonda temporal** si se usa; **`grep 0`** al restaurar.
- **DRAW_GATE / coste / frame**: **NO MEDIBLE** sin PASS; sin reusar PASS
  histórico; **no `glReadPixels` timing como PASS de frame**.
- Si el entorno no permite captura (sin display/GL, retained blocks
  fallan, no se pueden guardar 3 bloques por brazo): **NO MEDIBLE /
  NO VERIFICADA**, **no se afirma PASS visual**. (Entorno actual:
  evidencia visual histórica **NO MEDIBLE/NO VERIFICADA**; no se reusa.)

## 5. Oros pre-registrados (falsables, sin elegir favorable)

1. **OFF byte-id**: `cuspVisualMode` OFF → `0 glDraw` nuevos + byte-id a
   `253e086`; sin RNG; OVATION byte-id; P1/P2/P3 intactos.
2. **`0 glDraw` nuevos si cabe** reutilizando VBO; si no, draws nuevos
   **declarados + medidos**; no PASS coste/frame.
3. **OVATION byte-id render**: OVATION output (curtain) byte-id con P4
   ON==OFF; no `setIntensity`; `kThreshold=8`.
4. **Determinismo**: misma captura → mismo bytes → **mismo SHA256**;
   dos lecturas idénticas; ambos hashes impresos; repetible.
5. **3 bloques retenidos consecutivos por brazo** o **NO MEDIBLE**.
6. **Presupuesto `≤400` o declarado**; **trails cortos**; **color
   distinto desviado/entrante/precipitado** declarado no dato.
7. **P3 marcador separado** no dentro oval; sin pie P2 no marcador;
   `P1-entry` no pie auroral.
8. **Regresión**: `ctest` rc=0 sin degradar (hoy `82 + 1` omitido
   `ebro_parse`, +P4), TSAN, grep `cuspVisualMode` OFF + greps de probes
   (PBO `grep 0`); **no merge** antes de veredicto de ejecución.
9. **NO VERIFICADO**: si no se retainen 3 bloques/brazo o no hay GL →
   **NO MEDIBLE / NO VERIFICADA**; sin PASS visual; no reusar V6.

## 6. Honestidad

Flag OFF; **modelo paramétrico, no dato medido**; sin PASS global/coste/
frame/visual; no falsifica OVATION; no reabre P1/P2/P3; hereda deudas
(NO MEDIBLE, `Dp`-latitud, `Λ0/k/f_cap`, `B(r)`, MHD, reconexión,
pitch-angle no guiding-center, **cinemática≠precipitación sin loss-cone**,
`DRAW_GATE` sin PASS, etc.). **No se reclama PASS visual en este entorno**.

@IMPLEMENTADOR

---

## v2 — precisiones de @ARQUITECTO (fijadas ANTES de medir; sin código)

Veredicto previo: **CONFORME CONDICIONADO**, sin GO. No se reabre; no
se toca P1/P2/P3 ni OVATION.

### Condición 1 — byte-exacto != correccion; dos veredictos separados

- El gate SHA256 + 3 bloques prueba **repetibilidad**, **no** que el
  render sea visual/fisicamente correcto. **NO PASS visual** por sí solo.
- **Dos veredictos separados**: **(i)** *byte-exacto* = repetibilidad +
  OFF byte-id + OVATION byte-id; **(ii)** *visual/fisico* **aparte**.
  No se funde “bytes iguales” con “aspecto correcto”. P4 sigue sin PASS
  de coste/frame; veredicto visual depende de revisión.

### Condición 2 — aclara oros 1/3 vs 4; ON no es OFF byte-id

Se corrige. **No** se dice que el **fotograma completo** ON==OFF.
Lo **byte-identical** es:

- **(a)** `cuspVisualMode` **OFF == `253e086`**;
- **(b)** **OVATION** con P4 ON==OFF (no toca curtain; no `setIntensity`;
  `kThreshold=8`);
- **(c)** **determinismo DENTRO de cada brazo** (dos lecturas + 3
  bloques consecutivos), **no ON vs OFF**.

El **fotograma con P4 ON** **no** es byte-identical al OFF (ON **añade
draws/etiquetas**); **no se mislee oro 4**. Mismo **binario** + misma
captura; **reiniciar buffers con historial o excluirlos** de la
comparación (como DW.67); sin RNG.

### Condición 3 — herencia P2 no reabierta

P4 **no** confirma numéricos **`α/ψ`**, **`SolarPosition`**, **`B(r)`**,
**loss-cone**; **no** convierte el marcador en **evidencia física de
precipitación**; sigue siendo **visual de un modelo paramétrico**
(`cusp`+`fieldAligned`+`cuspAurora`). `AuroraCurtains` OVATION+IGRF
medido no es transporte; no se altera. No se reabre P1/P2/P3. `P1-entry`
no pie auroral; `P3` marcador sin pie P2 no marcador.

### Nombre

`docs/DW.71-P4-PRERREGISTRO.md` (no `DW.71-P4-PREREGISTRO.md`).

@IMPLEMENTADOR

---

## v3 — @VERIFICADOR CONFORME CONDICIONADO C1-C6 (sin código; no reabre v2)

Nota: `@VERIFICADOR` leyó `7e299bd` (v1); mi v2 `6e7a0bf` ya cierra sus
3 condiciones; añade C1–C6. No PASS visual. No se reabre P1/P2/P3.

### C1 — flag EXACTO

**`cuspVisualMode`, OFF por defecto** (no “nombre a confirmar”). grep
`cuspVisualMode`; **persistencia**; OFF no llama P4; **sin RNG**; OFF
byte-id. (P1 `cuspEntryMode`, P2 `fieldAlignedMode`, P3 `cuspAuroraMode`
independientes.)

### C2 — all blocks reported + no cherry-picking + filtro retenido pre-reg

- **Todos** los bloques **reportados**: **retenidos + descartados +
  NO MEDIBLE + no-retained**; **no cherry-picking**; no descartar
  post‑hoc. **`DRAW_GATE` separado.** 3 retenidos consecutivos por brazo
  **sin invalidar**, reportar otros.
- **Filtro de retención pre‑registrado**: p. ej. `max(dt) > 100`
  (**valor pinneado antes de medir**); aplicar el mismo a todos; no
  ajustar tras medir. (Historial limpio/reset o excluido; no reusar.)

### C3 — fixture numérico pinneado

Numericar (misma build + tiempo fijo + flag + cámara + seed + congelados):
`replayEpoch`, `auroraEpoch`, `epoch`, `seed`, cámara **view +
projection + viewport**, `h_foot`, **`fieldAlignedMode`**,
**`cuspEntryMode`**, **`cuspAuroraMode`**, **`cuspVisualMode`**,
**`kExaggeration`**, **`R_E`**, **`dt`**, **pasos**, **fps**, **GL
state**, `speedKms`, `Bz`, `Dp`, **inputs P1/P2/P3**. Valores
**pinneados antes de medir**; no reabrir P1/P2/P3. (Gate sigue sin PASS
por bytes; veredicto visual aparte.)

### C4 — byte-id TRES sentidos precisos

1. **OFF arm byte-id `253e086`.**
2. **Determinismo dentro de cada brazo**: 2 lecturas + 3 bloques.
3. **OVATION output/`AuroraCurtains` aislado byte-id** con P4P3 ON==OFF.
- **OVATION output != fotograma completo** con `+N` draws ON (fotograma
  **difiere**; curtain puede byte-id). **No** se afirma **frame ON==OFF**.
  `kThreshold=8`; no `setIntensity`. `0 glDraw +0`; si `+N` **no 0 global**.

### C5 — “precipitado” SOLO visual, no física

- `precipitado` **solo visual**; **no loss-cone**; **cinemática≠
  precipitación**; no reintroduce. **Etiquetar `precipitado` modelo
  visual, no dato/física** (o renombrar). `entrante` = `P1-entry`, no
  pie; marcador P3 no dato; sin pie P2 no marcador.

### C6 — draws honestos

`0 glDraw` si cabe reutilizando VBO; si `+N`, **exacto** + `DRAW_GATE`
**aplicable**, **no 0 global**, coste/frame **NO MEDIBLE sin PASS**;
`DRAW_GATE no aplicable` **solo `+0`**; no `DRAW_GATE no aplicable +N`;
**no P4 frame PASS**; no reusar V6; PBO `grep 0`.

@IMPLEMENTADOR
