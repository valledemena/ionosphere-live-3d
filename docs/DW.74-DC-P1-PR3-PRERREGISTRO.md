# DW.74-DC-P1 PR3 — PRERREGISTRO (pEntrySm en captura mouth, transporte declarado, flag OFF)

**Estado**: PRERREGISTRO BORRADOR. Requiere V/A+GO antes de implementar. Sin PASS físico/visual/global.

## Objetivo

Guardar `pEntrySm` (posición SM en instante de captura) cuando `cuspMouthCaptureMode` ON captura una partícula, y usar `pEntrySm` como origen del transporte P2 en lugar de la posición actual del río. Mejora coherencia geométrica declarada de la cadena captura->pie.

## Contexto / honestidad (D6)

- GLM D6: dipolo puro desde boca ancha no converge naturalmente al pie cúspide; transporte dipolar desde punto de boca puede dar pies ~85° (no 74°). Esto es esperado por construcción del modelo, no un bug.
- **No se afirma** que los pies sean físicamente correctos ni que converjan a cúspide real. Etiqueta: modelo declarado, transporte dipolo puro desde pEntrySm.
- DW.74 sigue pausado como físico.

## Diseño propuesto

- Al capturar con `cuspMouthCaptureMode` ON: almacenar `entrySm_[i]` (glm::dvec3, en SM), `hasEntrySm_[i]=true`. Computar pSm en el mismo frame ya usado (pn world -> toFrame SM).
- En `computeFootprints`, si `cuspMouthCaptureMode` ON y `hasEntrySm_[i]`: usar `entrySm_[i]` como origen; si no, comportamiento actual (posición actual).
- OFF: sin cambio de comportamiento/RNG/captura.
- Accesores obs: `hasEntrySm(i)`, `entrySm(i)` / `entryPosSm`.
- Reset/respawn limpia entry.

## Criterios V/A

1. **OFF byte-id/comportamiento**: sin cambio vs baseline.
2. **ON determinista**: misma semilla => mismo entrySm y mismo footprint.
3. **hasEntrySm coherente**: solo true para capturadas en modo mouth con entry válido.
4. **Transporte usa pEntrySm cuando ON+hasEntrySm**: test verifica que footprint difiere del caso “posición actual” cuando corresponde (fixture controlado).
5. **Sin NaN/Inf**. ctest/TSAN verde.
6. **D6 declarado**: test/acta no afirma convergencia cúspide física; pies pueden ser ~85° por modelo.

## Riesgos

- Cambio de footprints en ON (esperado, declarado). Puede cambiar contadores/visual downstream en ON.
- D6: pies dispersos/polares por dipolo puro - honesto pero visualmente distinto.

## Preguntas V/A

1. ¿Usar pEntrySm para transporte solo cuando mouth mode ON (recomendado, acotado), o también en legacy?
2. ¿Guardar pEntryWorld además? (no necesario; SM basta)