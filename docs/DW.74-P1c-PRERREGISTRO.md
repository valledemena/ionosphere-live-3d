# DW.74-P1c — PRE-REGISTRO v1: captura per-particula (inWindow real)

**Estado: PRE-REGISTRO. Sin codigo ejecutado. GO del usuario para abrir el slice.**

Motivo: DW.73-P1b (merged 4ca406bc) demostro que `inWindow` calculado sobre la
particula real da **0** de 371 particulas testadas en el fixture P1, mientras
que la captura P1 (N_cap=8) usa un pie DECLARADO
(`cusp::footPoint(Λ_c, MLT=12)`). Este slice prueba la captura per-particula
real para cerrar la deuda "P1 inWindow sobre pie declarado".

**ANTES DE MEDIR:** con el mismo fixture P1 y la misma ventana, el gate de
captura per-particula usara `testedInWindow_` (ya registrado en P1b). Dado que
P1b midio `inWindowCount=0`, el N_cap resultante esperado es **0**. Eso se
declara aqui: si N_cap=0 el slice NO es CONFORME y **no se mergea**; el hallazgo
se documenta (la captura P1 es un modelo parametrico declarado, no una
consecuencia de la posicion real de la particula).

## 1. Alcance

- En `RiverSim::step()`, el gate de captura pasa de usar `inWindow` (pie
  declarado) a usar `inWindow_` (coordenadas magneticas REALES de la particula
  en el momento del test, ya registradas por P1b).
- Se conserva el calculo del pie declarado y su `inWindowDeclared_` para
  comparacion (observabilidad), pero **no**decide la captura.
- RNG sin cambios: mismo `Mulberry32`, mismo `kSeed=0x5EED1963`, mismo
  `kFcap=0.02`, mismo orden (captura antes de respawn). Sin RNG extra.
- Resto de la ventana sin cambios: `frame`, `sunDir_`, `cuspCenterMlat`,
  `cuspWindowMltHours`, `kMltTolH`, `kMlatHalf`.
- OFF (cuspEntryMode=0): sin test, sin captura -> byte-id.

## 2. Invariantes y puerta

- N_cap ANTES (baseline, pie declarado) = 8 (CI real, P1/P1b).
- N_cap DESPUES (per-particula) = a medir.
- Requisito de CONFORME: N_cap DESPUES en [3,13] (banda P1) y >=1.
  Si N_cap DESPUES = 0 -> **NO CONFORME**, no merge.
- Determinismo: mismo fixture -> mismos counts/coords/RNG bit a bit.
- Byte-id OFF: cuspEntry=0 -> tested=0, inWindow=0, captured=0.
- `testedCount >= capturedCount`, `inWindowCount <= testedCount`.
- Test: `tests/test_p1_capture.cpp` (pure logic, sin GL) con asserts y reporte.
- Verificar que el pie declarado sigue siendo in-window (control positivo) y
  el antipoda out-of-window (control negativo), como en P1.

## 3. Fixture pinneado (P1, sin cambios)

- seed 0x5EED1963; 600 pasos; dt=1/60; speed=400; bz=-5; density para Dp=2;
  dipoleAxis=engine2025; sun=(1,0,0).
- Flags: cuspEntry=1 (A) / 0 (B para byte-id OFF).
- Dipole axis engine2025 (alineado con cusp::footPoint).

## 4. Fuera de alcance

- No cambia P2/P3/P4/P5 ni OVATION. No GL, no render, no CI xvfb.
- No PASS global/visual/fisico (no aplica, pure logic).
- Si N_cap=0, no se reabre P1 para "arreglar" el modelo: se documenta y se
  cierra como NO CONFORME (pre-registro nuevo si se quiere otro enfoque).
