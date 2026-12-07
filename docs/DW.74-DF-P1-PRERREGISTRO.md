# DW.74-DF-P1 — PRERREGISTRO (criterio físico/medible independiente: footprint cerca de cúspide)

**Estado**: PRERREGISTRO BORRADOR. Requiere V/A+GO antes de implementar. **No PASS físico/visual/global.**

## Motivación (D6)

CHAIN-MEASURE-P1 (PR #108) mostró cadena ON coherente pero pies `mlatAbs ~77–88°` (MOUTH_ON) para `Lambda_c(Bz=-5)≈75°` (modelo cúspide). D6: dipolo puro desde boca proxy puede producir pies polares altos; no converge automáticamente a latitud de cúspide física.

## Criterio V/A físico/medible independiente (propuesto)

Medición independiente = `footResult(i).magneticLatDeg` (salida de transporte), no flag de captura ni `inWindow`.

Fixture fijo (declarado): Bz=-5 nT, Dp=2 nPa, speed=400 km/s, sun=+X, axis IGRF2025, 600 pasos dt=1/60, `cuspMouthCaptureMode=ON`, `cuspMouthGuidanceMode=OFF` (aislar captura+transporte).

**Criterio DF-P1 (propuesto, a validar):**
1. Para toda partícula capturada con `hasEntrySm && footprintMeasurable`: registrar `abs(magneticLatDeg)`.
2. `Lambda_c = cusp::cuspCenterMlat(-5)` (referencia modelo, declarada).
3. Banda aceptación: `|abs(mlat) - Lambda_c| <= 10°` (banda amplia, declarada; no afirmación de precisión física fina).
4. **PASS DF-P1 solo si** >= 80% de footprints medibles caen en banda Y no hay valores no finitos.
5. Reportar distribución completa (min/median/max, % en banda, N). Sin PASS global DW.74 aunque DF-P1 pase.

## Decisión esperada

Dado D6/medición previa (max 87.21°, parte fuera de 85°), **se espera FAIL** con transporte actual. El prereg sirve para:
- fijar el gate honesto antes de tocar física;
- si falla, el siguiente slice debe cambiar transporte/mapeo (no captura) con prereg nuevo.

## Alcance permitido si GO

- Solo test/medición nueva (o extensión de test) que calcula el criterio. Sin cambio `src/` en PR de medición.
- Si se requiere cambio de transporte: PR separado, prereg separado, V/A+GO.

## No-claims

No PASS físico/visual/global. No valida cúspide real. No valida reconexión. DW.74 sigue pausado.