# DW.74-DD-P2 PR1 — PRERREGISTRO (guiado declarado hacia boca, flag OFF)

**Estado**: PRERREGISTRO BORRADOR. Requiere V/A+GO antes de implementar. Sin PASS físico/visual/global.

## Objetivo

Añadir guiado declarado (no MHD) que desvíe partículas del río hacia la boca cúspide norte/sur más cercana cuando pasan por una cáscara cerca de la magnetopausa diurna. Flag OFF por defecto. Objetivo visual: “río gira hacia cúspide”; no física.

## Diseño propuesto (declarado)

- **Flag**: `cuspMouthGuidanceMode` (nombre tentativo) OFF por defecto. OFF: byte-id/comportamiento idéntico.
- **Zona activa**: solo si `r > rShue(theta)*kMin` y `r < rShue(theta)*kMax` y sector diurno (x>0, |theta| acotado) — umbrales declarados, medidos en fixture antes de fijar.
- **Guiado**: añadir componente tangencial pequeña hacia boca declarada más cercana (proxy PR1: footDir(±Lambda_c,MLT12)*r0). Magnitud declarada, limitada (clamp) para no romper determinismo/estabilidad. No integra campo, no MHD.
- **Sin GL nuevo**: reutiliza partículas/trails existentes.
- **RNG**: no consumir RNG nuevo. Solo matemática determinista.

## Criterios V/A

1. **OFF byte-id**: con flag OFF, posiciones/estado idénticos al baseline.
2. **Fuera de zona, sin cambio**: partículas fuera de cáscara no modificadas (test puro).
3. **ON determinista**: misma entrada => mismo resultado.
4. **Métrica obs**: `arrivedNearMouth`/conteo de partículas que entran en d<R_mouth aumenta o se reporta (fixture medido, banda de construcción).
5. **Sin NaN/Inf**; clamp de velocidad/desplazamiento.
6. **ctest/TSAN verde**.

## Honestidad

“Guiado declarado, no MHD, no campo integrado”. No PASS físico/visual/global. DW.74 pausado. No afirmar física de reconexión.

## Riesgos

- Puede parecer físico; requiere etiqueta clara.
- Puede alterar trayectorias/capturas en ON; solo con flag ON, bandas medidas por fixture.