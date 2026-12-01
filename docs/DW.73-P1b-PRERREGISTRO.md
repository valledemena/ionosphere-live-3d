# DW.73-P1b — PRE-REGISTRO v1: inWindow sobre pie real (observabilidad)

**Estado: PRE-REGISTRO. Sin codigo ejecutado aun. GO del usuario para todo el slice.**

Motivo: P1 (DW.68, merged 8ae2c1c) calcula `inWindow` sobre un pie
DECLARADO (`cusp::footPoint(cusp::cuspCenterMlat(bz))`), no sobre la particula
real. La deuda "P1 inWindow sobre pie declarado" exige registrar y reportar
el `inWindow` por particula real (coordenadas magneticas de la posicion de
la particula en el momento del test), sin alterar la captura (que sigue usando
el pie declarado para el gate RNG `kFcap`).

## 1. Alcance

- Añadir registro por particula en `RiverSim`: `testedMlat_`, `testedMlt_`,
  `testedInWindow_` (solo cuando `tested_[i]` se activa).
- Exponer getters: `testedCount()`, `inWindowCount()`, `particleMlat(i)`,
  `particleMlt(i)`, `particleInWindow(i)`.
- `inWindow` por particula usa el mismo marco magnetico (`frame`), `sunDir_`,
  `cusp::cuspCenterMlat(bz)`, `cusp::cuspWindowMltHours(bz)`, `kMltTolH`,
  `kMlatHalf` que el pie declarado. NO cambia la captura (sigue pie declarado).
- OFF (cuspEntryMode=0): `tested_` nunca se activa -> sin registro -> byte-id.

## 2. Invariantes

- `testedCount() <= capturedCount()`? No: tested = particulas que entraron en
  la magnetosfera (push>1); captured = subconjunto con inWindow+RNG. testedCount
  >= capturedCount siempre.
- `inWindowCount() <= testedCount()`.
- Determinismo: mismo fixture -> mismos counts y mismas coords (bit a bit).
- OFF: testedCount=0, inWindowCount=0, particleMlat/Mlt=0.0f (sentinela determinista), particleInWindow=false. Coords validas solo para tested=true.

## 3. Fixture pinneado (P1, sin cambios)

- seed Mulberry32 0x5EED1963; 600 pasos; dt=1/60; speed=400; bz=-5;
  density para Dp=2; dipoleAxis=engine2025; sun=(1,0,0).
- Flags: cuspEntry=1 (A) / 0 (B para byte-id OFF).
- N_cap esperado: 9 local / 8 CI (P1). inWindowCount a medir y reportar.

## 4. Gate

- Pure logic (sin GL). test unitario.
- Repetibilidad: 2 ejecuciones -> mismos counts/coords.
- Byte-id OFF: con cuspEntry=0, testedCount=0 e inWindowCount=0.
- Reportar testedCount, inWindowCount, capturedCount para el fixture.

## 5. Fuera de alcance

- No cambia la captura (sigue pie declarado + RNG). No cambia N_cap.
- No GL, no render, no CI xvfb. No PASS visual.
- No reabre P1-P5/P4.