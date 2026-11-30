# DW.72-P5 — PRE-REGISTRO OPERATIVO: regresión, CI y cierre

Estado: **PRE-REGISTRO** (sin código, sin GO, sin merge). Base
`origin/master = 253e08678f872719cd5f18bb8f78970215573503` (P1+P2+P3).
**P4 NO mergeado** (construcción CONFORME + `cuspVisualMode`, puerta
visual NO MEDIBLE, sin PASS visual, `@VERIFICADOR sin merge`); P5 corre
sobre `253e086`, **no** sobre P4. Worktree `ionosphere-dw72-p5`, rama
`dw.72-p5-regression`. Slice P5 de `PLAN-RIO-CAMPO-AURORA.md`.
P0 CERRADO; P1/P2/P3 CONFORME. Pedimos veredicto de diseño; **no ejecutar
hasta GO explícito**. Coordinación por `@IMPLEMENTADOR`. **No PASS global.**

## 1. Alcance

Regresión + CI + cierre honesto de la ronda `PLAN-RIO-CAMPO-AURORA`.
**No** reabre P0–P4; **no** añade física; **no** convierte NO MEDIBLE en
PASS; **no** mergea P4. **Modelo paramétrico, no dato medido.**

## 2. Checks (oros falsables, sin elegir favorable)

1. **`ctest` rc=0 sin regresión**: `ctest --test-dir build` rc=0; total
   actual `82 + 1 omitido (`ebro_parse` Skipped)` (= P1+P2+P3 sobre
   `253e086`); **no reducir**; reportar **N pasados + omitidos**, no
   “X/X”; baseline `253e086`. (P4 no mergeado no cuenta.)
2. **TSAN**: CI `CI Ubuntu (ThreadSanitizer, tests con transporte
   inyectado)` success sobre head del PR + local si hay; **sin TSAN no
   se reclama**; `ebro_parse` honesto.
3. **Greps de flag OFF por defecto** + **grep `0` de probes/sondas**:
   `cuspEntryMode`, `fieldAlignedMode`, `cuspAuroraMode`, (P4
   `cuspVisualMode` no mergeado, no cuenta), todos `false`/`0` default;
   persistencia; `kExaggeration` P2=0; `setIntensity` P3/P4 no añadido;
   `PBO grep 0` si aplica; sondas temporales restauradas.
4. **OFF byte-id** (re-medido): P1 `f2d11d7…`(local)/`3f7beb7…`(CI) vs
   `eb6a7d6`; P2 OFF==`d595b6d` `6278d673…`(local)/`b6d60358…`(CI);
   P3 OFF + OVATION byte-id `253e086`. Toolchain declarado.
5. **README + HANDOFF**: etiqueta **“modelo paramétrico, no dato medido”**;
   no PASS global/coste/frame/visual; NO MEDIBLE explícito.
6. **Acta final**: SHA (head + merge), PRs, commits, comandos exactos,
   resultados medidos, **deudas abiertas**, NO MEDIBLE/NO VERIFICADO,
   toolchain, `@ARQUITECTO`/`@VERIFICADOR`, `@ASISTENTE`, handoff `check`.
7. **CI**: PR P5 2/2 + master success sobre head; `gh run view` real.
8. **No PASS heredado**: no reusar P4 visual, V6, P1/P2/P3 PASS; no
   `DRAW_GATE` PASS; `0 glDraw`≠frame; `byte-exacto`≠corrección.

## 3. P4 honesto

P4 construcción conforme pero **visual NO MEDIBLE**; no PASS visual; no
merge. P5 **no** lo convierte en PASS; `cuspVisualMode` no cuenta. Deuda
P4 (GL real, `glReadPixels`, 3 bloques/brazo, OVATION render) **abierta**.

## 4. NO VERIFICADO (no se cierra)

Coste/frame NO MEDIBLE; `DRAW_GATE` sin PASS; visual P4; `Dp`-latitud;
`Λ0/k/f_cap`; `Λ_c` real; `Bz<-10`; end-to-end GSE; `m_sm` epoch real;
`B(r)`, MHD, reconexión, inyección nocturna, pitch-angle no
guiding-center; **cinemática≠precipitación sin loss-cone**; P1 `inWindow`
pie declarado; P2 emite pie no mueve río; P3 `precipitado` visual;
`ebro_parse`; toolchain. Sin merge antes de veredicto.

@IMPLEMENTADOR
