# DW.74-CHAIN-ACTA (2026-12-04)

**Estado**: ACTA DE MEDICIÓN / CONSOLIDACIÓN (doc-only). Sin PASS físico/visual/global. DW.74 pausado como físico.

## Cadena entregada (flags OFF por defecto)

- PR #103 (DC-P1 PR1): observabilidad proximidad boca proxy (`testedMouthDistN/S`). Sin cambio captura.
- PR #104 (DC-P1 PR2): `cuspMouthCaptureMode` ON kernel geométrico `w(d)=clamp(1-d/R,0,1)`, R=5 RE, FcapMouth=1.0 (declarado). OFF preserva legacy.
- PR #105 (DC-P1 PR3): `pEntrySm/hasEntrySm` en captura mouth ON; transporte/fieldLine usa entrySm. OFF sin cambio.
- PR #106 (DD-P2 PR1): `cuspMouthGuidanceMode` ON nudge declarado en cáscara diurna (no MHD). OFF byte-id.
- PR #107 (DE-P1): `mouthFunnel_` overlay GL_LINES declarado (render-only). OFF sin draw extra.
- PR #108 (CHAIN-MEASURE-P1): test de medición fixture ON/OFF. Sin cambio `src/`.

## Medición fixture (Bz=-5, Dp=2nPa, speed=400, sun+X, 600 pasos)

- OFF: `captured=9 tested=376 inWin=0 withEntry=0 footMeas=9 mlatAbs[min=78.322 max=83.946]`
- MOUTH_ON: `captured=11 tested=373 inWin=0 withEntry=11 footMeas=11 mlatAbs[min=77.105 max=87.208]`
- MOUTH+GUIDE_ON: `captured=8 tested=370 inWin=0 withEntry=8 footMeas=8 mlatAbs[min=79.736 max=83.946]`

## Lectura honesta

- Cadena ON coherente por construcción (determinista, entrySm==captured, sin NaN).
- **D6**: transporte dipolo puro desde boca proxy produce pies ~77–88°, no convergencia a cúspide física ~74°. Esto limita interpretación física.
- Boca/kernel/fracción/guiado/funnel son declarados/modelo, no físicos/medidos.
- **No PASS físico/visual/global**. No cierra DW.74. DW.74 sigue pausado como físico.

## Siguiente paso recomendado

No seguir ajustando parámetros a ciegas. Si se retoma DW.74 físico: definir criterio V/A nuevo con observable físico/medible independiente (no proxy declarado) y prereg específico. Para visual: solo slices declarados con flag OFF y etiqueta honesta.