# DW.74-DE-P1 — PRERREGISTRO (funnel overlay visual declarado, flag OFF)

**Estado**: PRERREGISTRO BORRADOR. Requiere V/A+GO antes de implementar. Sin PASS físico/visual/global.

## Objetivo

Añadir overlay visual declarado (funnel/cono guía) desde vecindad de magnetopausa diurna hacia boca cúspide proxy N/S, para comunicar intención de flujo. **Solo render/obs**, sin cambio de captura/RNG/física/transporte.

## Diseño propuesto

- **Flag**: `cuspMouthFunnelMode` (o nombre equivalente) OFF por defecto. OFF: sin draw adicional, byte-id en estado sim.
- **Geometría**: líneas/tubo simple GL_LINES/LINE_STRIP desde anillo diurno declarado (cerca rShue, sector noon) hacia puntos de boca proxy PR1 (`footDir(±Lambda_c,MLT12,frame,sun)*r0_shue`). Declarado, no medido.
- **Estilo**: alpha bajo, color distinto (p.ej. cian/magenta tenue), independiente de fieldLineV2. Sin texturas nuevas pesadas.
- **Sin cambio sim**: no toca SolarWindRiverSim, RNG, captura, footprints, transporte. Solo capa render MagnetosphereLayer/App wiring/UI toggle.
- **Obs**: contador de segmentos/vertices dibujados para smoke FBO.

## Criterios V/A

1. **OFF == baseline**: sin draws extra / contadores overlay 0.
2. **ON determinista**: mismo estado => misma geometría/contador.
3. **Sin NaN/Inf** en vértices.
4. **Sin cambio ctest existentes**: no toca sim; tests sim inalterados.
5. **Smoke FBO**: OFF draws N, ON draws N+k (k>0) / segmentos >0.
6. **ctest/TSAN verde**.

## Honestidad

Funnel overlay declarado, **no MHD, no campo, no física, no trayectoria real**. Proxy boca declarado. DW.74 pausado como físico. No PASS físico/visual/global.

## Riesgos

- Bajo-medio: solo render. Riesgo principal es confusión visual -> mitigar con etiqueta UI/tooltip “declarado, no físico”.
- Posible acoplamiento GL; mitigar con guards VAO/VBO como DW.86/DW.87.