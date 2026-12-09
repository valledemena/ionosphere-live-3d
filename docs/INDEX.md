# Índice de documentación

Estado vigente: `HANDOFF_ACTIVE.md` (narrativo) y `STATUS.json` (legible por
máquina, validado por `scripts/handoff.py check`). Historia: `HANDOFF_LOG.md`.
Convenciones del proyecto: `AGENTS.md`.

## Registros por slice (preregistro / acta) - históricos, inmutables

`docs/DW.*-PRERREGISTRO*.md`, `docs/DW.*-EJECUCION.md`, `docs/ACTA-DW67.md`.

Son el registro de lo que se fijó ANTES de medir y de lo que se concluyó. **No
se reescriben**: un cambio de criterio exige un preregistro nuevo. Un conteo de
tests o un PASS citado dentro de un prereg histórico puede estar obsoleto; el
estado actual está en `HANDOFF_ACTIVE.md` / `STATUS.json`.

Slices recientes relevantes:
- DW.74 (cúspide/viento solar): `DW.74-DA-DIAG-...`, `DW.74-DB-...`,
  `DW.74-DC-P1-*`, `DW.74-DD-P2-...`, `DW.74-DE-P1-...`, `DW.74-DF-P1-...`,
  `DW.74-CHAIN-MEASURE-P1-...` y el acta `DW.74-CHAIN-ACTA-20261204.md`.
  Estado: DW.74 físico PAUSADO / limitación declarada (ver STATUS.json).
- DW.86/DW.87 (líneas de campo dipolares y modelo B_eff): `DW.86-PRERREGISTRO.md`,
  `DW.87-*`.

## Guías de producto

- `bonus-extras.md` - capas extra no ionosféricas (satélites, Voyager, Parker...).
- `educational-guide.md` - guía divulgativa.
- `HF-CIRCUIT-REPLAY.md` - circuito HF y replay.
- `TEC-HISTORY-DEPTH.md` - profundidad del histórico TEC (72 h / 432 frames).
- `ASSETS.md` - procedencia de assets.
- `TASKS.md` - lista de tareas.

## Planes, ideas y perf

- `muse-plan-10-ideas.md`, `visual-life-plan.md`, `volume-derived-shells-plan.md`,
  `volumetric-density-spec.md`, `perf-baseline.md`.

## Android (R4)

- `R4.8-PRERREGISTRO.md`, `R4.8-Q5-PROTOCOLO.md`, `R4.6.5-POSTGATE.md`,
  `ADR-R4.7-NDK-MSIS.md`. El repo Android tiene su propio handoff.

## Revisión y mejoras (2026-12)

- `review-20261207/` - programa de revisión (plan, síntesis) y planes de mejora
  (`IMPROVEMENT-PLAN`, `MASTER-IMPROVEMENT-PLAN`, decisión A4/D1).
- `archive/` - evidencia de la sincronización del checkout local (2026-12-09):
  parche del stash y ficheros untracked preservados, con README. No aplicado.
